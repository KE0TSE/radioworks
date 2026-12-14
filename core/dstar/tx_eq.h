// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 lyra XE1POC
// D-STAR TX audio adapted from Jeff Gustafson (jeffgus), b50da3a8.
// Optional microphone tone shaping before D-STAR's existing gain limiter and encoder.
#ifndef DSTAR_TX_EQ_H
#define DSTAR_TX_EQ_H

#include <stdint.h>

enum { DSTAR_TX_EQ_NORMAL, DSTAR_TX_EQ_LOW_CUT, DSTAR_TX_EQ_BRIGHT, DSTAR_TX_EQ_TREBLE, DSTAR_TX_EQ_COUNT };

typedef struct {
	int32_t low_q8;
	int32_t hp_q8;		// Treble's high-pass: its low-passed input
	int32_t hf1_q8, hf2_q8;	// Treble's top lift: the high-pass's last two outputs
	uint8_t mode;
} dstar_tx_eq_t;

static inline uint8_t dstar_tx_eq_mode(uint8_t mode)
{
	return mode < DSTAR_TX_EQ_COUNT ? mode : DSTAR_TX_EQ_NORMAL;
}

// Saved zero (including legacy Normal) selects Treble. Low cut and Bright keep
// their IDs. Selecting Normal explicitly now stores 3. Invalid bytes fall back to Normal.
static inline uint8_t dstar_tx_eq_from_stored(uint8_t stored)
{
	return stored == 0u ? DSTAR_TX_EQ_TREBLE : stored == DSTAR_TX_EQ_TREBLE ? DSTAR_TX_EQ_NORMAL :
		dstar_tx_eq_mode(stored);
}

static inline uint8_t dstar_tx_eq_to_stored(uint8_t mode)
{
	return mode == DSTAR_TX_EQ_TREBLE ? 0u : mode == DSTAR_TX_EQ_NORMAL ? (uint8_t)DSTAR_TX_EQ_TREBLE : mode;
}

static inline void dstar_tx_eq_reset(dstar_tx_eq_t *eq, uint8_t mode)
{
	eq->low_q8 = 0;
	eq->hp_q8 = 0;
	eq->hf1_q8 = 0;
	eq->hf2_q8 = 0;
	eq->mode = dstar_tx_eq_mode(mode);
}

// Low cut and Bright keep the existing high-pass filters. Treble adds the
// 160 Hz high-pass, second difference and higher shelf from jeffgus b50da3a8.
// Normal copies exactly. Other modes reserve a factor of two of headroom here; the caller
// restores it in the requested gain BEFORE peak limiting, never by clipping filtered PCM.
static inline void dstar_tx_eq_process(dstar_tx_eq_t *eq, const int16_t *in, int16_t *out, unsigned count)
{
	int32_t alpha = eq->mode == DSTAR_TX_EQ_BRIGHT ? 19 : 13;
	for (unsigned i = 0; i < count; i++) {
		if (eq->mode == DSTAR_TX_EQ_NORMAL) {
			out[i] = in[i];
			continue;
		}
		int32_t x = (int32_t)in[i] * 256;
		if (eq->mode != DSTAR_TX_EQ_TREBLE) {
			eq->low_q8 += (x - eq->low_q8) * alpha / 64;
			out[i] = (int16_t)((x - eq->low_q8) / 512);
			continue;
		}
		{
			eq->hp_q8 += (x - eq->hp_q8) / 8;
			x -= eq->hp_q8;		// at most twice full scale, on a step
			int32_t lift = (x - 2 * eq->hf1_q8 + eq->hf2_q8) / 32 * 3;
			eq->hf2_q8 = eq->hf1_q8;
			eq->hf1_q8 = x;
			x += lift;		// at most 2.75 times full scale
		}
		int32_t delta = (x - eq->low_q8) * 6 / 16;
		int32_t low = eq->low_q8 + delta;
		eq->low_q8 = low + delta;
		// The state is a convex average of input samples. The numerator is bounded by
		// 7 * 32768 * 256 (2.75 times that after Treble's high-pass and lift, under 2^31): int32 is safe, and
		// the halved output is saturated for their overshoot.
		int32_t y = (4 * x - 3 * low) / 2048;
		out[i] = (int16_t)(y > INT16_MAX ? INT16_MAX : y < INT16_MIN ? INT16_MIN : y);
	}
}

static inline uint16_t dstar_tx_eq_compensate_gain(uint16_t requested)
{
	uint32_t doubled = (uint32_t)requested * 2u;
	return (uint16_t)(doubled > UINT16_MAX ? UINT16_MAX : doubled);
}

#endif
