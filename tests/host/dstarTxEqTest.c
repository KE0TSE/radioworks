// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 lyra XE1POC
// Tone response, continuity and transient headroom before the microphone limiter; the encoder's voicing gate.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "dstar/tx_eq.h"
#include "radio/mic_gain_pcm.h"
#include "dstar/ambe2400.h"

static unsigned checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; printf("FAIL %u: %s\n", __LINE__, #c); } } while (0)
#define BLOCK 160u

static void test_normal_and_reset(void)
{
	CHECK(dstar_tx_eq_from_stored(0) == DSTAR_TX_EQ_TREBLE);
	CHECK(dstar_tx_eq_from_stored(1) == DSTAR_TX_EQ_LOW_CUT);
	CHECK(dstar_tx_eq_from_stored(2) == DSTAR_TX_EQ_BRIGHT);
	CHECK(dstar_tx_eq_from_stored(3) == DSTAR_TX_EQ_NORMAL);
	CHECK(dstar_tx_eq_from_stored(255) == DSTAR_TX_EQ_NORMAL);
	for (uint8_t i = 0; i < DSTAR_TX_EQ_COUNT; i++)
		CHECK(dstar_tx_eq_from_stored(dstar_tx_eq_to_stored(i)) == i);
	int16_t in[BLOCK], out[BLOCK], first[BLOCK], split[BLOCK];
	for (unsigned i = 0; i < BLOCK; i++)
		in[i] = (int16_t)(i * 397u - 31760u);
	dstar_tx_eq_t eq;
	for (unsigned mode = 0; mode <= UINT8_MAX; mode++) {
		dstar_tx_eq_reset(&eq, (uint8_t)mode);
		if (mode > DSTAR_TX_EQ_NORMAL && mode < DSTAR_TX_EQ_COUNT)
			continue;
		dstar_tx_eq_process(&eq, in, out, BLOCK);
		CHECK(eq.mode == DSTAR_TX_EQ_NORMAL && memcmp(in, out, sizeof in) == 0);
	}
	for (unsigned mode = DSTAR_TX_EQ_LOW_CUT; mode < DSTAR_TX_EQ_COUNT; mode++) {
		dstar_tx_eq_reset(&eq, (uint8_t)mode);
		dstar_tx_eq_process(&eq, in, first, BLOCK);
		dstar_tx_eq_process(&eq, in, out, BLOCK);
		dstar_tx_eq_reset(&eq, (uint8_t)mode);
		dstar_tx_eq_process(&eq, in, out, BLOCK);
		CHECK(memcmp(first, out, sizeof first) == 0);
		dstar_tx_eq_reset(&eq, (uint8_t)mode);
		dstar_tx_eq_process(&eq, in, split, 37);
		dstar_tx_eq_process(&eq, in + 37, split + 37, BLOCK - 37);
		CHECK(memcmp(first, split, sizeof first) == 0);
		memcpy(out, in, sizeof in);
		dstar_tx_eq_reset(&eq, (uint8_t)mode);
		dstar_tx_eq_process(&eq, out, out, BLOCK);
		CHECK(memcmp(first, out, sizeof first) == 0);
	}
}

static double response(uint8_t mode, unsigned hz)
{
	dstar_tx_eq_t eq;
	dstar_tx_eq_reset(&eq, mode);
	double in_energy = 0, out_energy = 0;
	for (unsigned b = 0; b < 50; b++) {
		int16_t in[BLOCK], out[BLOCK];
		for (unsigned i = 0; i < BLOCK; i++)
			in[i] = (int16_t)lround(4000 * sin(2 * M_PI * hz * (b * BLOCK + i) / 8000));
		dstar_tx_eq_process(&eq, in, out, BLOCK);
		uint16_t gain = mic_gain_limit_q8(out, BLOCK, dstar_tx_eq_compensate_gain(256));
		CHECK(gain == 512);
		if (b < 10)
			continue;
		for (unsigned i = 0; i < BLOCK; i++) {
			double y = (int32_t)out[i] * gain / 256;
			in_energy += (double)in[i] * in[i];
			out_energy += y * y;
		}
	}
	return sqrt(out_energy / in_energy);
}

static void test_response(void)
{
	// Independent transfer-function values, calculated at 8 kHz with Python's complex arithmetic.
	static const unsigned hz[] = { 100, 300, 600, 1500, 3000 };
	static const double expected[3][5] = {
		{ 0.291189, 0.641407, 0.802451, 0.874529, 0.885986 },
		{ 0.181556, 0.463825, 0.668149, 0.798949, 0.823544 },
		{ .122136, .252792, .386780, .681065, 1.131293 },
	};
	for (unsigned mode = DSTAR_TX_EQ_LOW_CUT; mode < DSTAR_TX_EQ_COUNT; mode++)
		for (unsigned f = 0; f < sizeof hz / sizeof hz[0]; f++) {
			double gain = response((uint8_t)mode, hz[f]);
			CHECK(fabs(gain - expected[mode - 1][f]) < .002);
		}
}

static void test_headroom(void)
{
	uint32_t rng = 1;
	bool limited = false;
	CHECK(dstar_tx_eq_compensate_gain(UINT16_MAX) == UINT16_MAX);
	for (unsigned mode = DSTAR_TX_EQ_LOW_CUT; mode < DSTAR_TX_EQ_COUNT; mode++) {
		dstar_tx_eq_t eq;
		dstar_tx_eq_reset(&eq, (uint8_t)mode);
		for (unsigned block = 0; block < 1000; block++) {
			int16_t in[BLOCK], out[BLOCK];
			for (unsigned i = 0; i < BLOCK; i++) {
				rng = rng * 1664525u + 1013904223u;
				in[i] = block < 2 ? (block == 0 ? INT16_MIN : INT16_MAX) :
					block < 4 ? (i & 1 ? INT16_MIN : INT16_MAX) : (int16_t)(rng >> 16);
			}
			dstar_tx_eq_process(&eq, in, out, BLOCK);
			if (mode == DSTAR_TX_EQ_TREBLE) {
				CHECK(eq.low_q8 >= -11 * 32768 * 64 && eq.low_q8 <= 11 * 32768 * 64);
			} else {
				CHECK(eq.low_q8 >= -8388608 && eq.low_q8 <= 8388352);
			}
			uint16_t requested = dstar_tx_eq_compensate_gain((uint16_t)(32u * mic_gain_step_q8(10)));
			uint16_t gain = mic_gain_limit_q8(out, BLOCK, requested);
			limited |= gain < requested;
			for (unsigned i = 0; i < BLOCK; i++) {
				if (mode != DSTAR_TX_EQ_TREBLE) {
					CHECK(out[i] >= -28672 && out[i] <= 28672);
				}
				int32_t y = (int32_t)out[i] * gain / 256;
				CHECK(y >= INT16_MIN && y <= INT16_MAX);
			}
		}
		int16_t zero[BLOCK] = {0}, out[BLOCK];
		dstar_tx_eq_process(&eq, zero, out, BLOCK);
		CHECK(out[BLOCK - 1] == 0);
	}
	CHECK(limited);
}

// A hum (three steady tones) is periodic enough for the periodic score alone, so the encoder's looser upper-band
// voicing waits for a frame well above the background it tracks
static void hum(int16_t pcm[BLOCK], unsigned frame, double amplitude)
{
	for (unsigned i = 0; i < BLOCK; i++) {
		double t = (frame * BLOCK + i) / 8000.0;
		pcm[i] = (int16_t)lround(amplitude * (sin(2 * M_PI * 300 * t) + .8 * sin(2 * M_PI * 460 * t) +
			.5 * sin(2 * M_PI * 690 * t)) / 2.3);
	}
}

// A voice-like pulse train at 125 Hz: every harmonic up to 4 kHz
static void voice(int16_t pcm[BLOCK], unsigned frame, double amplitude)
{
	for (unsigned i = 0; i < BLOCK; i++) {
		unsigned n = (frame * BLOCK + i) % 64u;
		pcm[i] = (int16_t)lround(amplitude * exp(-(double)n / 6) * cos(2 * M_PI * n / 16));
	}
}

// Reference AMBE table packed with band zero in the least significant bit.
static void test_voicing_codes(void)
{
	static const uint8_t masks[] = {
		0x00, 0xc0, 0x30, 0xf0, 0x0c, 0xcc, 0x3c, 0xfc,
		0x03, 0xc3, 0x33, 0xf3, 0x0f, 0xcf, 0x3f, 0xff
	};
	for (unsigned code = 0; code < 16; code++) {
		uint8_t bits[DSTAR_AMBE_BITS] = { 0 };
		for (unsigned i = 0; i < 4; i++)
			bits[38 + i] = (code >> (3u - i)) & 1u;
		for (unsigned pitch = 0; pitch < 120; pitch++) {
			for (unsigned i = 0; i < 6; i++)
				bits[i] = (pitch >> (6u - i)) & 1u;
			bits[48] = pitch & 1u;
			dstar_ambe_history_t history = { 0 };
			mbe_params_t p;
			CHECK(dstar_ambe_unpack(&history, bits, &p) == DSTAR_VOICE_OK);
			for (int i = 0; i < p.L; i++) {
				unsigned band = ((p.w0 >> 12) * (i + 1u)) >> 16;
				CHECK(p.v[i] == ((masks[code] >> (band < 8 ? band : 7)) & 1u));
			}
		}
	}
}

static void test_voicing_gate(void)
{
	static dstar_ambe_t c;
	int16_t pcm[BLOCK];
	uint8_t bits[DSTAR_AMBE_BITS];
	dstar_ambe_reset(&c);
	CHECK(c.floor == INT16_MAX && c.estimate.confident == 0);
	unsigned frame = 0, open = 0;
	for (unsigned i = 0; i < 100; i++, frame++) {
		hum(pcm, frame, 1000);
		dstar_ambe_encode(&c, pcm, bits);
		open += c.estimate.confident != 0;
	}
	CHECK(open == 0);			// a steady background never opens it
	int16_t floor = c.floor;
	open = 0;
	for (unsigned i = 0; i < 25; i++, frame++) {
		voice(pcm, frame, 12000);
		dstar_ambe_encode(&c, pcm, bits);
		open += c.estimate.confident != 0;
	}
	CHECK(open == 25);			// speech well above it does, every frame
	CHECK(c.floor > floor && c.floor < floor + 10);	// and lifts the floor only slowly
	open = 0;
	unsigned late = 0;
	for (unsigned i = 0; i < 400; i++, frame++) {
		hum(pcm, frame, 4000);	// the background 12 dB louder: open at first, closed once the floor follows
		dstar_ambe_encode(&c, pcm, bits);
		open += c.estimate.confident != 0;
		late += i >= 300 && c.estimate.confident != 0;
	}
	CHECK(open > 0 && late == 0);
	for (unsigned i = 0; i < BLOCK; i++)
		pcm[i] = 0;
	dstar_ambe_encode(&c, pcm, bits);	// silence: the floor drops at once
	CHECK(c.floor == 0 && c.estimate.confident == 0);
	dstar_ambe_reset(&c);
	CHECK(c.floor == INT16_MAX);
}

int main(void)
{
	test_normal_and_reset();
	test_response();
	test_headroom();
	test_voicing_codes();
	test_voicing_gate();
	printf("dstarTxEqTest: %u checks, %s\n", checks, failures ? "FAILED" : "PASSED");
	return failures != 0;
}
