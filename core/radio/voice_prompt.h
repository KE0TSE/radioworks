// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP voice prompts (docs/spec/w2wfp.md 51): words spoken through the beep path (beep.c, BEEP_VOICE) when the
// channel, the zone or the mode changes, for a radio used by ear. The words are clips of 8 kHz 4-bit IMA ADPCM in a
// pack built outside the tree (tools/voice/make_prompts.py writes voice/prompts.c, never committed); without the pack
// vp_have is 0 and nothing is said.
#ifndef RFOUNDRY_VOICE_PROMPT_H
#define RFOUNDRY_VOICE_PROMPT_H

#include <stdbool.h>
#include <stdint.h>

// The words, in the pack's order. tools/voice/make_prompts.py reads this list: each line's comment says what is spoken
enum {
	VP_0,		// says "zero"
	VP_1,		// says "one"
	VP_2,		// says "two"
	VP_3,		// says "three"
	VP_4,		// says "four"
	VP_5,		// says "five"
	VP_6,		// says "six"
	VP_7,		// says "seven"
	VP_8,		// says "eight"
	VP_9,		// says "nine"
	VP_ZONE,	// says "zone"
	VP_CHANNEL,	// says "channel"
	VP_VFO,		// says "V F O"
	VP_FM,		// says "F M"
	VP_DMR,		// says "D M R"
	VP_NXDN,	// says "N X D N"
	VP_P25,		// says "P 25"
	VP_COUNT
};

typedef struct {
	const uint8_t *data;	// two samples a byte, the first in the low nibble; the coder starts at 0, step index 0
	uint16_t samples;
} vp_clip_t;

// The pack (voice/prompts.c), or the empty stand-in in voice_prompt.c
extern const vp_clip_t vp_clips[VP_COUNT];
extern const uint8_t vp_have;

#define VP_PHRASE_MAX	12u	// words in one phrase
#define VP_GAP_SAMPLES	480u	// 60 ms between words

// A number's words, digit by digit ("one two"): how many it put in w, up to cap
uint8_t vp_number(uint8_t *w, uint8_t cap, uint32_t n);
// Radio task: the phrase for the audio side to say next (beep_play(BEEP_VOICE) then plays it). False without a pack
bool vp_set(const uint8_t *w, uint8_t n);
bool vp_available(void);

// Audio side (beep.c): start the phrase set last, then its samples one at a time, false when it is over
void vp_gen_start(int32_t amp_q15);
bool vp_gen_next(int32_t *v);

#endif
