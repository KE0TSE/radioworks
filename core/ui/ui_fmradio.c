// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP FM radio (docs/spec/w2wfp.md 47): the broadcast band on its own screen, from the menu. The station plays while
// the screen is open (radio_req_fmr); Back ends it and the channel or VFO comes back. Stations are kept as presets on the
// radio (ui_svc_fmr_*), not in the codeplug: the CPS has no broadcast channels. Up / Down (or the knob) step by the
// broadcast step, digits type a frequency (981 is 98.1 MHz), OK opens the presets, a long OK saves the station
#include "config.h"
#if CONFIG_BCAST_FM
#include <string.h>
#include "ui_nav.h"
#include "ui_svc.h"
#include "ui_screens.h"
#include "fmt.h"
#include "font.h"
#include "gfx.h"
#include "i18n.h"
#include "radio/radio.h"
#include "radio/radio_bcast.h"

#define FMR_DEFAULT_HZ	88100000u	// the first station of the Americas' grid, before anything was saved
#define FMR_TYPE_MAX	4		// digits typed: 1079 is 107.9 MHz

static uint32_t fmr_hz;			// the station asked for
static char typed[FMR_TYPE_MAX + 1];
static bool txed;			// the radio transmitted since the station: PTT ended it, the station comes back

// A station's MHz: one decimal, two on a 50 kHz grid's point (98.1, 98.15)
static void sb_mhz(sbuf_t *b, uint32_t hz)
{
	sb_u32(b, hz / 1000000u, 1);
	sb_chr(b, '.');
	sb_u32(b, (hz % 1000000u) / 100000u, 1);
	if ((hz % 100000u) / 10000u != 0)
		sb_u32(b, (hz % 100000u) / 10000u, 1);
}

static bool in_band(uint32_t hz) { return hz >= 65000000u && hz <= 108000000u; }	// the broadcast band (radio_bcast.c)

static void fmr_go(uint32_t hz)
{
	fmr_hz = hz;
	radio_req_fmr(hz);
}

// The typed digits as a frequency: whole MHz ("98", "100") or tenths ("981", "1015"), 65.0-108.0 MHz. 0: neither
static uint32_t typed_hz(void)
{
	uint32_t v = 0;
	size_t n = strlen(typed);
	for (size_t i = 0; i < n; i++)
		v = v * 10u + (uint32_t)(typed[i] - '0');
	if (n <= 3 && v * 10u >= 650u && v * 10u <= 1080u)
		return v * 1000000u;
	if (v >= 650u && v <= 1080u)
		return v * 100000u;
	return 0;
}

static void fmr_enter(void)
{
	typed[0] = 0;
	txed = false;
	uint32_t hz = ui_svc_fmr_last();
	if (hz == 0) {
		uint32_t p[1];
		hz = ui_svc_fmr_presets(p, 1) > 0 ? p[0] : FMR_DEFAULT_HZ;
	}
	fmr_go(hz);
}

static void fmr_leave(void)
{
	radio_req_fmr(0);	// the channel or VFO back
	if (fmr_hz != 0 && fmr_hz != ui_svc_fmr_last())
		ui_svc_fmr_last_set(fmr_hz);	// the station the screen opens on next time
}

// Which preset the station is (1-based), 0 none
static uint8_t preset_of(uint32_t hz)
{
	uint32_t p[UI_FMR_PRESETS_MAX];
	uint8_t n = ui_svc_fmr_presets(p, UI_FMR_PRESETS_MAX);
	for (uint8_t i = 0; i < n; i++)
		if (p[i] == hz)
			return (uint8_t)(i + 1u);
	return 0;
}

// Save the station as the next preset: says so, or why not
static void preset_save(uint32_t hz)
{
	uint32_t p[UI_FMR_PRESETS_MAX];
	uint8_t n = ui_svc_fmr_presets(p, UI_FMR_PRESETS_MAX);
	if (preset_of(hz) != 0) {
		ui_toast(TR(FMR_TOAST_ALREADY_SAVED, "Already a preset"));
		return;
	}
	if (n >= UI_FMR_PRESETS_MAX) {
		ui_toast(TR(FMR_TOAST_FULL, "Presets full"));
		return;
	}
	p[n++] = hz;
	ui_toast(ui_svc_fmr_presets_set(p, n) ? TR(FMR_TOAST_SAVED, "Station saved") :
		TR(FMR_TOAST_NOT_SAVED, "Not saved"));
}

static void fmr_draw(void)
{
	const radio_view_t *v = ui_view();
	// PTT ends the station (the radio talks on the channel); once it is over the station comes back, as the radio's own
	// FM radio does
	if (v->state == RS_TX)
		txed = true;
	else if (txed && !v->fmr) {
		txed = false;
		radio_req_fmr(fmr_hz);
	}
	const ui_layout_t *L = &ui_layout;
	int w = gfx_width();
	char buf[24];
	sbuf_t b;
	gfx_clear(ui_col.bg);
	int y = ui_draw_top(v, &ui_st, TR(TITLE_FM_RADIO, "FM radio"), NULL) + 4;
	sb_init(&b, buf, sizeof buf);
	if (typed[0]) {
		sb_str(&b, typed);
		sb_chr(&b, '_');
	} else {
		sb_mhz(&b, v->fmr ? v->ch.rx_hz : fmr_hz);
	}
	const font_t *big = L->large;
	if (gfx_text_width(big, buf) > w)
		big = L->medium;
	gfx_text(big, (w - gfx_text_width(big, buf)) / 2, y, buf, typed[0] ? ui_col.rx : ui_col.fg);
	y += big->h + 2;
	sb_init(&b, buf, sizeof buf);
	uint8_t p = typed[0] ? 0 : preset_of(fmr_hz);
	sb_str(&b, "MHz");
	if (p != 0) {
		sb_str(&b, "  ");
		sb_str(&b, TR(FMR_BODY_PRESET, "Preset "));
		sb_u32(&b, p, 1);
	}
	gfx_text(L->medium, (w - gfx_text_width(L->medium, buf)) / 2, y, buf, ui_col.dim);
	y += L->medium->h + 4;
#if CONFIG_BCAST_FM
	// RDS (from DM32-nxdn-p25, GPL-3.0-or-later): the station's name, then its RadioText a line at a time (3 s each)
	if (v->fmr && v->bcast && v->rds_pi && !typed[0]) {
		char fit[40];
		if (v->rds_ps[0]) {
			gfx_text_fit(L->medium, v->rds_ps, w, fit, sizeof fit);
			gfx_text(L->medium, (w - gfx_text_width(L->medium, fit)) / 2, y, fit, ui_col.fg);
			y += L->medium->h + 2;
		}
		const font_t *sm = L->small;
		unsigned chars = sm->w > 0 ? (unsigned)(w / sm->w) : 0, len = (unsigned)strlen(v->rds_text);
		if (chars > sizeof fit - 1)
			chars = sizeof fit - 1;
		if (chars != 0 && len != 0 && y + sm->h <= L->hint_y) {	// small screens: the name only
			unsigned pages = (len + chars - 1) / chars;
			unsigned off = (unsigned)(ui_st.now_ms / 3000u % pages) * chars;
			gfx_text_fit(sm, v->rds_text + off, w, fit, sizeof fit);
			gfx_text(sm, (w - gfx_text_width(sm, fit)) / 2, y, fit, ui_col.dim);
		}
	}
#endif
	if (!v->fmr && !typed[0]) {
		const char *t = TR(FMR_BODY_PAUSED, "Paused");
		gfx_text(L->medium, (w - gfx_text_width(L->medium, t)) / 2, y, t, ui_col.warn);
	}
	ui_draw_bottom(&ui_st, typed[0] ? TR(FMR_HINT_TYPING, "OK tune  Back clear") :
		TR(FMR_HINT, "Up Down tune  OK presets"));
}

static bool fmr_key(const input_event_t *ev)
{
	int dir = 0;
	if (ev->action == ACT_ENC_STEP) {
		dir = ev->value > 0 ? 1 : ev->value < 0 ? -1 : 0;
	} else if (ev->gesture == GESTURE_PRESS || ev->gesture == GESTURE_REPEAT) {
		if (ev->action == ACT_NAV_UP || ev->action == ACT_NAV_RIGHT)
			dir = 1;
		else if (ev->action == ACT_NAV_DOWN || ev->action == ACT_NAV_LEFT)
			dir = -1;
	}
	if (dir != 0) {
		typed[0] = 0;
		radio_req_fmr_step((int8_t)dir);
		fmr_hz = radio_bcast_step(fmr_hz, dir, ui_svc_setting_get(UI_SET_BCAST_STEP));
		if (fmr_hz > 108000000u)
			fmr_hz = radio_bcast_step(87500000u - 1u, 1, ui_svc_setting_get(UI_SET_BCAST_STEP));
		else if (fmr_hz < 87500000u)
			fmr_hz = radio_bcast_step(108000000u + 1u, -1, ui_svc_setting_get(UI_SET_BCAST_STEP));
		return true;
	}
	if (ev->action >= ACT_DIGIT_0 && ev->action <= ACT_DIGIT_9 && ev->gesture == GESTURE_PRESS) {
		size_t n = strlen(typed);
		if (n < FMR_TYPE_MAX) {
			typed[n] = (char)('0' + (ev->action - ACT_DIGIT_0));
			typed[n + 1] = 0;
		}
		return true;
	}
	if (ev->action == ACT_SELECT && ev->gesture == GESTURE_LONG && !typed[0]) {
		preset_save(fmr_hz);
		return true;
	}
	if (ev->gesture != GESTURE_PRESS)
		return false;
	if (ev->action == ACT_SELECT) {
		if (typed[0]) {
			uint32_t hz = typed_hz();
			typed[0] = 0;
			if (hz == 0 || !in_band(hz))
				ui_toast(TR(FMR_TOAST_NOT_BCAST, "Not an FM broadcast frequency"));
			else
				fmr_go(hz);
		} else {
			ui_push(SCR_FMR_PRESETS, 0);
		}
		return true;
	}
	if (ev->action == ACT_BACK && typed[0]) {
		typed[0] = 0;
		return true;
	}
	return false;	// Back: the screen ends (fmr_leave)
}

const ui_scr_def_t ui_fmr_screen = {
	.name = "fmradio", .flags = SF_FIELD, .key = fmr_key, .draw = fmr_draw, .enter = fmr_enter,
	.leave = fmr_leave,
};

// --- Presets: row 0 saves the station, then the presets; OK tunes one, a long OK removes it ---

static uint32_t pre[UI_FMR_PRESETS_MAX];
static uint8_t pre_n;

static void pre_load(void) { pre_n = ui_svc_fmr_presets(pre, UI_FMR_PRESETS_MAX); }

static uint16_t pre_count(void)
{
	pre_load();
	return (uint16_t)(pre_n + 1u);
}

static void pre_item(uint16_t i, ui_item_t *it)
{
	sbuf_t b;
	if (i == 0) {
		str_copy(it->label, sizeof it->label, TR(FMR_ROW_SAVE, "Save this station"));
		sb_init(&b, it->value, sizeof it->value);
		sb_mhz(&b, fmr_hz);
		return;
	}
	if (i > pre_n)
		return;
	sb_init(&b, it->label, sizeof it->label);
	sb_mhz(&b, pre[i - 1u]);
	sb_str(&b, " MHz");
	item_num_set(it, i);
	if (pre[i - 1u] == fmr_hz)
		str_copy(it->value, sizeof it->value, TR(FMR_VALUE_PLAYING, "Playing"));
}

static void pre_select(uint16_t i, bool hold)
{
	pre_load();
	if (i == 0) {
		preset_save(fmr_hz);
		return;
	}
	if (i > pre_n)
		return;
	if (hold) {
		memmove(&pre[i - 1u], &pre[i], (size_t)(pre_n - i) * sizeof pre[0]);
		ui_toast(ui_svc_fmr_presets_set(pre, (uint8_t)(pre_n - 1u)) ? TR(FMR_TOAST_REMOVED, "Preset removed") :
			TR(FMR_TOAST_NOT_SAVED, "Not saved"));
		return;
	}
	fmr_go(pre[i - 1u]);
	ui_pop();
}

const ui_scr_def_t ui_fmr_presets_screen = {
	.name = "fmpresets", .flags = SF_LIST | SF_FIELD, .prefix = TRN(FMR_TITLE_PRESETS, "Presets"),
	.hint = TRN(FMR_HINT_PRESETS, "OK tune  Hold OK remove"),
	.count = pre_count, .item = pre_item, .select = pre_select,
};
#endif	// CONFIG_BCAST_FM
