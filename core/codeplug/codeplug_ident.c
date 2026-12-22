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

// KE0TSE: the base of a callsign: a prefix of 1 to 3 letters and digits with a letter in it, a digit, 1 to 4 letters
static bool base_shape(const char *s, size_t n)
{
	size_t d = n;
	while (d > 0 && s[d - 1] >= 'A' && s[d - 1] <= 'Z')
		d--;	// s[d..n) the suffix
	if (n - d < 1 || n - d > 4 || d < 2 || !(s[d - 1] >= '0' && s[d - 1] <= '9') || d - 1 > 3)
		return false;
	bool letter = false;
	for (size_t i = 0; i < d - 1; i++) {
		if (s[i] >= 'A' && s[i] <= 'Z')
			letter = true;
		else if (!(s[i] >= '0' && s[i] <= '9'))
			return false;
	}
	return letter;
}

bool codeplug_callsign_shape(const char *s)
{
	size_t n = strlen(s), start = 0, end = n;
	if (n < 3 || n > CODEPLUG_CALLSIGN_MAX)
		return false;
	for (size_t i = 0; i < n; i++)
		if (!((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9') || s[i] == '/'))
			return false;
	// at most one "/": a country prefix (VE3/) or a suffix (/P, /M): the longer side is the callsign
	const char *slash = strchr(s, '/');
	if (slash != NULL) {
		size_t at = (size_t)(slash - s);
		if (strchr(slash + 1, '/') != NULL)
			return false;
		if (at >= n - at - 1)
			end = at;
		else
			start = at + 1;
	}
	return base_shape(s + start, end - start);
}

int codeplug_identity_callsign(char *out, uint16_t cap)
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

int codeplug_callsign(char *out, uint16_t cap)
{
	uint16_t max = cap - 1u < CODEPLUG_CALLSIGN_MAX ? (uint16_t)(cap - 1u) : CODEPLUG_CALLSIGN_MAX;
	int n;

	if (cap == 0)
		return 0;
	n = codeplug_identity_callsign(out, cap);
	if (n != 0)
		return n;
	// KE0TSE: no Identity callsign: the radio name's first word, upper case, when it is a callsign ("KE0TSE",
	// "ke0tse Joe", "KE0TSE-7" give KE0TSE; "Joe's radio" gives none)
	char name[CODEPLUG_NAME_LEN + 1], word[CODEPLUG_CALLSIGN_MAX + 1];
	codeplug_radio_name(name);
	const char *p = name;
	size_t k = 0;
	while (*p == ' ')
		p++;
	while (p[k] != '\0' && p[k] != ' ' && p[k] != '-' && k < CODEPLUG_CALLSIGN_MAX) {
		char c = p[k];
		word[k++] = c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
	}
	word[k] = '\0';
	if (!(p[k] == '\0' || p[k] == ' ' || p[k] == '-') || k > max || !codeplug_callsign_shape(word))
		return 0;
	memcpy(out, word, k + 1u);
	return (int)k;
}
