// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP: the radio's identity per mode, global or per zone (docs/spec/w2wfp.md 50). Each mode's ID, and the DMR and
// NXDN talk alias, is the codeplug's global one unless the codeplug sets that one per zone and the zone in use has its
// own. A channel's own ID still comes first (the callers check it). The VFO uses the global ones
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
	CODEPLUG_IDENT_DMR = 0,
	CODEPLUG_IDENT_NXDN = 1,
	CODEPLUG_IDENT_P25 = 2,
	CODEPLUG_IDENT_MDC = 3,
	CODEPLUG_IDENT_MODES = 4,
} codeplug_ident_mode_t;

// The scope key's bits (CODEPLUG_KEY_W2_IDENT_ZONE): the IDs per zone by mode, and the two aliases
#define CODEPLUG_IDENT_ZONE_ID(mode)	(1u << (mode))
#define CODEPLUG_IDENT_ZONE_DMR_ALIAS	0x10u
#define CODEPLUG_IDENT_ZONE_NXDN_ALIAS	0x20u

#define CODEPLUG_IDENT_NO_ZONE		0xFFFFu
// The alias lengths: DMR's own limit here (the radio sends it as an 8-bit talker alias), NXDN's the Kenwood form's
#define CODEPLUG_IDENT_DMR_ALIAS_MAX	16u
#define CODEPLUG_IDENT_NXDN_ALIAS_MAX	14u

// The zone in use, CODEPLUG_IDENT_NO_ZONE for the VFO or none
void codeplug_ident_zone(uint16_t zone);
// The zone's own ID for mode when the codeplug sets that mode's ID per zone and the zone has one, else 0
uint32_t codeplug_ident_id(codeplug_ident_mode_t mode);
// The radio's DMR ID in use: the zone's when it has one (above), else the codeplug's (codeplug_dmr_id), 0 = none
uint32_t codeplug_own_dmr_id(void);
// The talk alias for mode (DMR or NXDN): the zone's when the codeplug sets the alias per zone and the zone has one,
// else the global one. At most cap bytes go to out, NUL-terminated when there is room; returns the length, 0 = none
int codeplug_ident_alias(codeplug_ident_mode_t mode, char *out, uint16_t cap);
// The callsign the radio sends (the CW ID, APRS), NUL terminated: its length, 0 none set. Identity's callsign (0x8058);
// KE0TSE: with none, the radio name's first word when it has a callsign's shape (codeplug_callsign_shape), since
// the MM ComTech editor and the stock CPS put the callsign there. A name that isn't one is never sent (w2wfp.md 50)
#define CODEPLUG_CALLSIGN_MAX	10u
int codeplug_callsign(char *out, uint16_t cap);
// KE0TSE: Identity's callsign alone (key 0x8058), without the radio name: its length, 0 none set (APRS > Callsign)
int codeplug_identity_callsign(char *out, uint16_t cap);
// Whether s (upper case) looks like an amateur callsign: a prefix of 1 to 3 letters and digits with a letter in it,
// a digit, then 1 to 4 letters ("KE0TSE", "W1AW", "9A1AA", "VE3XYZ"); a "/" part before or after is allowed
bool codeplug_callsign_shape(const char *s);
