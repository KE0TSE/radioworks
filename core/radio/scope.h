// SPDX-License-Identifier: MIT
// Copyright (c) 2026 KE0TSE
// The spectrum scope (Tools > Spectrum scope, docs/spec/radio-features.md 2.4): the receiver's level across a band of
// frequencies around a center, swept a few points at a time by the radio core while the receiver is idle. No hardware
// here: the radio core (radio_sm.c) asks the board for each level (hal_radio_t.scope_rssi) and puts it in.
//
// The UI writes what it wants into radio_scope_want and starts the scope (radio_req_scope); each sweep starts from a
// copy of it, so a change takes effect at the next sweep. radio_scope holds the last level of every bin; seq moves on
// each batch, so the UI knows when to draw
#ifndef RADIO_SCOPE_H
#define RADIO_SCOPE_H

#include <stdint.h>
#include <stdbool.h>

#define SCOPE_BINS_MIN		16u
#define SCOPE_BINS_MAX		128u
#define SCOPE_STEP_MIN_HZ	1000u
#define SCOPE_STEP_MAX_HZ	1000000u
#define SCOPE_DWELL_MIN_US	300u
#define SCOPE_DWELL_MAX_US	10000u
#define SCOPE_DWELL_DEFAULT_US	1000u
#define SCOPE_DBM_OFFSET	160	// level[]: dBm + this (1..255), 0 = no reading (a frequency the receiver can't tune)
// The radio task spends about this long sweeping in one poll; a point costs its dwell and about SCOPE_POINT_US of bus
// writes and reads
#define SCOPE_BATCH_US		12000u
#define SCOPE_POINT_US		400u

typedef struct {
	uint32_t center_hz;	// the frequency at bin bins / 2
	uint32_t step_hz;	// between bins
	uint16_t dwell_us;	// the receiver settles this long at a point before its level is read
	uint8_t bins;
	uint8_t listen;		// 1: back on the channel between batches, and the sweep pauses while it is heard
} scope_cfg_t;

typedef struct {
	scope_cfg_t cfg;	// this sweep's
	uint8_t level[SCOPE_BINS_MAX];
	uint8_t next;		// the next bin read
	uint16_t sweeps;	// sweeps finished
	uint16_t seq;		// moves on each batch
} scope_t;

extern scope_t radio_scope;			// the radio task's: read by the UI
extern volatile scope_cfg_t radio_scope_want;	// the UI's: copied at each sweep's start

// want made valid: bins, step and dwell held to their ranges, a center of 0 left 0 (no sweep)
scope_cfg_t scope_cfg_fixed(scope_cfg_t want);
// Bin i's frequency (0 below the bottom of the scale)
uint32_t scope_bin_hz(const scope_cfg_t *c, uint8_t i);
// A new scope: every bin cleared, the first sweep from want
void scope_begin(scope_t *s, const scope_cfg_t *want);
// The next point's frequency; 0: nothing to sweep (center 0)
uint32_t scope_point_hz(const scope_t *s);
// The level read at that point (INT16_MIN: not tunable): stored, and on to the next. At the end of a sweep the next
// starts from want (NULL: the same). True when a sweep ended
bool scope_put(scope_t *s, int16_t dbm, const scope_cfg_t *want);
// How many points one poll sweeps with this dwell (at least 1, at most a sweep)
uint8_t scope_batch(const scope_cfg_t *c);
// The strongest bin (0 when none read)
uint8_t scope_peak_bin(const scope_t *s);

#endif
