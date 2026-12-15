// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// DM-32UV diagnostics page lines: raw readings for bench checks (cached values only, no bus traffic)
#include <stddef.h>
#include <string.h>
#include "dm32.h"
#include "config.h"
#include "platform.h"
#include "dmr_rfburst.h"
#include "radio/pager.h"
#include "radio/radio_sm.h"
#include "radio/fm_audio.h"
#include "pins.h"
#if CONFIG_BCAST_FM
#include "hrc_bcast.h"
#include "bcast/rda5807m/rda5807m_hal.h"
#endif

#if CONFIG_DIAG

typedef struct {
	char *p, *end;
} out_t;

static void put(out_t *o, const char *s)
{
	while (*s && o->p < o->end) {
		*o->p++ = *s++;
	}
}

static void put_u(out_t *o, uint32_t v)
{
	char t[11];
	int n = 0;
	do {
		t[n++] = (char)('0' + v % 10);
		v /= 10;
	} while (v && n < 10);
	while (n && o->p < o->end) {
		*o->p++ = t[--n];
	}
}

static void put_x(out_t *o, uint32_t v, int digits)
{
	for (int i = digits - 1; i >= 0 && o->p < o->end; i--) {
		*o->p++ = "0123456789ABCDEF"[(v >> (4 * i)) & 0xF];
	}
}

#if CONFIG_PAGER
// W2WFP: the paging lines come first on the screen (paging.md 7): is the pager armed on this channel, is the receiver's
// audio copy running and how much of it the decoder has taken, what the decoder has heard, which path the last page sent
// went out on (the board's PCM path, or the quiet tone generator a pager does not decode), and what the audio the decoder
// is being fed actually looks like
#define PAGER_DIAG_LINES 4
static bool pager_diag_line(uint8_t i, char *buf, uint8_t len)
{
	out_t o = { buf, buf + len - 1 };
	switch (i) {
	case 0: {	// two-tone paging: armed on which channel and pager, and how many pages it has heard
		uint32_t heard;
		uint16_t ch;
		uint8_t idx;
		pager_stats(&heard, NULL, NULL, NULL);
		radio_sm_pager_loaded(&ch, &idx);
		put(&o, pager_on() ? "pg on c" : "pg off c");
		put_u(&o, ch);
		put(&o, " p");
		put_u(&o, idx);
		put(&o, " h");
		put_u(&o, heard);
		break;
	}
	case 1: {	// the receiver's copy of the audio: running, blocks drained, starts the board refused
		uint32_t fblk, refused;
		fm_audio_stats(&fblk, &refused);
		put(&o, fm_audio_active() ? "fma on" : "fma off");
		put(&o, " blk");
		put_u(&o, fblk);
		put(&o, " ref");
		put_u(&o, refused);
		break;
	}
	case 2: {	// the page last sent: the board's PCM path (1) or the quiet tone generator (0), its steps
		uint8_t pcm, segs;
		uint32_t n;
		uint16_t a_hz, b_hz;
		radio_sm_page_stats(&pcm, &segs, &n);
		radio_sm_page_tones(&a_hz, &b_hz);
		put(&o, "pgt ");
		put_u(&o, n);
		put(&o, pcm ? " pcm s" : " tone s");	// s: the steps that went out (lead-in, tones, gaps)
		put_u(&o, segs);
		put(&o, " ");				// and the pair, Hz: what the far radio was sent
		put_u(&o, a_hz);
		put(&o, "/");
		put_u(&o, b_hz);
		break;
	}
	case 3: {	// since the pager was armed: the loudest sample it has been fed, and the nearest a window came to a tone
		uint32_t peak, share;
		pager_probe(&peak, &share);
		put(&o, "pk ");
		put_u(&o, peak);
		put(&o, " sh");
		put_u(&o, share);
		put(&o, "%");
		break;
	}
	default:
		return false;
	}
	*o.p = '\0';
	return true;
}
#endif


#if CONFIG_BCAST_FM
// W2WFP: the broadcast tuner's bench check (hardware-dm32.md 8.7, bring-up 11, B1-B5). Nothing touches the tuner until
// a digit is held on this page, and nothing of it is saved: a power cycle is always back to normal.
//   hold 1: probe, read only, on three pin pairs: A the pin map's (SDA PTA25, SCL PTA26), B the same swapped, C the
//           ALPU's I2C0 pins (SDA PTA6, SCL PTA5, taken from I2C0 for the probe and given back)
//   hold 2: the first pair that found the chip: power it up at 87.5 MHz and seek up (muted)
//   hold 3: seek up again        hold 4: its audio on / off (the chip un-muted at 12 of 15, the amplifier on)
//   hold 0: power it off, both pins inputs again
#define FMP_LINES	2
#define FMP_PAIRS	3
static const uint8_t fmp_sda[FMP_PAIRS] = { PIN_BCAST_SDA, PIN_BCAST_SCL, 0x06 };
static const uint8_t fmp_scl[FMP_PAIRS] = { PIN_BCAST_SCL, PIN_BCAST_SDA, 0x05 };
#define FMP_I2C0_BITS	((1u << 5) | (1u << 6))	// IO_DIPLEX0: 1 = GPIO, 0 = I2C0 (board.c io_init)
static uint8_t fmp_res[FMP_PAIRS];	// HRC_BCAST_PROBE_*, 0xFF = not probed
static uint16_t fmp_id[FMP_PAIRS];
static int8_t fmp_on = -1;		// the pair powered up, -1 none
static bool fmp_audio;
static uint8_t fmp_last;		// the last held digit, for the screen
static hrc_bcast_cfg_t fmp_cfg;
static bool fmp_init_done;

static void fmp_mux_gpio(uint8_t pair, bool gpio)
{
	if (pair == 2) {
		IO_DIPLEX0 = gpio ? IO_DIPLEX0 | FMP_I2C0_BITS : IO_DIPLEX0 & ~FMP_I2C0_BITS;
	}
}

static void fmp_off(void)
{
	if (fmp_on < 0) {
		return;
	}
	rda5807m_hal.audio(false);
	(void)rda5807m_hal.power(false);
	hrc_bcast_release(fmp_sda[fmp_on], fmp_scl[fmp_on]);
	fmp_mux_gpio((uint8_t)fmp_on, false);
	fmp_on = -1;
	fmp_audio = false;
}

bool dm32_diag_key(uint8_t digit)
{
	if (!fmp_init_done) {
		memset(fmp_res, 0xFF, sizeof fmp_res);
		fmp_init_done = true;
	}
	fmp_last = digit;
	switch (digit) {
	case 1:
		fmp_off();
		for (uint8_t i = 0; i < FMP_PAIRS; i++) {
			fmp_mux_gpio(i, true);
			fmp_res[i] = hrc_bcast_probe(fmp_sda[i], fmp_scl[i], &fmp_id[i]);
			fmp_mux_gpio(i, false);
		}
		return true;
	case 2:
		fmp_off();
		for (uint8_t i = 0; i < FMP_PAIRS; i++) {
			if (fmp_res[i] != HRC_BCAST_PROBE_FOUND) {
				continue;
			}
			fmp_mux_gpio(i, true);
			fmp_cfg.sda_pin = fmp_sda[i];
			fmp_cfg.scl_pin = fmp_scl[i];
			fmp_cfg.enable_pin = HRC_BCAST_NO_PIN;
			fmp_cfg.audio_path = dm32_bcast_audio;
			hrc_bcast_init(&fmp_cfg);
			if (rda5807m_hal.power(true)) {
				fmp_on = (int8_t)i;
				(void)rda5807m_hal.tune(87500);
				(void)rda5807m_hal.seek(true);
			} else {
				hrc_bcast_release(fmp_sda[i], fmp_scl[i]);
				fmp_mux_gpio(i, false);
			}
			break;
		}
		return true;
	case 3:
		if (fmp_on >= 0) {
			(void)rda5807m_hal.seek(true);
		}
		return true;
	case 4:
		if (fmp_on >= 0) {
			fmp_audio = !fmp_audio;
			rda5807m_hal.volume(12);
			rda5807m_hal.audio(fmp_audio);
		}
		return true;
	case 0:
		fmp_off();
		return true;
	default:
		return false;
	}
}

static bool fmp_line(uint8_t i, char *buf, uint8_t len)
{
	out_t o = { buf, buf + len - 1 };
	if (!fmp_init_done) {
		memset(fmp_res, 0xFF, sizeof fmp_res);
		fmp_init_done = true;
	}
	if (i == 0) {	// fm A:5804 B:no C:sda (hold 1 to probe)
		put(&o, "fm");
		for (uint8_t p = 0; p < FMP_PAIRS; p++) {
			put(&o, p == 0 ? " A:" : p == 1 ? " B:" : " C:");
			switch (fmp_res[p]) {
			case HRC_BCAST_PROBE_FOUND: put_x(&o, fmp_id[p], 4); break;
			case HRC_BCAST_PROBE_OTHER: put(&o, "?"); put_x(&o, fmp_id[p], 4); break;
			case HRC_BCAST_PROBE_SEQ_ONLY: put(&o, "seq"); break;
			case HRC_BCAST_PROBE_SDA_LOW: put(&o, "sda"); break;
			case HRC_BCAST_PROBE_NO_ACK: put(&o, "no"); break;
			default: put(&o, "-"); break;
			}
		}
	} else {	// fm on A 101.1 r45 S st au  /  fm off, hold 1 2 3 4 0
		bcast_status_t st;
		if (fmp_on < 0) {
			put(&o, "fm off  hold 1 probe 2 on");
			if (fmp_last == 2) {
				put(&o, " (no chip)");
			}
		} else if (!rda5807m_hal.status(&st)) {
			put(&o, "fm on ");
			put(&o, fmp_on == 0 ? "A" : fmp_on == 1 ? "B" : "C");
			put(&o, " no status");
		} else {
			put(&o, "fm ");
			put(&o, fmp_on == 0 ? "A " : fmp_on == 1 ? "B " : "C ");
			put_u(&o, st.khz / 1000u);
			put(&o, ".");
			put_u(&o, (st.khz % 1000u) / 100u);
			put(&o, " r");
			put_u(&o, st.rssi);
			put(&o, st.tuning ? " seek" : st.station ? " S" : " -");
			put(&o, st.stereo ? " st" : "");
			put(&o, fmp_audio ? " au" : "");
		}
	}
	*o.p = '\0';
	return true;
}
#endif

bool dm32_diag_line(uint8_t i, char *buf, uint8_t len)
{
	if (len == 0) {
		return false;
	}
#if CONFIG_BCAST_FM
	if (i < FMP_LINES) {
		return fmp_line(i, buf, len);	// first: the page opens on them
	}
	i -= FMP_LINES;
#endif
#if CONFIG_PAGER
	if (i < PAGER_DIAG_LINES) {
		return pager_diag_line(i, buf, len);
	}
	i -= PAGER_DIAG_LINES;
#endif
#if CONFIG_DMR
	// The DMR modem counters first (bring-up), then the board readings
	if (i < HRC_DMR_DIAG_LINES) {
		return hrc_dmr_stats_line(i, buf, len);
	}
	i -= HRC_DMR_DIAG_LINES;
#endif
	out_t o = { buf, buf + len - 1 };
	dm32_radio_diag_t d;
	switch (i) {
	case 0:
		put(&o, "bat ");
		put_u(&o, hrc_adc_last(2));
		put(&o, " ");
		put_u(&o, board.power->battery_mv());
		put(&o, "mV");
		break;
	case 1:
		dm32_radio_diag(&d);
		put(&o, "rssi ");
		put_u(&o, d.rssi_raw);
		put(&o, " nz ");
		put_u(&o, d.noise_raw);
		put(&o, " fm ");
		put_u(&o, d.fm_noise);
		break;
	case 2:
		dm32_radio_diag(&d);
		put(&o, "fd wr ");
		put_u(&o, d.fd_writes);
		put(&o, " uo ");
		put_u(&o, hrc_host_uart_overruns());
		put(&o, " ue ");
		put_u(&o, hrc_host_uart_line_errors());
		break;
	case 3: {	// host port traffic: which side stopped when the link goes quiet
		hrc_uart_traffic_t t;
		hrc_host_uart_traffic(&t);
		put(&o, "ur ");
		put_u(&o, t.rx_bytes);
		put(&o, " ut ");
		put_u(&o, t.tx_bytes);
		put(&o, " ts ");
		put_u(&o, t.tx_stalls);
		break;
	}
	case 4: {
		hrc_uart_traffic_t t;
		uint32_t ms;
		hrc_host_uart_traffic(&t);
		put(&o, "hb ");
		put_u(&o, t.waits);
		put(&o, " ie ");
		put_x(&o, t.ier, 2);
		put(&o, " fl ");
		put(&o, hrc_flash_spi0_holder(&ms));
		put(&o, " ");
		put_u(&o, ms);
		break;
	}
	case 5:
		put(&o, "flash ");
		put_x(&o, hrc_flash_spi0_jedec(), 6);
		put(&o, " cal ");
		put(&o, bf_cal_source());
		dm32_radio_diag(&d);
		put(&o, " rf ");
		put(&o, (char[]){ d.rf_setup, '\0' });
		break;
	case 6:
		put(&o, "txc ");
		put_u(&o, bf_cal_tx_center());
		put(&o, " mod ");
		put_x(&o, bf_cal_modcal(145000000u), 4);
		put(&o, " ");
		put_x(&o, bf_cal_modcal(435000000u), 4);
		break;
	case 7:	// PA drive, power level 1 (low) and 8 (high) at 145 / 435 MHz
		put(&o, "pa ");
		put_u(&o, bf_cal_power_level(145000000u, 1));
		put(&o, "/");
		put_u(&o, bf_cal_power_level(145000000u, 8));
		put(&o, " ");
		put_u(&o, bf_cal_power_level(435000000u, 1));
		put(&o, "/");
		put_u(&o, bf_cal_power_level(435000000u, 8));
		break;
	case 8: {	// GPS (platform/hrc7000/gps_hrc.c): module heard, valid / bad sentences, bytes received
#if CONFIG_GPS
		uint32_t good, bad, n, baud;
		board_gps_counts(&good, &bad, &n, &baud);
		put(&o, board_has_gps() ? "gps yes " : "gps no ");
		put_u(&o, good);
		put(&o, "/");
		put_u(&o, bad);
		put(&o, " b");
		put_u(&o, n);
		put(&o, board_gps_running() ? " on" : " off");
#else
		put(&o, "gps not built");
#endif
		break;
	}
	case 9: {	// key scans with the PTT pin low taken for host serial data, the gate's state (0 up, 1 low, 2 pressed,
			// 3 released by noise) and the held presses a flagged character ended (hardware-dm32.md 6.2)
		uint8_t st, nr;
		dm32_input_ptt_gate(&st, &nr);
		put(&o, "ptt ign ");
		put_u(&o, dm32_input_ptt_ignored());
		put(&o, " st ");
		put_u(&o, st);
		put(&o, " nr ");
		put_u(&o, nr);
		break;
	}
#if CONFIG_DMR
	case 10: {
		uint32_t b, ov, un;
		hrc_audio_pcm_stats(&b, &ov, &un);
		put(&o, "aud ");
		put_u(&o, b);
		put(&o, " ov ");
		put_u(&o, ov);
		put(&o, " un ");
		put_u(&o, un);
		break;
	}
	case 11:
		put(&o, "codec ");
		if (hrc_vocoder_tag() != 0) {
			put(&o, hrc_vocoder_tag() < 100 ? "0" : "");
			put_u(&o, hrc_vocoder_tag());
		} else {
			put(&o, "none");
		}
		break;
	case 12: {	// DMR TX bursts (dmr_rfburst.h): TX-on / TX-off sequences run, RF RX interrupts, what woke the
			// last TX-off (R RF RX interrupt, T slot tick, A abort, B end of a continuous outbound), ramp downs
			// started late and the last by how much
		hrc_rfburst_stats_t t;
		hrc_rfburst_stats(&t);
		put(&o, "b");
		put_u(&o, t.bursts);
		put(&o, "/");
		put_u(&o, t.ends);
		put(&o, " rx");
		put_u(&o, t.rfrx_ints);
		char by[3] = { ' ', t.last_by != 0 ? t.last_by : '-', '\0' };
		put(&o, by);
		put(&o, " L");
		put_u(&o, t.late);
		put(&o, "/");
		put_u(&o, t.last_late_us);
		break;
	}
	case 13: {	// The TX-on timing since the key-up, in us: the RF task's wake (largest), the PA up after the RF TX
			// interrupt (smallest..largest), an interrupt off its 60 ms grid (largest / count retimed), how much
			// earlier the first burst was timed than its interrupt
		hrc_rfburst_stats_t t;
		hrc_rfburst_stats(&t);
		put(&o, "up w");
		put_u(&o, t.wake_max_us);
		put(&o, " u");
		put_u(&o, t.up_min_us);
		put(&o, "..");
		put_u(&o, t.up_max_us);
		put(&o, " g");
		put_u(&o, t.grid_max_us);
		put(&o, "/");
		put_u(&o, t.regridded);
		put(&o, " f");
		put_u(&o, t.first_retimed_us);
		break;
	}
#endif
	default:
		return false;
	}
	*o.p = '\0';
	return true;
}

void dm32_diag_reset(void)
{
#if CONFIG_DMR
	hrc_dmr_stats_reset();
	hrc_audio_pcm_reset_stats();
#endif
}

#endif
