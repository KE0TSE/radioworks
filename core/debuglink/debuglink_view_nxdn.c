// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The nxdn section: NXDN conventional on the channel (docs/spec/nxdn.md 6, core/radio/radio_nxdn.h): the call heard,
// the settings, what the board's provider gives the rate, the engine's counters. The voice path's are the DMR side's
// (dmr_stats, ambe.*). "nxdn.built=0" without CONFIG_NXDN
#include "config.h"
#include "debuglink/debuglink.h"
#if CONFIG_NXDN
#include "radio/radio_nxdn.h"
#include "nxdn/nxdn.h"
#endif

void debuglink_view_nxdn(const radio_view_t *v, dl_text_t *t)
{
#if CONFIG_NXDN
	const radio_nxdn_view_t *n = &v->nxdn;
	radio_nxdn_settings_t s;
	radio_nxdn_stats_t c;

	// The call heard now, or the last one (on=0: the engine is not running on this channel)
	dl_text(t, "nxdn.built=1\nnxdn.on=%u\nnxdn.rx=%u\nnxdn.played=%u\nnxdn.enc=%u\nnxdn.unit=%u\nnxdn.late=%u\n",
		(n->flags & RADIO_NXDN_ON) != 0, (n->flags & RADIO_NXDN_RX) != 0, (n->flags & RADIO_NXDN_PLAYED) != 0,
		(n->flags & RADIO_NXDN_ENC) != 0, (n->flags & RADIO_NXDN_UNIT) != 0, (n->flags & RADIO_NXDN_LATE) != 0);
	dl_text(t, "nxdn.ran=%u\nnxdn.src=%u\nnxdn.dst=%u\nnxdn.emergency=%u\nnxdn.tx=%u\nnxdn.deny=%u\n", n->ran, n->src,
		n->dst, n->emergency, n->tx, v->tx_deny);
	// What the board's provider gives the rate in force (AIR_FIT_*: 1 receive, 2 transmit, 4 soft values, 32 rate
	// doubled, 32768 untested), each rate's too
	dl_text(t, "nxdn.fit=%u\nnxdn.fit4800=%u\nnxdn.fit9600=%u\n", n->fit, (unsigned)radio_nxdn_fit(false),
		(unsigned)radio_nxdn_fit(true));
	radio_nxdn_settings(&s);
	dl_text(t, "nxdn.rate=%u\nnxdn.rx_ran=%u\nnxdn.tx_ran=%u\nnxdn.rx_gid=%u\nnxdn.unit_id=%u\n",
		s.rate9600 ? 9600u : 4800u, s.rx_ran, s.tx_ran, s.rx_gid, s.unit_id);
	dl_text(t, "nxdn.unit_call=%u\nnxdn.tx_dst=%u\nnxdn.tx_emergency=%u\n", s.unit_call, s.tx_dst, s.emergency);
	if (radio_nxdn_in_force(&s)) {
		// What the engine runs on: a stored NXDN channel's own, else the settings above
		dl_text(t, "nxdn.run.rate=%u\nnxdn.run.rx_ran=%u\nnxdn.run.tx_ran=%u\nnxdn.run.rx_gid=%u\n",
			s.rate9600 ? 9600u : 4800u, s.rx_ran, s.tx_ran, s.rx_gid);
		dl_text(t, "nxdn.run.unit_id=%u\nnxdn.run.unit_call=%u\nnxdn.run.tx_dst=%u\n", s.unit_id, s.unit_call,
			s.tx_dst);
	}
	radio_nxdn_stats(&c);
	dl_text(t, "nxdn.begins=%u\nnxdn.begin_fails=%u\nnxdn.rx_calls=%u\nnxdn.tx_calls=%u\nnxdn.tx_filler=%u\n",
		(unsigned)c.begins, (unsigned)c.begin_fails, (unsigned)c.air.rx_calls, (unsigned)c.air.tx_calls,
		(unsigned)c.air.tx_filler);
	dl_text(t, "nxdn.frames=%u\nnxdn.lich_fail=%u\nnxdn.sacch_fail=%u\nnxdn.facch_fail=%u\nnxdn.voice=%u\n",
		(unsigned)c.frames, (unsigned)c.lich_fail, (unsigned)c.sacch_fail, (unsigned)c.facch_fail,
		(unsigned)c.voice);
	dl_text(t, "nxdn.voice_held=%u\nnxdn.fec_bits=%u\nnxdn.ran_rejects=%u\nnxdn.rx_chunks=%u\n",
		(unsigned)c.voice_held, (unsigned)c.fec_bits, (unsigned)c.ran_rejects, (unsigned)c.air.rx_chunks);
	dl_text(t, "nxdn.tx_underruns=%u\nnxdn.tx_syms=%u\nnxdn.tx_failed=%u\n", (unsigned)c.air.tx_underruns,
		(unsigned)c.air.tx_syms, (unsigned)c.air.tx_failed);
	// A radio whose modem plays the voice (dmr.modem_voice=1): its frames bypass the voice path's voice.rx_* counters
	dl_text(t, "nxdn.modem_frames=%u\nnxdn.modem_refused=%u\nnxdn.modem_tx_frames=%u\n", (unsigned)c.modem_frames,
		(unsigned)c.modem_refused, (unsigned)c.modem_tx_frames);
#else
	(void)v;
	dl_text(t, "nxdn.built=0\n");
#endif
}

// W2WFP (w2wfp.md 23.1): the messages heard other than VCALL and IDLE, oldest first, one line each:
// nxdn_msg.N=from,lich,hits,hex (from 1 a FACCH1 outside a superframe, 2 a FACCH1 in one, 3 a superframe's SACCH;
// lich ff: placed without one). nxdn_msg.lichs: the LICH values that reached the call layer, in hex
void debuglink_view_nxdn_msg(dl_text_t *t)
{
#if CONFIG_NXDN
	nxdn_msglog_t e;
	uint8_t lichs[16];
	uint8_t n = nxdn_msglog_get(0, &e);

	dl_text(t, "nxdn_msg.built=1\nnxdn_msg.total=%u\nnxdn_msg.count=%u\n", (unsigned)nxdn_msglog_total(), n);
	for (uint8_t i = 0; i < n; i++) {
		char hex[2 * NXDN_FACCH1_BYTES + 1];

		nxdn_msglog_get(i, &e);
		for (uint8_t k = 0; k < e.len; k++) {
			static const char digits[] = "0123456789abcdef";
			hex[2 * k] = digits[e.msg[k] >> 4];
			hex[2 * k + 1] = digits[e.msg[k] & 15];
		}
		hex[2 * e.len] = 0;
		dl_text(t, "nxdn_msg.%u=%u,%02x,%u,%s\n", i, e.from, e.lich, e.hits, hex);
	}
	nxdn_msglog_lichs(lichs);
	dl_text(t, "nxdn_msg.lichs=");
	for (uint16_t l = 0; l < 128; l++) {
		if (lichs[l >> 3] & (1u << (l & 7)))
			dl_text(t, "%02x ", l);
	}
	dl_text(t, "\n");
#else
	dl_text(t, "nxdn_msg.built=0\n");
#endif
}

// W2WFP (w2wfp.md 23.1): the frames dropped though their LICH is clean: nxdn_raw.lichs (hex), then each kept one,
// nxdn_raw.N=lich,hex (48 bytes: the 192 symbols as dibits, four to a byte, first in the high bits)
void debuglink_view_nxdn_raw(dl_text_t *t)
{
#if CONFIG_NXDN
	uint8_t lichs[16], b[NXDN_FRAME_BYTES], lich = 0;
	uint8_t n = nxdn_rawlog_get(0, &lich, b);

	nxdn_rawlog_lichs(lichs);
	dl_text(t, "nxdn_raw.built=1\nnxdn_raw.lichs=");
	for (uint16_t l = 0; l < 128; l++) {
		if (lichs[l >> 3] & (1u << (l & 7)))
			dl_text(t, "%02x ", l);
	}
	dl_text(t, "\nnxdn_raw.count=%u\n", n);
	for (uint8_t i = 0; i < n; i++) {
		static const char digits[] = "0123456789abcdef";
		char hex[2 * NXDN_FRAME_BYTES + 1];

		nxdn_rawlog_get(i, &lich, b);
		for (uint8_t k = 0; k < NXDN_FRAME_BYTES; k++) {
			hex[2 * k] = digits[b[k] >> 4];
			hex[2 * k + 1] = digits[b[k] & 15];
		}
		hex[2 * NXDN_FRAME_BYTES] = 0;
		dl_text(t, "nxdn_raw.%u=%02x,%s\n", i, lich, hex);
	}
#else
	dl_text(t, "nxdn_raw.built=0\n");
#endif
}

void debuglink_nxdn_reset(void)
{
#if CONFIG_NXDN
	radio_nxdn_reset_stats();
	nxdn_msglog_clear();
	nxdn_rawlog_clear();
#endif
}
