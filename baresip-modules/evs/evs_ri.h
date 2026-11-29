/* SPDX-License-Identifier: MIT */
/*
 * Thin wrapper around the 3GPP EVS reference implementation (TS 26.443, floating point, 16.3.0).
 * The RI headers define many generic macros, so only evs_ri.c includes them.
 */
#ifndef KSIPPHONE_EVS_RI_H
#define KSIPPHONE_EVS_RI_H

#include <stddef.h>

struct evs_ri_enc;
struct evs_ri_dec;

/* bandwidth: 0 NB, 1 WB, 2 SWB, 3 FB; bitrate in bit/s (7200 .. 128000) */
struct evs_ri_enc *evs_ri_enc_new(int sample_rate, int bitrate, int bandwidth);
void evs_ri_enc_free(struct evs_ri_enc *e);
/* encode one 20 ms frame; out gets the frame bits (EVS Primary order), returns the number of bits */
int evs_ri_encode(struct evs_ri_enc *e, const short *pcm, unsigned char *out);

struct evs_ri_dec *evs_ri_dec_new(int sample_rate);
void evs_ri_dec_free(struct evs_ri_dec *d);
/* decode one frame as on the wire (amrwb: EVS AMR-WB IO frame); data == NULL: lost frame (concealment
 * or comfort noise, decided by the decoder). Writes sample_rate / 50 samples. */
void evs_ri_decode(struct evs_ri_dec *d, const unsigned char *data, int bits, int amrwb, int ft, int q, short *pcm);

/* frame type index (Table A.4) of an EVS Primary frame with this many bits, -1 if none */
int evs_ri_primary_ft(int bits);

#endif
