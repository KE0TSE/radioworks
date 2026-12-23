// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The FM receiver's audio for the pager and MDC decoders (radio/fm_audio.h). The board's receive path is the same one
// the APRS demodulator uses (hrc_fm_rx_read on the DM-32, hal_afsk.h rx_*): it holds the receiver's demodulated audio,
// 8 kHz, and the radio task drains it here in the same poll as the channel's other work. APRS and this never run
// together: the radio core keeps APRS off while a paging channel is being listened to (radio_sm.c's APRSTICK).
#include "config.h"

#if (CONFIG_PAGER || CONFIG_MDC || CONFIG_NOAA_ALERT) && CONFIG_FM
#include "radio/fm_audio.h"
#include "radio/pager.h"
#include "mdc/mdc1200.h"
#if CONFIG_NOAA_ALERT
#include "noaa/noaa_tone.h"
#include "noaa/noaa_same.h"
#endif
#include "board.h"

#define FM_AUDIO_RETRY_MS	1000u	// a refused start (no memory, the audio path busy) is tried this much later
#define FM_AUDIO_BLOCK		160u	// samples drained per read: 20 ms

static bool want, running;
#if CONFIG_NOAA_ALERT
static bool noaa_on, noaa_heard;
static noaa_tone_t noaa;
static noaa_same_t same;		// the SAME header decoder on the same audio (noaa-alert.md 7)
static noaa_same_header_t same_hdr, same_new;	// the last taken; the decoder's scratch
static uint8_t same_got;		// noaa_same_result_t not yet taken: a header wins over an EOM
#endif
static uint8_t refusals;
static uint32_t retry_ms;
static uint32_t blocks;
#if CONFIG_MDC
static mdc_rx_t rx;
static bool rx_ready;
static mdc_frame_t frame;
static bool fresh;
#endif

void fm_audio_want(bool on)
{
	want = on;
}

#if CONFIG_NOAA_ALERT
// KE0TSE: the 1050 Hz detector on this audio (docs/spec/noaa-alert.md 3), on a weather channel. Off, or the path
// restarting, starts it over: a tone is counted only from contiguous audio
void fm_audio_noaa(bool on)
{
	if (on != noaa_on) {
		noaa_tone_reset(&noaa);
		noaa_same_reset(&same);
		noaa_heard = false;
		same_got = NOAA_SAME_NONE;
	}
	noaa_on = on;
}

uint8_t fm_audio_take_same(noaa_same_header_t *out)
{
	uint8_t r = same_got;
	if (r == NOAA_SAME_HEADER) {
		*out = same_hdr;
	}
	same_got = NOAA_SAME_NONE;
	return r;
}

uint16_t fm_audio_noaa_run(void)
{
	return noaa_on ? noaa.consecutive : 0u;
}

bool fm_audio_take_noaa(void)
{
	bool h = noaa_heard;
	noaa_heard = false;
	return h;
}
#else
void fm_audio_noaa(bool on) { (void)on; }
bool fm_audio_take_noaa(void) { return false; }
uint16_t fm_audio_noaa_run(void) { return 0; }
uint8_t fm_audio_take_same(noaa_same_header_t *out) { (void)out; return 0; }
#endif

bool fm_audio_active(void)
{
	return running;
}

#if CONFIG_MDC
bool fm_audio_take_mdc(mdc_frame_t *f)
{
	if (!fresh) {
		return false;
	}
	*f = frame;
	fresh = false;
	return true;
}
#else
bool fm_audio_take_mdc(mdc_frame_t *f)
{
	(void)f;
	return false;
}
#endif

void fm_audio_service(uint32_t now_ms)
{
	const hal_afsk_t *h = board.afsk;
	if (h == NULL || h->rx_start == NULL || h->rx_read == NULL) {
		return;		// this board has no copy of its FM audio for the CPU: nothing to decode from
	}
	if (want && !running) {
		if (refusals != 0 && (int32_t)(now_ms - retry_ms) < 0) {
			return;		// the last try was refused: wait before routing the receiver again
		}
#if CONFIG_MDC
		if (!rx_ready) {
			mdc_rx_init(&rx, h->rx_rate_hz != 0 ? h->rx_rate_hz : 8000u);
			rx_ready = true;
		}
#endif
		running = h->rx_start();
#if CONFIG_NOAA_ALERT
		noaa_tone_reset(&noaa);	// a new stretch of audio
		noaa_same_reset(&same);
#endif
		if (!running) {
			if (refusals < 255u) {
				refusals++;
			}
			retry_ms = now_ms + FM_AUDIO_RETRY_MS;
			return;
		}
		refusals = 0;
	} else if (!want && running) {
		if (h->rx_stop != NULL) {
			h->rx_stop();
		}
		running = false;
		refusals = 0;
		return;
	}
	if (!running) {
		return;
	}
	int16_t buf[FM_AUDIO_BLOCK];
	uint16_t k;
	while ((k = h->rx_read(buf, FM_AUDIO_BLOCK)) != 0) {
		blocks++;
#if CONFIG_PAGER
		if (pager_on()) {
			pager_audio(buf, k);	// W2WFP: a page heard on this channel (paging.md 2.2)
		}
#endif
#if CONFIG_MDC
		if (mdc_rx_feed(&rx, buf, k, now_ms, &frame)) {
			fresh = true;	// the radio task takes it on its next poll
		}
#endif
#if CONFIG_NOAA_ALERT
		if (noaa_on && (h->rx_rate_hz == 0 || h->rx_rate_hz == 8000u)) {	// the detector's windows are 8 kHz ones
			for (uint16_t i = 0; i < k; i++) {
				noaa_heard |= noaa_tone_sample(&noaa, buf[i]);
				noaa_same_result_t r = noaa_same_sample(&same, buf[i], &same_new);
				if (r == NOAA_SAME_HEADER) {
					same_hdr = same_new;
					same_got = NOAA_SAME_HEADER;
				} else if (r == NOAA_SAME_EOM && same_got != NOAA_SAME_HEADER) {
					same_got = NOAA_SAME_EOM;
				}
			}
		}
#endif
	}
}

void fm_audio_stats(uint32_t *n, uint32_t *refused)
{
	*n = blocks;
	*refused = refusals;
}
#else
#include "radio/fm_audio.h"

void fm_audio_noaa(bool on) { (void)on; }
bool fm_audio_take_noaa(void) { return false; }
uint16_t fm_audio_noaa_run(void) { return 0; }
uint8_t fm_audio_take_same(noaa_same_header_t *out) { (void)out; return 0; }
void fm_audio_want(bool on) { (void)on; }
bool fm_audio_active(void) { return false; }
void fm_audio_service(uint32_t now_ms) { (void)now_ms; }
bool fm_audio_take_mdc(mdc_frame_t *f) { (void)f; return false; }
void fm_audio_stats(uint32_t *b, uint32_t *r) { *b = 0; *r = 0; }
#endif
