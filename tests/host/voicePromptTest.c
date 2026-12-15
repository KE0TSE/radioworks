// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP voice prompts (docs/spec/w2wfp.md 51): the phrase handoff, the digits, and the IMA ADPCM decoder against a
// clip coded here, so the firmware's decoder matches tools/voice/make_prompts.py's coder.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "radio/voice_prompt.h"

static int checks, failures;
#define CHECK(c, ...) do { checks++; if (!(c)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// The coder, as tools/voice/make_prompts.py has it
static const int steps[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60,
	66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598,
	658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026,
	4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385,
	24623, 27086, 29794, 32767 };
static const int idx_step[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static void encode(const int16_t *x, int n, uint8_t *out)
{
	int pred = 0, idx = 0;
	memset(out, 0, (size_t)(n + 1) / 2);
	for (int i = 0; i < n; i++) {
		int step = steps[idx], diff = x[i] - pred, code = 0, d = step >> 3;
		if (diff < 0) { code = 8; diff = -diff; }
		if (diff >= step) { code |= 4; diff -= step; d += step; }
		if (diff >= step >> 1) { code |= 2; diff -= step >> 1; d += step >> 1; }
		if (diff >= step >> 2) { code |= 1; d += step >> 2; }
		pred += code & 8 ? -d : d;
		pred = pred > 32767 ? 32767 : pred < -32768 ? -32768 : pred;
		idx += idx_step[code & 7];
		idx = idx < 0 ? 0 : idx > 88 ? 88 : idx;
		out[i >> 1] |= (uint8_t)(code << ((i & 1) * 4));
	}
}

#define N	800	// 100 ms
static int16_t tone[N];
static uint8_t coded[N / 2];

// The pack: every word the same 100 ms tone (strong: replaces the empty one in voice_prompt.c)
const vp_clip_t vp_clips[VP_COUNT] = {
	[VP_0] = { coded, N }, [VP_1] = { coded, N }, [VP_2] = { coded, N }, [VP_3] = { coded, N }, [VP_4] = { coded, N },
	[VP_5] = { coded, N }, [VP_6] = { coded, N }, [VP_7] = { coded, N }, [VP_8] = { coded, N }, [VP_9] = { coded, N },
	[VP_ZONE] = { coded, N }, [VP_CHANNEL] = { coded, N }, [VP_VFO] = { coded, N }, [VP_FM] = { coded, N },
	[VP_DMR] = { coded, N }, [VP_NXDN] = { coded, N }, [VP_P25] = { coded, N },
};
const uint8_t vp_have = 1;

int main(void)
{
	for (int i = 0; i < N; i++)
		tone[i] = (int16_t)lround(20000.0 * sin(2 * M_PI * 440.0 * i / 8000.0));
	encode(tone, N, coded);

	uint8_t w[VP_PHRASE_MAX];
	CHECK(vp_number(w, 4, 0) == 1 && w[0] == VP_0, "0 is one word");
	CHECK(vp_number(w, 4, 205) == 3 && w[0] == VP_2 && w[1] == VP_0 && w[2] == VP_5, "205 digit by digit");
	CHECK(vp_number(w, 2, 12345) == 2, "cut at cap");
	CHECK(vp_available(), "a pack linked");

	// One word at full level decodes close to the tone it was coded from
	uint8_t one = VP_CHANNEL;
	CHECK(vp_set(&one, 1), "set");
	vp_gen_start(32767);
	int32_t v;
	double err = 0, pow = 0;
	int n = 0;
	while (vp_gen_next(&v)) {
		if (n >= 80 && n < N) {	// after the coder's first 10 ms, while its step adapts
			err += (double)(v - tone[n]) * (v - tone[n]);
			pow += (double)tone[n] * tone[n];
		}
		n++;
	}
	CHECK(n == N, "one word: %d samples", n);
	CHECK(10.0 * log10(pow / err) > 20.0, "decoded SNR %.1f dB", 10.0 * log10(pow / err));

	// Two words: each word, a gap between, none after the last
	uint8_t two[2] = { VP_ZONE, VP_1 };
	CHECK(vp_set(two, 2), "set two");
	vp_gen_start(16384);
	n = 0;
	int quiet = 0;
	int32_t peak = 0;
	while (vp_gen_next(&v)) {
		if (n >= N && n < N + (int)VP_GAP_SAMPLES)
			quiet += v == 0;
		if (labs(v) > peak)
			peak = labs(v);
		n++;
	}
	CHECK(n == 2 * N + (int)VP_GAP_SAMPLES, "two words: %d samples", n);
	CHECK(quiet == (int)VP_GAP_SAMPLES, "the gap is silent");
	CHECK(peak > 8000 && peak < 12000, "half level: peak %d", (int)peak);

	// A word the pack hasn't got is skipped, an empty phrase is refused
	uint8_t bad[2] = { 200, VP_1 };
	CHECK(vp_set(bad, 2), "set with a bad word");
	vp_gen_start(32767);
	n = 0;
	while (vp_gen_next(&v))
		n++;
	CHECK(n == N, "bad word skipped: %d", n);
	CHECK(!vp_set(two, 0), "empty phrase");

	printf("# voicePromptTest: %d checks, %s\n", checks, failures ? "FAILED" : "PASSED");
	return failures != 0;
}
