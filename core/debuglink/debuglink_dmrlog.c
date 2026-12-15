// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The DMR receive log on the debug link (DL_CMD_DMRLOG, docs/spec/debuglink.md 3.32): every non-voice burst the modem
// hands the call stack (CSBKs, headers, data blocks, LC headers and terminators), any color code, either slot, raw as
// received, for a host to record a control channel it has no decoder for. Only listens. The stack's task writes the
// ring, the debug link task reads it: one producer, one consumer. Its memory comes from the RTOS heap only while on.
#include "config.h"
#if CONFIG_DMR_RX_LOG	// the whole file
#include <string.h>
#include "debuglink/debuglink.h"
#include "debuglink/debuglink_proto.h"
#include "dmr/call/dmr_call.h"
#include "FreeRTOS.h"
#include "task.h"

#define RECS		64u	// about 4 s of a busy control channel's both slots
#define REC_BYTES	32u	// t_ms u32, kind u8, ts << 4 | cc u8, sync u8, flags u8, len u8, rssi i8, pad u16, payload 20
#define REC_PAYLOAD	20u	// a rate 1/2 burst's 12 octets whole (CSBK, headers), the start of a longer one
#define FLAG_CRC_OK	0x01u
#define FLAG_LC		0x02u	// lc_valid

typedef struct {
	volatile uint32_t head, tail;	// free running record counts
	volatile uint32_t dropped, seen;
	uint8_t ring[RECS][REC_BYTES];
} log_mem_t;

static log_mem_t *mem;

static inline void put32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)v;
	p[1] = (uint8_t)(v >> 8);
	p[2] = (uint8_t)(v >> 16);
	p[3] = (uint8_t)(v >> 24);
}

// The stack's task
static void on_burst(const dmr_burst_t *b, uint32_t now_ms)
{
	log_mem_t *m = mem;

	if (m == NULL)
		return;
	m->seen++;
	if (m->head - m->tail >= RECS) {
		m->dropped++;	// the host reads too slowly: the newest goes
		return;
	}
	uint8_t *r = m->ring[m->head % RECS];
	uint8_t n = b->len < REC_PAYLOAD ? b->len : REC_PAYLOAD;
	put32(r, now_ms);
	r[4] = b->kind;
	r[5] = (uint8_t)((b->ts & 0x0F) << 4 | (b->cc & 0x0F));
	r[6] = b->sync;
	r[7] = (uint8_t)((b->crc_ok ? FLAG_CRC_OK : 0u) | (b->lc_valid ? FLAG_LC : 0u));
	r[8] = b->len;
	r[9] = (uint8_t)(int8_t)(b->rssi_dbm < -128 ? -128 : b->rssi_dbm > 0 ? 0 : b->rssi_dbm);
	r[10] = r[11] = 0;
	memset(r + 12, 0, REC_PAYLOAD);
	memcpy(r + 12, b->payload, n);
	m->head++;	// published last
}

static size_t st(uint8_t *out, uint8_t s)
{
	out[0] = s;
	return 1;
}

static size_t counts(uint8_t *out, uint8_t s)
{
	log_mem_t *m = mem;

	out[0] = s;
	out[1] = m != NULL ? 1u : 0u;
	put32(out + 2, m != NULL ? m->seen : 0u);
	put32(out + 6, m != NULL ? m->dropped : 0u);
	return 10;
}

size_t debuglink_cmd_dmrlog(const uint8_t *req, uint16_t len, uint8_t *out, size_t cap)
{
	if (len < 1u || cap < 10u)
		return st(out, DL_ST_BAD_ARG);
	switch (req[0]) {
	case DL_DMRLOG_START:
		if (mem == NULL) {
			log_mem_t *m = pvPortMalloc(sizeof(log_mem_t));
			if (m == NULL)
				return st(out, DL_ST_BUSY);
			memset(m, 0, sizeof *m);
			mem = m;
			dmr_call_set_rx_log(on_burst);
		}
		return counts(out, DL_ST_OK);
	case DL_DMRLOG_STOP:
		if (mem != NULL) {
			log_mem_t *m = mem;
			dmr_call_set_rx_log(NULL);
			mem = NULL;
			// The stack's task may be inside on_burst with the old pointer: let it run past before the memory goes
			vTaskDelay(pdMS_TO_TICKS(50));
			vPortFree(m);
		}
		return counts(out, DL_ST_OK);
	case DL_DMRLOG_STATUS:
		return counts(out, DL_ST_OK);
	case DL_DMRLOG_READ: {
		// -> status, on, seen, dropped, count u8, then count records
		log_mem_t *m = mem;
		size_t n = counts(out, DL_ST_OK) + 1u;
		uint8_t k = 0;
		while (m != NULL && m->tail != m->head && n + REC_BYTES <= cap) {
			memcpy(out + n, m->ring[m->tail % RECS], REC_BYTES);
			m->tail++;
			n += REC_BYTES;
			k++;
		}
		out[10] = k;
		return n;
	}
	default:
		return st(out, DL_ST_BAD_ARG);
	}
}
#endif	// CONFIG_DMR_RX_LOG
