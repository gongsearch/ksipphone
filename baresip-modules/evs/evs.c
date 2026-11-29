/* SPDX-License-Identifier: MIT */
/*
 * baresip module "evs": 3GPP EVS (Enhanced Voice Services) codec for KSipPhone.
 *
 * Optional, built only with -DKSIPPHONE_BUNDLE_EVS=ON and the 3GPP reference implementation
 * (TS 26.443, which is not open-source licensed; EVS is covered by patents) supplied by the user.
 *
 * - 48 kHz audio (the RI resamples internally; baresip's resampler cannot do 48 -> 32 kHz),
 *   RTP clock 16 kHz (TS 26.445 A.1), 20 ms frames
 * - sending: one EVS Primary frame per packet, Compact format (A.2.3.1), Header-Full if the peer
 *   declared hf-only=1; bit-rate and bandwidth limited by the peer's br/br-recv and bw/bw-recv
 *   (default 24.4 kbit/s, SWB; full band only if the peer declares it in bw / bw-recv: Asterisk passes
 *   EVS through without forwarding the bandwidth restriction of the other leg, and VoLTE networks
 *   negotiate up to SWB)
 * - receiving: Compact and Header-Full, several frames per packet, EVS Primary and AMR-WB IO,
 *   concealment of lost packets by the decoder
 * - not implemented: CMR (requests from the peer are ignored), DTX, channel-aware mode
 */
#include <string.h>
#include <stdlib.h>
#include <re.h>
#include <rem.h>
#include <baresip.h>

#include "evs_payload.h"
#include "evs_ri.h"

enum {
	SRATE = 48000,
	FRAME_SAMPLES = SRATE / 50,
	DEFAULT_BITRATE = 24400,
	DEFAULT_BANDWIDTH = 2, /* SWB; FB only when the peer declares it */
};

struct auenc_state {
	struct evs_ri_enc *enc;
	int hf_only;
};

struct audec_state {
	struct evs_ri_dec *dec;
	int hf_only;
};

/* upper end of a "br" value ("13.2" or "5.9-24.4") in bit/s */
static int fmtp_bitrate(const struct pl *v)
{
	char buf[32], *dash;

	pl_strcpy(v, buf, sizeof(buf));
	dash = strchr(buf, '-');
	return (int) (atof(dash ? dash + 1 : buf) * 1000 + 0.5);
}

/* upper end of a "bw" value ("wb" or "nb-swb"): 0 NB, 1 WB, 2 SWB, 3 FB */
static int fmtp_bandwidth(const struct pl *v)
{
	char buf[16], *dash, *b;

	pl_strcpy(v, buf, sizeof(buf));
	dash = strchr(buf, '-');
	b = dash ? dash + 1 : buf;
	return !strcmp(b, "fb") ? 3 : !strcmp(b, "swb") ? 2 : !strcmp(b, "wb") ? 1 : 0;
}

static int fmtp_hf_only(const char *fmtp)
{
	struct pl pl, v;

	if (!str_isset(fmtp)) {
		return 0;
	}
	pl_set_str(&pl, fmtp);
	return fmt_param_get(&pl, "hf-only", &v) && !pl_strcmp(&v, "1");
}

static void enc_destructor(void *arg)
{
	struct auenc_state *st = arg;

	evs_ri_enc_free(st->enc);
}

static void dec_destructor(void *arg)
{
	struct audec_state *st = arg;

	evs_ri_dec_free(st->dec);
}

static int encode_update(struct auenc_state **aesp, const struct aucodec *ac, struct auenc_param *prm,
	const char *fmtp)
{
	struct auenc_state *st;
	int bitrate = DEFAULT_BITRATE, bandwidth = DEFAULT_BANDWIDTH;
	struct pl pl, v;
	(void) ac;
	(void) prm;

	if (!aesp) {
		return EINVAL;
	}
	if (*aesp) {
		return 0;
	}
	if (str_isset(fmtp)) {
		pl_set_str(&pl, fmtp);
		/* what the peer wants to receive: br-recv/bw-recv, else br/bw (A.3.3) */
		if (fmt_param_get(&pl, "br-recv", &v) || fmt_param_get(&pl, "br", &v)) {
			const int b = fmtp_bitrate(&v);

			if (b > 0 && b < bitrate) {
				bitrate = b;
			}
		}
		if (fmt_param_get(&pl, "bw-recv", &v) || fmt_param_get(&pl, "bw", &v)) {
			bandwidth = fmtp_bandwidth(&v); /* the highest bandwidth the peer accepts */
		}
	}
	st = mem_zalloc(sizeof(*st), enc_destructor);
	if (!st) {
		return ENOMEM;
	}
	st->hf_only = fmtp_hf_only(fmtp);
	st->enc = evs_ri_enc_new(SRATE, bitrate, bandwidth);
	if (!st->enc) {
		mem_deref(st);
		return ENOMEM;
	}
	info("evs: encoder %d bit/s, bandwidth %s, %s\n", bitrate,
		bandwidth == 3 ? "FB" : bandwidth == 2 ? "SWB" : bandwidth == 1 ? "WB" : "NB",
		st->hf_only ? "Header-Full" : "Compact");
	*aesp = st;
	return 0;
}

static int encode(struct auenc_state *st, bool *marker, uint8_t *buf, size_t *len, int fmt,
	const void *sampv, size_t sampc)
{
	struct evs_frame fr;
	size_t n;
	(void) marker;

	if (!st || !buf || !len || !sampv) {
		return EINVAL;
	}
	if (fmt != AUFMT_S16LE) {
		return ENOTSUP;
	}
	if (sampc != FRAME_SAMPLES) {
		return EPROTO; /* 20 ms frames only */
	}
	memset(&fr, 0, sizeof(fr));
	fr.bits = evs_ri_encode(st->enc, sampv, fr.data);
	fr.q = 1;
	fr.amrwb = 0;
	if (evs_ri_primary_ft(fr.bits) < 0) {
		*len = 0; /* NO_DATA (DTX is off, should not happen) */
		return 0;
	}
	fr.ft = evs_ri_primary_ft(fr.bits);
	n = evs_pack(buf, *len, 0, st->hf_only, EVS_CMR_NONE, &fr, 1);
	if (!n) {
		return ENOMEM;
	}
	*len = n;
	return 0;
}

static int decode_update(struct audec_state **adsp, const struct aucodec *ac, const char *fmtp)
{
	struct audec_state *st;
	(void) ac;

	if (!adsp) {
		return EINVAL;
	}
	if (*adsp) {
		return 0;
	}
	st = mem_zalloc(sizeof(*st), dec_destructor);
	if (!st) {
		return ENOMEM;
	}
	st->hf_only = fmtp_hf_only(fmtp);
	st->dec = evs_ri_dec_new(SRATE);
	if (!st->dec) {
		mem_deref(st);
		return ENOMEM;
	}
	*adsp = st;
	return 0;
}

static int decode(struct audec_state *st, int fmt, void *sampv, size_t *sampc, bool marker,
	const uint8_t *buf, size_t len)
{
	struct evs_frame fr[EVS_MAX_FRAMES];
	unsigned char cmr;
	short *out = sampv;
	size_t done = 0;
	int n, i;
	(void) marker;

	if (!st || !sampv || !sampc) {
		return EINVAL;
	}
	if (fmt != AUFMT_S16LE) {
		return ENOTSUP;
	}
	n = evs_unpack(buf, len, st->hf_only, &cmr, fr, EVS_MAX_FRAMES);
	if (n < 0) {
		/* malformed: conceal one frame */
		if (*sampc < FRAME_SAMPLES) {
			return ENOMEM;
		}
		evs_ri_decode(st->dec, NULL, 0, 0, 0, 0, out);
		*sampc = FRAME_SAMPLES;
		return 0;
	}
	for (i = 0; i < n && done + FRAME_SAMPLES <= *sampc; i++) {
		evs_ri_decode(st->dec, fr[i].bits ? fr[i].data : NULL, fr[i].bits, fr[i].amrwb, fr[i].ft, fr[i].q,
			out + done);
		done += FRAME_SAMPLES;
	}
	*sampc = done;
	return 0;
}

static int plc(struct audec_state *st, int fmt, void *sampv, size_t *sampc, const uint8_t *buf, size_t len)
{
	(void) buf;
	(void) len;

	if (!st || !sampv || !sampc) {
		return EINVAL;
	}
	if (fmt != AUFMT_S16LE) {
		return ENOTSUP;
	}
	if (*sampc < FRAME_SAMPLES) {
		return ENOMEM;
	}
	evs_ri_decode(st->dec, NULL, 0, 0, 0, 0, sampv);
	*sampc = FRAME_SAMPLES;
	return 0;
}

static struct aucodec evs = {
	.name    = "EVS",
	.srate   = SRATE,
	.crate   = 16000,
	.ch      = 1,
	.pch     = 1,
	.ptime   = 20,
	.encupdh = encode_update,
	.ench    = encode,
	.decupdh = decode_update,
	.dech    = decode,
	.plch    = plc,
};

static int module_init(void)
{
	aucodec_register(baresip_aucodecl(), &evs);
	return 0;
}

static int module_close(void)
{
	aucodec_unregister(&evs);
	return 0;
}

EXPORT_SYM const struct mod_export DECL_EXPORTS(evs) = {
	"evs",
	"codec",
	module_init,
	module_close
};
