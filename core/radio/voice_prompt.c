// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP voice prompts (docs/spec/w2wfp.md 51): the phrase handed from the radio task to the audio side, and the clips
// decoded from 4-bit IMA ADPCM (the public IMA/DVI algorithm) into samples.
#include "config.h"
#include <string.h>
#include "radio/voice_prompt.h"

#if CONFIG_VOICE_PROMPTS
// The pack (voice/prompts.c) as weak references: without it their addresses are 0 and nothing is said. Not weak
// definitions with an empty value here: the compiler folded such a definition's 0 into every read, so a linked pack
// was never used (2026-12-15, E2.2 and P2.2: vp_available compiled to return 0)
extern const vp_clip_t vp_clips[VP_COUNT] __attribute__((weak));
extern const uint8_t vp_have __attribute__((weak));

static bool pack(void)
{
	const volatile uint8_t *have = &vp_have;	// read through: never a value the compiler assumes
	return have != NULL && *have != 0;
}

// Two phrases: the radio task writes the one the audio side isn't reading, then flips (beep_play's sequence orders it)
static uint8_t phrase[2][VP_PHRASE_MAX];
static uint8_t phrase_n[2];
static volatile uint8_t phrase_next;	// the one vp_gen_start takes

bool vp_available(void)
{
	return pack();
}

uint8_t vp_number(uint8_t *w, uint8_t cap, uint32_t n)
{
	uint8_t d[10], k = 0, out = 0;
	do {
		d[k++] = (uint8_t)(n % 10u);
		n /= 10u;
	} while (n != 0 && k < sizeof d);
	while (k > 0 && out < cap)
		w[out++] = (uint8_t)(VP_0 + d[--k]);
	return out;
}

bool vp_set(const uint8_t *w, uint8_t n)
{
	if (!pack() || n == 0)
		return false;
	uint8_t slot = (uint8_t)(phrase_next ^ 1u);
	if (n > VP_PHRASE_MAX)
		n = VP_PHRASE_MAX;
	memcpy(phrase[slot], w, n);
	phrase_n[slot] = n;
	phrase_next = slot;
	return true;
}

// Audio side
static const int16_t steps[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
	118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
	1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
	6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
	32767 };
static const int8_t index_step[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static struct {
	uint8_t w[VP_PHRASE_MAX], n, i;	// the phrase and the word playing
	uint32_t s;			// the sample of that word, past its end: the gap
	int32_t pred, amp;
	int8_t idx;
	bool on;
} g;

static void word_start(void)
{
	g.s = 0;
	g.pred = 0;
	g.idx = 0;
}

void vp_gen_start(int32_t amp_q15)
{
	uint8_t slot = phrase_next;
	memset(&g, 0, sizeof g);
	memcpy(g.w, phrase[slot], phrase_n[slot]);
	g.n = phrase_n[slot];
	g.amp = amp_q15;
	g.on = pack() && g.n != 0;
	word_start();
}

bool vp_gen_next(int32_t *v)
{
	while (g.on) {
		const vp_clip_t *c = g.w[g.i] < VP_COUNT ? &vp_clips[g.w[g.i]] : NULL;
		uint32_t len = c != NULL && c->data != NULL ? c->samples : 0;
		if (g.s < len) {
			uint8_t code = (uint8_t)((c->data[g.s >> 1] >> ((g.s & 1u) * 4u)) & 0xFu);
			int32_t step = steps[g.idx], d = step >> 3;
			if (code & 4)
				d += step;
			if (code & 2)
				d += step >> 1;
			if (code & 1)
				d += step >> 2;
			g.pred += code & 8 ? -d : d;
			g.pred = g.pred > 32767 ? 32767 : g.pred < -32768 ? -32768 : g.pred;
			int32_t idx = g.idx + index_step[code & 7];
			g.idx = (int8_t)(idx < 0 ? 0 : idx > 88 ? 88 : idx);
			g.s++;
			*v = (g.pred * g.amp) >> 15;
			return true;
		}
		if (len != 0 && g.s < len + VP_GAP_SAMPLES && g.i + 1u < g.n) {	// no gap for a word the pack lacks
			g.s++;
			*v = 0;
			return true;
		}
		if (++g.i >= g.n) {
			g.on = false;
			break;
		}
		word_start();
	}
	return false;
}
#endif
