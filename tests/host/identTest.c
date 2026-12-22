// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP (docs/spec/w2wfp.md 50): the identity per zone, codeplug_ident.c against a fake settings area
#include <stdio.h>
#include <string.h>
#include "codeplug/codeplug_ident.h"
#include "codeplug/codeplug_kv.h"

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

// The fake area: a few keys, each a value of up to 64 bytes
static struct {
	uint16_t key;
	uint8_t len;
	uint8_t v[64];
} kv[12];
static int kv_n;
static uint32_t dmr_id = 3185370;

static void kv_set(uint16_t key, const void *v, uint8_t len)
{
	kv[kv_n].key = key;
	kv[kv_n].len = len;
	memcpy(kv[kv_n].v, v, len);
	kv_n++;
}

int codeplug_kv_get_at(uint16_t key, uint16_t offset, void *buf, uint16_t max)
{
	for (int i = 0; i < kv_n; i++) {
		if (kv[i].key != key)
			continue;
		if (offset >= kv[i].len)
			return 0;
		uint16_t n = (uint16_t)(kv[i].len - offset);
		memcpy(buf, kv[i].v + offset, n < max ? n : max);
		return n;
	}
	return -1;
}

int codeplug_kv_get(uint16_t key, void *buf, uint16_t max)
{
	return codeplug_kv_get_at(key, 0, buf, max);
}

uint32_t codeplug_dmr_id(void)
{
	return dmr_id;
}

// KE0TSE: the radio name, the callsign's fallback
static char radio_name[CODEPLUG_NAME_LEN + 1];
void codeplug_radio_name(char out[CODEPLUG_NAME_LEN + 1])
{
	memcpy(out, radio_name, sizeof radio_name);
}

static int call(const char *name, char *out)
{
	strncpy(radio_name, name, sizeof radio_name - 1);
	return codeplug_callsign(out, CODEPLUG_CALLSIGN_MAX + 1);
}

// KE0TSE: the callsign with no Identity callsign set: the radio name when it is one (before any 0x8058 is set)
static void test_callsign_fallback(void)
{
	char c[CODEPLUG_CALLSIGN_MAX + 1];
	CHECK(call("KE0TSE", c) == 6 && !strcmp(c, "KE0TSE"));
	CHECK(call("ke0tse", c) == 6 && !strcmp(c, "KE0TSE"));
	CHECK(call("  KE0TSE Joe", c) == 6 && !strcmp(c, "KE0TSE"));
	CHECK(call("KE0TSE-7", c) == 6 && !strcmp(c, "KE0TSE"));
	CHECK(call("W1AW", c) == 4 && call("9A1AA", c) == 5 && call("VE3/KE0TSE", c) == 10 && call("KE0TSE/P", c) == 8);
	CHECK(call("2E0ABC", c) == 6 && call("K1A", c) == 3);
	// not callsigns: nothing sent
	static const char *no[] = { "", "Joe's radio", "DM32", "Radio 1", "N0CALL1", "12345", "ABCDEF", "KE0TSEXYZ", "K/E/0", "MMCOMTECH" };
	for (unsigned i = 0; i < sizeof no / sizeof no[0]; i++) {
		memset(radio_name, 0, sizeof radio_name);
		CHECK(call(no[i], c) == 0 && c[0] == '\0');
	}
	memset(radio_name, 0, sizeof radio_name);
}

int main(void)
{
	char a[CODEPLUG_IDENT_DMR_ALIAS_MAX + 1];
	char nx[CODEPLUG_IDENT_NXDN_ALIAS_MAX];

	test_callsign_fallback();
	// Identity's callsign wins over the radio name
	strcpy(radio_name, "W1AW");
	kv_set(CODEPLUG_KEY_W2_CALLSIGN, "KE0TSE", 6);
	CHECK(codeplug_callsign(a, CODEPLUG_CALLSIGN_MAX + 1) == 6 && !strcmp(a, "KE0TSE"));
	memset(radio_name, 0, sizeof radio_name);

	// Nothing per zone: the global DMR ID, no zone IDs, the global aliases
	static const char g_nx[] = "W2WFP PORT";
	kv_set(CODEPLUG_KEY_W2_NXDN_ALIAS, g_nx, (uint8_t)strlen(g_nx));
	codeplug_ident_zone(1);
	CHECK(codeplug_own_dmr_id() == 3185370);
	CHECK(codeplug_ident_id(CODEPLUG_IDENT_NXDN) == 0);
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_DMR, a, sizeof a) == 0 && a[0] == '\0');	// the caller sends the radio name
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_NXDN, nx, sizeof nx) == 10 && !memcmp(nx, "W2WFP PORT", 10));

	// Per zone: DMR and MDC IDs, both aliases. Zone 0 has its own, zone 1 none (the arrays are cut after zone 0 for
	// DMR, MDC has a 0 for zone 1)
	const uint8_t scope = CODEPLUG_IDENT_ZONE_ID(CODEPLUG_IDENT_DMR) | CODEPLUG_IDENT_ZONE_ID(CODEPLUG_IDENT_MDC) |
			      CODEPLUG_IDENT_ZONE_DMR_ALIAS | CODEPLUG_IDENT_ZONE_NXDN_ALIAS;
	kv_set(CODEPLUG_KEY_W2_IDENT_ZONE, &scope, 1);
	const uint8_t dmr_ids[] = { 0x5B, 0x9A, 0x30, 0x00 };	// 3185243
	kv_set(CODEPLUG_KEY_W2_ZONE_DMR_ID, dmr_ids, sizeof dmr_ids);
	const uint8_t mdc_ids[] = { 0x2B, 0x1A, 0x00, 0x00, 0x42, 0x00 };	// zone 0 1A2B, zone 2 0042
	kv_set(CODEPLUG_KEY_W2_ZONE_MDC_ID, mdc_ids, sizeof mdc_ids);
	const uint8_t nxdn_ids[] = { 0xD2, 0x04 };	// set, but the NXDN ID isn't per zone: unused
	kv_set(CODEPLUG_KEY_W2_ZONE_NXDN_ID, nxdn_ids, sizeof nxdn_ids);
	uint8_t dal[2 * CODEPLUG_IDENT_DMR_ALIAS_MAX] = { 0 };
	memcpy(dal, "EOC ONE", 7);
	memcpy(dal + CODEPLUG_IDENT_DMR_ALIAS_MAX, "SIXTEEN CHARS OK", 16);	// zone 1: all 16, no NUL
	kv_set(CODEPLUG_KEY_W2_ZONE_DMR_ALIAS, dal, sizeof dal);
	uint8_t nal[CODEPLUG_IDENT_NXDN_ALIAS_MAX] = { 0 };
	memcpy(nal, "EOC NX", 6);
	kv_set(CODEPLUG_KEY_W2_ZONE_NXDN_ALIAS, nal, sizeof nal);

	codeplug_ident_zone(0);
	CHECK(codeplug_own_dmr_id() == 3185243);
	CHECK(codeplug_ident_id(CODEPLUG_IDENT_MDC) == 0x1A2B);
	CHECK(codeplug_ident_id(CODEPLUG_IDENT_NXDN) == 0);	// not per zone
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_DMR, a, sizeof a) == 7 && !strcmp(a, "EOC ONE"));
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_NXDN, nx, sizeof nx) == 6 && !memcmp(nx, "EOC NX", 6));

	codeplug_ident_zone(1);
	CHECK(codeplug_own_dmr_id() == 3185370);	// past the DMR array: the global one
	CHECK(codeplug_ident_id(CODEPLUG_IDENT_MDC) == 0);
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_DMR, a, sizeof a) == 16 && !strcmp(a, "SIXTEEN CHARS OK"));
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_NXDN, nx, sizeof nx) == 10 && !memcmp(nx, "W2WFP PORT", 10));	// the global

	codeplug_ident_zone(2);
	CHECK(codeplug_ident_id(CODEPLUG_IDENT_MDC) == 0x42);

	// The VFO: the global ones whatever the zones hold
	codeplug_ident_zone(CODEPLUG_IDENT_NO_ZONE);
	CHECK(codeplug_own_dmr_id() == 3185370);
	CHECK(codeplug_ident_id(CODEPLUG_IDENT_MDC) == 0);
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_DMR, a, sizeof a) == 0);

	// A small buffer takes what fits, without a terminator when full
	codeplug_ident_zone(0);
	char small[4];
	CHECK(codeplug_ident_alias(CODEPLUG_IDENT_DMR, small, sizeof small) == 4 && !memcmp(small, "EOC ", 4));

	printf("# identTest: %d checks, %d failures\n", checks, failures);
	if (failures == 0)
		printf("# identTest PASSED\n");
	return failures == 0 ? 0 : 1;
}
