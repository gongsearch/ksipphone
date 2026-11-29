/* SPDX-License-Identifier: MIT */
/*
 * Wrapper around the 3GPP EVS reference implementation (TS 26.443 16.3.0, floating point).
 * Encoder set-up as in asterisk-evs (codec_evs.c); decoder like the receiver of the reference
 * implementation (lib_dec/EvsRXlib.c): frames as on the wire, initialised with the first frame,
 * native concealment and comfort noise.
 */
#include <stdlib.h>
#include <string.h>

#include <typedef.h>
#include <cnst.h>
#include <prot.h>
#include <stat_enc.h>
#include <stat_dec.h>

#include "evs_ri.h"

struct evs_ri_enc {
	Encoder_State st;
	Indice ind_list[MAX_NUM_INDICES];
	int frame_samples;
};

struct evs_ri_dec {
	Decoder_State st;
	float out[L_FRAME48k];
	int frame_samples;
};

static short select_mode(long total_brate)
{
	switch (total_brate) {
	case 2800:
	case 7200:
	case 8000:
	case 13200:
	case 32000:
	case 64000:
		return MODE1;
	default:
		return MODE2;
	}
}

struct evs_ri_enc *evs_ri_enc_new(int sample_rate, int bitrate, int bandwidth)
{
	static const long rates[] = { 7200, 8000, 9600, 13200, 16400, 24400, 32000, 48000, 64000, 96000, 128000 };
	struct evs_ri_enc *e = calloc(1, sizeof(*e));
	long brate = rates[0];
	unsigned int i;

	if (!e) {
		return NULL;
	}
	for (i = 0; i < sizeof(rates) / sizeof(rates[0]); i++) { /* highest allowed rate <= bitrate */
		if (rates[i] <= bitrate) {
			brate = rates[i];
		}
	}
	if (bandwidth >= 2 && brate < 9600) {
		bandwidth = 1; /* SWB starts at 9.6 kbit/s */
	}
	if (bandwidth == 0 && brate > 24400) {
		brate = 24400; /* NB ends at 24.4 kbit/s */
	}
	e->st.ind_list = e->ind_list;
	e->st.input_Fs = sample_rate;
	e->st.Opt_DTX_ON = 0;
	e->st.var_SID_rate_flag = 1;
	e->st.Opt_AMR_WB = 0;
	e->st.Opt_RF_ON = 0;
	e->st.rf_fec_offset = 0;
	e->st.rf_fec_indicator = 1;
	e->st.Opt_SC_VBR = 0;
	e->st.max_bwidth = sample_rate <= 8000 || bandwidth == 0 ? NB
		: sample_rate <= 16000 || bandwidth == 1 ? WB
		: sample_rate <= 32000 || bandwidth == 2 ? SWB : FB;
	e->st.total_brate = brate;
	e->st.codec_mode = select_mode(brate);
	e->st.last_codec_mode = e->st.codec_mode;
	init_encoder(&e->st);
	e->frame_samples = sample_rate / 50;
	return e;
}

void evs_ri_enc_free(struct evs_ri_enc *e)
{
	if (e) {
		destroy_encoder(&e->st);
		free(e);
	}
}

int evs_ri_encode(struct evs_ri_enc *e, const short *pcm, unsigned char *out)
{
	short nbits = 0;

	evs_enc(&e->st, pcm, e->frame_samples);
	indices_to_serial(&e->st, out, &nbits);
	nbits = e->st.nb_bits_tot;
	reset_indices_enc(&e->st);
	return nbits;
}

int evs_ri_primary_ft(int bits)
{
	static const short b[13] = { 56, 144, 160, 192, 264, 328, 488, 640, 960, 1280, 1920, 2560, 48 };
	int i;

	for (i = 0; i < 13; i++) {
		if (b[i] == bits) {
			return i;
		}
	}
	return -1;
}

struct evs_ri_dec *evs_ri_dec_new(int sample_rate)
{
	struct evs_ri_dec *d = calloc(1, sizeof(*d));

	if (!d) {
		return NULL;
	}
	d->st.output_Fs = sample_rate;
	d->st.bitstreamformat = VOIP_RTPDUMP;
	d->st.amrwb_rfc4867_flag = 0;
	d->st.sdp_hf_only = 1;
	init_decoder(&d->st);
	d->st.codec_mode = 0; /* initialised with the first received frame */
	d->frame_samples = sample_rate / 50;
	return d;
}

void evs_ri_dec_free(struct evs_ri_dec *d)
{
	if (d) {
		destroy_decoder(&d->st);
		free(d);
	}
}

void evs_ri_decode(struct evs_ri_dec *d, const unsigned char *data, int bits, int amrwb, int ft, int q, short *pcm)
{
	Decoder_State *st = &d->st;

	if (data && bits) {
		/* AMR-WB IO SID: 35 bits, STI and the 4 CMI bits follow (read by the RI) */
		const int num_bits = (amrwb && ft == 9) ? 35 : bits;

		if (st->codec_mode == 0) {
			st->ini_frame = 0;
			st->prev_use_partial_copy = 0;
			init_decoder(st);
		}
		read_indices_from_djb(st, (unsigned char *) data, num_bits, amrwb, ft, q, 0, 0);
	} else if (st->codec_mode != 0) {
		read_indices_from_djb(st, NULL, 0, 0, 0, 0, 0, 0);
	}
	if (st->codec_mode == MODE1) {
		if (st->Opt_AMR_WB) {
			amr_wb_dec(st, d->out);
		} else {
			evs_dec(st, d->out, FRAMEMODE_NORMAL);
		}
	} else if (st->codec_mode == MODE2) {
		evs_dec(st, d->out, st->bfi == 0 ? FRAMEMODE_NORMAL : st->bfi == 2 ? FRAMEMODE_FUTURE : FRAMEMODE_MISSING);
	} else {
		memset(pcm, 0, d->frame_samples * sizeof(short));
		return;
	}
	syn_output(d->out, d->frame_samples, pcm);
	if (st->ini_frame < MAX_FRAME_COUNTER) {
		st->ini_frame++;
	}
}
