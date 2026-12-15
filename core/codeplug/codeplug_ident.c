// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP: the radio's identity per mode, global or per zone (docs/spec/w2wfp.md 50). The per-zone values are arrays in
// zone order, a fixed width per zone, cut after the last zone that has one: a zone past the end has none
#include "config.h"
#include "codeplug/codeplug_ident.h"
#include "codeplug/codeplug.h"
#include "codeplug/codeplug_kv.h"

#include <string.h>

static uint16_t zone = CODEPLUG_IDENT_NO_ZONE;

static const struct {
	uint16_t key;
	uint8_t width;
} zone_ids[CODEPLUG_IDENT_MODES] = {
	[CODEPLUG_IDENT_DMR] = { CODEPLUG_KEY_W2_ZONE_DMR_ID, 4 },
	[CODEPLUG_IDENT_NXDN] = { CODEPLUG_KEY_W2_ZONE_NXDN_ID, 2 },
	[CODEPLUG_IDENT_P25] = { CODEPLUG_KEY_W2_ZONE_P25_ID, 4 },
	[CODEPLUG_IDENT_MDC] = { CODEPLUG_KEY_W2_ZONE_MDC_ID, 2 },
};

void codeplug_ident_zone(uint16_t z)
{
	zone = z;
}

static uint32_t scope(void)
{
	uint8_t b[CODEPLUG_KV_SCALAR];
	uint32_t s = 0;

	if (zone == CODEPLUG_IDENT_NO_ZONE || !codeplug_kv_uint(b, codeplug_kv_get(CODEPLUG_KEY_W2_IDENT_ZONE, b, sizeof b), &s))
		return 0;
	return s;
}

uint32_t codeplug_ident_id(codeplug_ident_mode_t mode)
{
	uint8_t b[4] = { 0 };

	if (mode >= CODEPLUG_IDENT_MODES || !(scope() & CODEPLUG_IDENT_ZONE_ID(mode)))
		return 0;
	if (codeplug_kv_get_at(zone_ids[mode].key, (uint16_t)(zone * zone_ids[mode].width), b, zone_ids[mode].width) <= 0)
		return 0;
	return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
}

uint32_t codeplug_own_dmr_id(void)
{
#if CONFIG_DMR
	uint32_t id = codeplug_ident_id(CODEPLUG_IDENT_DMR);

	return id != 0 && id <= CODEPLUG_DMR_ID_MAX ? id : codeplug_dmr_id();
#else
	return 0;	// a build without DMR keeps no DMR ID
#endif
}

int codeplug_ident_alias(codeplug_ident_mode_t mode, char *out, uint16_t cap)
{
	bool nxdn = mode == CODEPLUG_IDENT_NXDN;
	uint16_t width = nxdn ? CODEPLUG_IDENT_NXDN_ALIAS_MAX : CODEPLUG_IDENT_DMR_ALIAS_MAX;
	uint16_t max = cap < width ? cap : width;
	int n = 0;

	if (cap == 0 || (mode != CODEPLUG_IDENT_DMR && !nxdn))
		return 0;
	if (scope() & (nxdn ? CODEPLUG_IDENT_ZONE_NXDN_ALIAS : CODEPLUG_IDENT_ZONE_DMR_ALIAS)) {
		n = codeplug_kv_get_at(nxdn ? CODEPLUG_KEY_W2_ZONE_NXDN_ALIAS : CODEPLUG_KEY_W2_ZONE_DMR_ALIAS,
				       (uint16_t)(zone * width), out, max);
		n = n <= 0 ? 0 : (int)strnlen(out, (size_t)(n < max ? n : max));	// a zone's is padded with NULs
	}
	if (n == 0) {
		n = codeplug_kv_get(nxdn ? CODEPLUG_KEY_W2_NXDN_ALIAS : CODEPLUG_KEY_W2_DMR_ALIAS, out, max);
		n = n <= 0 ? 0 : (int)strnlen(out, (size_t)(n < max ? n : max));
	}
	if (n < cap)
		out[n] = '\0';
	return n;
}

int codeplug_callsign(char *out, uint16_t cap)
{
	uint16_t max = cap - 1u < CODEPLUG_CALLSIGN_MAX ? (uint16_t)(cap - 1u) : CODEPLUG_CALLSIGN_MAX;
	int n;

	if (cap == 0)
		return 0;
	n = codeplug_kv_get(CODEPLUG_KEY_W2_CALLSIGN, out, max);
	n = n <= 0 ? 0 : (int)strnlen(out, (size_t)(n < max ? n : max));
	out[n] = '\0';
	return n;
}
