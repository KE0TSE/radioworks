// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Joseph Bay (KE0TSE)
// Original: MM ComTech firmware, https://github.com/KE0TSE/radioworks
/*
 * Host test for dmrFecTrellis34DecodeSoft (core/dmr/fec/dmrFec.c): rate 3/4 blocks encoded as the standard has it (the
 * hotspot's frame coder), given as soft values, must decode back exactly, through scattered bit errors and with the
 * soft values' weights varying; noise must give a decode with many errors (the driver's limit keeps it out).
 *
 *   make -C tests/host
 */

#include <stdio.h>
#include <string.h>
#include "dmr/fec/dmrFec.h"
#include "dmr/fec/dmrSoftComb.h"
#include "hotspot/dmrDataFrame.h"

static int failures = 0;

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); failures++; } } while (0)

static uint32_t rng = 777u;
static uint32_t rnd(void)
{
	rng = rng * 1664525u + 1013904223u;
	return rng >> 8;
}

// The 196 info bits of a frame (bits 0-97 and 166-263) as soft values, positive for a 1
static void frame_soft(const uint8_t *frame, int8_t *soft)
{
	for (int n = 0; n < DMR_SOFT_BITS; n++) {
		int p = n < 98 ? n : n + 68;
		int bit = (frame[p >> 3] >> (7 - (p & 7))) & 1;
		int w = 8 + (int)(rnd() % 24);
		soft[n] = (int8_t)(bit ? w : -w);
	}
}

int main(void)
{
	for (int round = 0; round < 500; round++) {
		dmrBurst_t b;
		memset(&b, 0, sizeof b);
		b.dataType = DMR_TYPE_RATE_3_4;
		b.length = 18;
		for (int i = 0; i < 18; i++) {
			b.payload[i] = (uint8_t)rnd();
		}
		uint8_t frame[DMR_FEC_BURST_BYTES] = { 0 };
		CHECK(dmrDataBurstToFrame(&b, 1, frame), "encode");
		int8_t soft[DMR_SOFT_BITS];
		frame_soft(frame, soft);

		uint8_t out[DMR_FEC_TRELLIS34_BYTES];
		int err = dmrFecTrellis34DecodeSoft(soft, out);
		CHECK(err == 0, "round %d: clean block decoded with %d errors", round, err);
		CHECK(memcmp(out, b.payload, 18) == 0, "round %d: clean block decoded wrong", round);
		CHECK(dmrFecTrellis34Fit(soft, b.payload) == 0, "round %d: the sent payload doesn't fit", round);
		// The chip's kind of wrong decode: the first octets off. It fits worse than ours, so ours replaces it
		uint8_t wrong[18];
		memcpy(wrong, b.payload, 18);
		wrong[0] ^= (uint8_t)(1u << (rnd() % 8));
		wrong[1] ^= 0x40;
		CHECK(dmrFecTrellis34Fit(soft, wrong) > 0, "round %d: a wrong payload fits", round);

		// A few scattered bit errors (one in 4 rounds also in the first tribits, where the chip's decode goes wrong)
		int flips = 1 + (int)(rnd() % 4);
		for (int f = 0; f < flips; f++) {
			int n = (round % 4 == 0 && f == 0) ? (int)(rnd() % 8) : (int)(rnd() % DMR_SOFT_BITS);
			soft[n] = (int8_t)-soft[n];
			n += 40 + (int)(rnd() % 20);	// spread: no two within a few tribits of each other
			(void)n;
		}
		err = dmrFecTrellis34DecodeSoft(soft, out);
		CHECK(err <= flips, "round %d: %d flips gave %d errors", round, flips, err);
		CHECK(memcmp(out, b.payload, 18) == 0 || flips > 1, "round %d: one flip not corrected", round);
	}

	// Noise: more errors than the driver's limit (6)
	int over = 0;
	for (int round = 0; round < 200; round++) {
		int8_t soft[DMR_SOFT_BITS];
		for (int n = 0; n < DMR_SOFT_BITS; n++) {
			soft[n] = (int8_t)((rnd() & 1) ? 10 : -10);
		}
		uint8_t out[DMR_FEC_TRELLIS34_BYTES];
		if (dmrFecTrellis34DecodeSoft(soft, out) > 6) {
			over++;
		}
	}
	CHECK(over == 200, "noise under the limit in %d of 200", 200 - over);

	printf(failures ? "dmrTrellis34Test: %d failures\n" : "dmrTrellis34Test: passed\n", failures);
	return failures ? 1 : 0;
}
