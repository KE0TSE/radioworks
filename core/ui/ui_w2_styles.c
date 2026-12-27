// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// W2WFP display styles (docs/spec/w2wfp.md 30): Home as a one-channel radio of another kind. Tactical, a manpack LCD
// style (one ink on one background, short labels, boxes and inverted blocks); Modern, a public-safety portable style
// (clean, centered, an event banner while something happens). Each in the light theme (Bright mode) and the dark one
// (Dark mode); night mode tints whatever is drawn (gfx_night). Standard is ui_draw_home as it was
#include <string.h>
#include "config.h"
#if CONFIG_W2_STYLES
#include "ui_screens.h"
#include "ui_svc.h"
#include "i18n.h"
#include "fmt.h"

typedef struct {
	color_t bg, ink, dim, accent;		// accent: Modern's signal bars and battery fill
	color_t rx_bg, rx_fg, em_bg, em_fg, tx_bg, tx_fg, sc_bg, sc_fg;
} w2_pal_t;

// Tactical: one ink on one background, both modes; the dark one has no white anywhere (a night vision device sees it)
static const w2_pal_t tac_bright = {
	RGB565(180, 178, 169), RGB565(23, 52, 4), RGB565(23, 52, 4), RGB565(23, 52, 4),
	0, 0, 0, 0, 0, 0, 0, 0
};
static const w2_pal_t tac_dark = {
	RGB565(4, 52, 44), RGB565(93, 202, 165), RGB565(93, 202, 165), RGB565(93, 202, 165),
	0, 0, 0, 0, 0, 0, 0, 0
};
// Modern: black on white or white on black, green bars and battery, the banners in their own colors (P5: each also
// says its word). TX is blue, never red: red is the emergency's. Scan is a quiet gray band
static const w2_pal_t fut_bright = {
	RGB565(255, 255, 255), RGB565(0, 0, 0), RGB565(96, 96, 96), RGB565(59, 109, 17),
	RGB565(239, 159, 39), RGB565(65, 36, 2), RGB565(226, 75, 74), RGB565(255, 255, 255),
	RGB565(47, 111, 208), RGB565(255, 255, 255), RGB565(95, 94, 90), RGB565(255, 255, 255)
};
static const w2_pal_t fut_dark = {
	RGB565(0, 0, 0), RGB565(255, 255, 255), RGB565(168, 168, 168), RGB565(151, 196, 89),
	RGB565(239, 159, 39), RGB565(65, 36, 2), RGB565(226, 75, 74), RGB565(255, 255, 255),
	RGB565(47, 111, 208), RGB565(255, 255, 255), RGB565(95, 94, 90), RGB565(255, 255, 255)
};

// W2WFP contact colors (w2wfp.md 38), 1-14 as the editor names them: no red (the emergency's), and no color so dark
// that Dark mode's black would swallow the band. Order and values never change: the codeplug stores the number
static const struct { uint8_t r, g, b; } contact_rgb[15] = {
	{ 0, 0, 0 },
	{ 250, 204, 21 }, { 249, 115, 22 }, { 236, 72, 153 }, { 217, 70, 239 }, { 147, 51, 234 }, { 79, 70, 229 },
	{ 14, 165, 233 }, { 6, 182, 212 }, { 20, 184, 166 }, { 34, 197, 94 }, { 132, 204, 22 }, { 146, 64, 14 },
	{ 107, 114, 128 }, { 255, 255, 255 },
};

// A contact color's band and the text on it: black on a light color, white on a dark one (by its luma). False for none
static bool contact_colors(uint8_t n, color_t *bg, color_t *fg)
{
	if (n == 0 || n >= sizeof contact_rgb / sizeof contact_rgb[0])
		return false;
	unsigned r = contact_rgb[n].r, g = contact_rgb[n].g, b = contact_rgb[n].b;
	*bg = RGB565(r, g, b);
	*fg = (r * 299u + g * 587u + b * 114u) / 1000u > 150u ? RGB565(0, 0, 0) : RGB565(255, 255, 255);
	return true;
}

// The clock as the styles show it: "14:32", or "1432Z" in UTC (w2wfp.md 38)
static void clock_text(sbuf_t *b, const ui_w2_facts_t *f)
{
	sb_u32(b, f->hh, 2);
	if (!f->zulu)
		sb_chr(b, ':');
	sb_u32(b, f->mm, 2);
	if (f->zulu)
		sb_chr(b, 'Z');
}

// W2WFP (w2wfp.md 33): every screen in the style's look. Tactical: its one ink on its background everywhere, the
// selection and the status strip inverted, the text in capitals. Modern: the theme's own, with its blue for the
// selection and for transmitting (red stays the emergency's)
bool ui_w2_style_colors(uint8_t style, bool bright, ui_colors_t *c)
{
	if (style == UI_W2_STYLE_TACTICAL) {
		const w2_pal_t *p = bright ? &tac_bright : &tac_dark;
		c->bg = c->hint_bg = p->bg;
		c->fg = c->dim = c->line = c->tx = c->rx = c->warn = c->idle = c->priv = c->chnum = p->ink;
		c->focus = c->strip_bg = p->ink;
		c->focus_fg = c->pill_fg = c->pill_dark_fg = c->idle_fg = c->strip_warn = p->bg;
		return true;
	}
	if (style == UI_W2_STYLE_MODERN) {
		const w2_pal_t *p = bright ? &fut_bright : &fut_dark;
		c->focus = c->tx = p->tx_bg;
		c->focus_fg = c->pill_fg = p->tx_fg;
		return false;
	}
	return false;
}

// The style's palette for the theme, or NULL: a style takes the light (Bright mode) and dark (Dark mode) themes only
#if CONFIG_FIELD_THEMES
static w2_pal_t field_pal;
#endif
static const w2_pal_t *style_pal(uint8_t style)
{
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL)
		return &field_pal;
#endif
	uint8_t t = ui_theme_get();
	if (t != UI_THEME_LIGHT && t != UI_THEME_DARK)
		return NULL;
	bool bright = t == UI_THEME_LIGHT;
	if (style == UI_W2_STYLE_TACTICAL)
		return bright ? &tac_bright : &tac_dark;
	if (style == UI_W2_STYLE_MODERN)
		return bright ? &fut_bright : &fut_dark;
	return NULL;
}

static void upper(char *s)
{
	for (; *s; s++)
		if (*s >= 'a' && *s <= 'z')
			*s = (char)(*s - 'a' + 'A');
}

static int center_x(const font_t *f, const char *s)
{
	int x = (gfx_width() - gfx_text_width(f, s)) / 2;
	return x < 0 ? 0 : x;
}

// Text fitted to w and centered on the screen
static void text_center(const font_t *f, int y, const char *s, int w, color_t c)
{
	char fit[40];
	gfx_text_fit(f, s, w, fit, sizeof fit);
	gfx_text(f, center_x(f, fit), y, fit, c);
}

// Text centered in the largest font from first down (large, medium, small) that fits w whole, kept on the line first
// would sit on; only text too long even for the small font is cut (W2WFP: Modern scales a long name to fit)
static void text_center_scaled(const font_t *first, int y, const char *s, int w, color_t c)
{
	const ui_layout_t *L = &ui_layout;
	const font_t *order[] = { L->large, L->medium, L->small };
	unsigned k = first == L->large ? 0u : first == L->medium ? 1u : 2u;
	const font_t *f = order[2];
	for (; k < 3; k++) {
		if (gfx_text_width(order[k], s) <= w) {
			f = order[k];
			break;
		}
	}
	text_center(f, y + (first->h - f->h) / 2, s, w, c);
}

// An inverted block: the word in the background color on the ink, a pixel and a half of margin. Returns its right edge
static int block(const font_t *f, int x, int y, const char *s, color_t ink, color_t bg)
{
	int w = gfx_text_width(f, s) + 6;
	gfx_fill(x, y, w, f->h + 2, ink);
	gfx_text(f, x + 3, y + 1, s, bg);
	return x + w;
}

// A boxed word: an outline in the ink round it
static int boxed(const font_t *f, int x, int y, const char *s, color_t ink)
{
	int w = gfx_text_width(f, s) + 6;
	gfx_rect(x, y, w, f->h + 2, ink);
	gfx_text(f, x + 3, y + 1, s, ink);
	return x + w;
}

// The toast in the style's look, over the foot of the screen (Bright mode / Dark mode, Night mode on ...)
static void style_toast(const ui_state_t *s, const w2_pal_t *p, bool tactical)
{
	if (s->toast == NULL)
		return;
	const ui_layout_t *L = &ui_layout;
	const font_t *f = L->small;
	char t[40];
	gfx_text_fit(f, s->toast, gfx_width() - 16, t, sizeof t);
	if (tactical)
		upper(t);
	int w = gfx_text_width(f, t) + 16, h = f->h + 10;
	int x = (gfx_width() - w) / 2, y = gfx_height() - h - 6;
	if (tactical) {
		gfx_fill(x, y, w, h, p->ink);
		gfx_text(f, x + 8, y + 5, t, p->bg);
	} else {
		gfx_round_fill(x, y, w, h, p->ink);
		gfx_text(f, x + 8, y + 5, t, p->bg);
	}
}

// Low as the status strip says it: at or under the warning level (Settings > Power saving, 15 % when unset), or the
// radio core's own low level
static bool batt_low(const radio_view_t *v, const ui_state_t *s)
{
	return v->battery != RADIO_BATT_OK || s->battery_pct <= (s->low_batt_pct ? s->low_batt_pct : 15u);
}

// --- Tactical ---

// The channel's name large, upper case and spaced out, centered; as many characters as fit
static void tac_channel(const char *name, int y, color_t ink)
{
	char up[CODEPLUG_NAME_LEN + 1];
	strncpy(up, name, sizeof up - 1);
	up[sizeof up - 1] = '\0';
	upper(up);
	int n = (int)strlen(up);
	while (n > 0 && up[n - 1] == ' ')
		n--;
	// W2WFP: the whole name. The large font spaced out, else closer, else the medium font (on the large one's line)
	// the same ways; only a name too long for all of them is cut
	const font_t *fonts[] = { ui_layout.large, ui_layout.medium };
	const font_t *f = fonts[1];
	int gap = 0;
	bool found = false;
	for (unsigned k = 0; k < 2 && !found; k++) {
		for (int g = 2; g >= 0; g -= 2) {
			if (n * (fonts[k]->w + g) - g <= gfx_width()) {
				f = fonts[k];
				gap = g;
				found = true;
				break;
			}
		}
	}
	int max = (gfx_width() + gap) / (f->w + gap);
	if (n > max)
		n = max;
	int w = n * (f->w + gap) - gap;
	int x = (gfx_width() - w) / 2;
	y += (ui_layout.large->h - f->h) / 2;
	for (int i = 0; i < n; i++) {
		char c[2] = { up[i], '\0' };
		gfx_text(f, x + i * (f->w + gap), y, c, ink);
	}
}

// Four boxes, filled up to the signal's bars
static void tac_bars(int x, int y, int h, uint8_t bars, color_t ink)
{
	for (int i = 0; i < 4; i++) {
		if (i < bars)
			gfx_fill(x + i * (h - 2), y, h - 4, h, ink);
		else
			gfx_rect(x + i * (h - 2), y, h - 4, h, ink);
	}
}

// The info line under the lower rule: what is happening, else the channel's identity (full) or the last caller (simple)
// A note (ui_w2_facts_t.note) centered in capitals: a refusal or problem boxed, a state plain
static void tac_note(const font_t *ft, int y, const ui_w2_facts_t *f, const w2_pal_t *p)
{
	char line[40], fit[40];
	int w = gfx_width();

	strncpy(line, f->note, sizeof line - 1);
	line[sizeof line - 1] = '\0';
	upper(line);
	gfx_text_fit(ft, line, w - 8, fit, sizeof fit);
	int tw = gfx_text_width(ft, fit);
	if (f->note_warn)
		boxed(ft, (w - tw - 6) / 2, y - 1, fit, p->ink);
	else
		gfx_text(ft, (w - tw) / 2, y, fit, p->ink);
}

static void tac_info(const radio_view_t *v, const ui_state_t *s, const ui_w2_facts_t *f, const w2_pal_t *p, int y,
	const char *emer_who)
{
	const font_t *ft = ui_layout.small;
	int w = gfx_width();
	char line[40];
	sbuf_t b;
	const char *word = NULL, *mid = NULL;
	if (emer_who != NULL) {
		word = TR(W2_STYLE_EMER, "EMER");
		mid = emer_who;
	} else if (f->tx) {
		word = "TX";
		mid = f->who;
	} else if (f->rx) {
		word = f->emergency ? TR(W2_STYLE_EMER, "EMER") : "RX";
		mid = f->who;
	} else if (f->scan) {
		word = TR(TOP_CHIP_SCAN, "SCAN");
		mid = f->scan_name;
	}
	int gap = gfx_height() >= UI_TALL_PX ? 6 : 3;
	if (word == NULL) {
		if (f->note != NULL && s->w2_home) {
			tac_note(ft, y, f, p);		// simple mode: the trunked system's state in the info line's place
		} else if (!s->w2_home) {
			gfx_text(ft, 0, y, f->info_l, p->ink);
			gfx_text(ft, w - gfx_text_width(ft, f->info_r), y, f->info_r, p->ink);
			if (f->note != NULL)
				tac_note(ft, y + ft->h + gap, f, p);	// under it, the trunked system's state
		} else if ((ui_svc_w2_style_extras() & 4) && f->last[0] &&
			   (gfx_height() < UI_TALL_PX || s->last_call.ms == 0)) {	// else the last call panel says it
			sb_init(&b, line, sizeof line);
			sb_str(&b, TR(W2_STYLE_LAST, "LAST: "));
			sb_str(&b, f->last);
			upper(line);
			text_center(ft, y, line, w, p->ink);
		}
		return;
	}
	int x = block(ft, 0, y - 1, word, p->ink, p->bg) + ft->w;
	int right = w;
	if (f->rx && emer_who == NULL) {
		right = w - 4 * (ft->h - 2);
		tac_bars(right + 2, y, ft->h, f->bars, p->ink);
	} else if (f->tx) {
		right = w - gfx_text_width(ft, f->power);
		gfx_text(ft, right, y, f->power, p->ink);
		// The transmit bar: the mic's level (f->bars while transmitting digital voice) in the receive bars' boxes,
		// left of the power
		if (ui_tx_bar_shown(v) && emer_who == NULL) {
			right -= 4 * (ft->h - 2) + ft->w / 2;
			tac_bars(right + 2, y, ft->h, f->bars, p->ink);
		}
	}
	if (mid != NULL && mid[0]) {
		char fit[40];
		strncpy(line, mid, sizeof line - 1);
		line[sizeof line - 1] = '\0';
		upper(line);
		gfx_text_fit(ft, line, right - x - ft->w, fit, sizeof fit);
		int mx = x + (right - x - gfx_text_width(ft, fit)) / 2;
		gfx_text(ft, mx < x ? x : mx, y, fit, p->ink);
	}
	// What the call is to, under it (full mode; simple mode hides the talkgroup)
	int ny = y + ft->h + gap;
	if (!s->w2_home && (f->rx || f->tx) && f->target[0] && emer_who == NULL) {
		strncpy(line, f->target, sizeof line - 1);
		line[sizeof line - 1] = '\0';
		upper(line);
		text_center(ft, ny, line, w, p->ink);
		ny += ft->h + gap;
	}
	// A call heard but not played: why, boxed under it (both modes: the speaker stays quiet and this says so)
	if (f->rx && f->note != NULL && emer_who == NULL)
		tac_note(ft, ny, f, p);
	(void)v;
}

static void tac_home(const radio_view_t *v, const ui_state_t *s, const w2_pal_t *p, const char *emer_who)
{
	const ui_layout_t *L = &ui_layout;
	const font_t *ft = L->small;
	int w = gfx_width();
	char buf[32];
	sbuf_t b;
	ui_w2_facts_t f;
	ui_w2_facts(v, s, &f);
	gfx_clear(p->bg);
	// A short screen (160x128 class): the same rows, stacked from the fonts' heights instead of spread over a portrait
	// panel (w2wfp.md 30.1)
	bool tall = gfx_height() >= UI_TALL_PX;

	// Status row: PT (CT once encryption is in), the power in a box, SQ, the battery
	int y = tall ? 2 : 1;
	int x = block(ft, 0, y, "PT", p->ink, p->bg) + 8;
	boxed(ft, x, y, f.power, p->ink);
	// The clock where SQ stood, while there is GPS time (w2wfp.md 38)
	if (f.clock) {
		sb_init(&b, buf, sizeof buf);
		clock_text(&b, &f);
	} else {
		strcpy(buf, "SQ");
	}
	gfx_text(ft, (w - gfx_text_width(ft, buf)) / 2 + (f.clock ? 0 : 12), y + 1, buf, p->ink);
	if (!s->no_battery) {
		sb_init(&b, buf, sizeof buf);
		sb_str(&b, TR(W2_STYLE_BAT, "BAT "));
		sb_u32(&b, s->battery_pct, 1);
		sb_chr(&b, '%');
		int bw = gfx_text_width(ft, buf);
		if (batt_low(v, s))
			block(ft, w - bw - 8, y, buf, p->ink, p->bg);
		else
			gfx_text(ft, w - bw - 2, y + 1, buf, p->ink);
	}
	y += ft->h + (tall ? 6 : 3);
	gfx_fill(0, y, w, 2, p->ink);
	y += tall ? 8 : 4;

	// PRESET nn and the protocol (full mode only)
	if (!s->w2_home) {
		sb_init(&b, buf, sizeof buf);
		sb_str(&b, TR(W2_STYLE_PRESET, "PRESET "));
		sb_u32(&b, v->zone_pos + 1u, 2);
		gfx_text(ft, 0, y, buf, p->ink);
		gfx_text(ft, w - gfx_text_width(ft, f.proto) - 2, y, f.proto, p->ink);
	}
	// The zone, then the channel large, in the middle of the screen's upper part (a portrait panel has height to spare)
	y = tall ? 92 : y + (s->w2_home ? 0 : ft->h + 2);
	strncpy(buf, v->zone_name, sizeof buf - 1);
	buf[sizeof buf - 1] = '\0';
	upper(buf);
	text_center(ft, y, buf, w, p->ink);
	y += ft->h + (tall ? 12 : 2);
	tac_channel(ui_title(v), y, p->ink);
	y += L->large->h + (tall ? 28 : 4);
	gfx_fill(0, y, w, 2, p->ink);
	y += tall ? 10 : 5;
	tac_info(v, s, &f, p, y, emer_who);
	// KE0TSE: the last call at idle, in the space under the info line (w2wfp.md 52)
	if (tall && !f.tx && !f.rx && emer_who == NULL) {
		const ui_last_call_look_t look = { p->ink, p->bg, p->ink, p->ink, true, s->w2_home };
		if (!s->w2_home || f.scan || f.note != NULL)
			y += ft->h + 8;
		if (!s->w2_home && f.note != NULL && !f.scan)
			y += ft->h + 6;
		(void)ui_draw_last_call(s, y, gfx_height() - y, &look);
	}
	style_toast(s, p, true);
}

// --- Modern ---

// A tower (a mast on two legs) and four rising bars
static void fut_signal(int x, int y, uint8_t bars, const w2_pal_t *p)
{
	gfx_vline(x + 4, y, 16, p->ink);
	gfx_pixel(x + 3, y + 1, p->ink);
	gfx_pixel(x + 5, y + 1, p->ink);
	for (int i = 0; i < 6; i++) {
		gfx_pixel(x + 4 - i * 4 / 6, y + 10 + i, p->ink);
		gfx_pixel(x + 4 + i * 4 / 6, y + 10 + i, p->ink);
	}
	x += 12;
	for (int i = 0; i < 4; i++) {
		int h = 4 + i * 4;
		gfx_fill(x + i * 6, y + 16 - h, 4, h, i < bars ? p->accent : p->dim);
	}
}

// Icons 16 px, drawn from lines: scan (binoculars), the key lock (a padlock), GPS (a pin)
static void icon_scan(int x, int y, color_t c)
{
	gfx_round_fill(x, y + 7, 7, 8, c);
	gfx_round_fill(x + 9, y + 7, 7, 8, c);
	gfx_fill(x + 6, y + 8, 4, 3, c);
	gfx_fill(x + 1, y + 3, 4, 5, c);
	gfx_fill(x + 11, y + 3, 4, 5, c);
}

static void icon_lock(int x, int y, color_t c, color_t bg)
{
	gfx_rect(x + 4, y + 1, 8, 8, c);
	gfx_rect(x + 5, y + 2, 6, 7, c);
	gfx_fill(x + 2, y + 7, 12, 9, c);
	gfx_fill(x + 7, y + 10, 2, 3, bg);
}

static void icon_gps(int x, int y, color_t c, color_t bg)
{
	gfx_round_fill(x + 3, y, 10, 10, c);
	gfx_fill(x + 6, y + 3, 4, 4, bg);
	for (int i = 0; i < 6; i++)
		gfx_hline(x + 4 + i, y + 9 + i, 8 - 2 * i, c);
}

// The icons that apply, centered, no empty slots
static void fut_icons(const ui_state_t *s, const ui_w2_facts_t *f, const w2_pal_t *p, int y)
{
	const font_t *ft = ui_layout.tiny;
	int pw_w = gfx_text_width(ft, f->power) + 6;
	// W2WFP: the mode always, as Tactical shows it ("P25" beside the power)
	const char *proto = f->proto != NULL ? f->proto : "";
	int pr_w = gfx_text_width(ft, proto);
	int n = 0, total = 0;
	bool scan = f->scan, lock = s->locked, gps = f->gps_fix;
	total += scan ? 16 : 0;
	total += lock ? 16 : 0;
	total += pw_w + pr_w;
	total += gps ? 16 : 0;
	n = (scan ? 1 : 0) + (lock ? 1 : 0) + 1 + (pr_w ? 1 : 0) + (gps ? 1 : 0);
	int gap = 10;
	int x = (gfx_width() - total - (n - 1) * gap) / 2;
	if (scan) {
		icon_scan(x, y, p->ink);
		x += 16 + gap;
	}
	if (lock) {
		icon_lock(x, y, p->ink, p->bg);
		x += 16 + gap;
	}
	gfx_rect(x, y - 1, pw_w, ft->h + 2, p->ink);
	gfx_text(ft, x + 3, y, f->power, p->ink);
	x += pw_w + gap;
	if (pr_w) {
		gfx_text(ft, x, y, proto, p->ink);
		x += pr_w + gap;
	}
	if (gps)
		icon_gps(x, y, p->ink, p->bg);
}

// A full-width band with its word centered (the medium font; a short screen's, the small one)
static void fut_banner(int y, const char *word, color_t bg, color_t fg)
{
	const font_t *f = gfx_height() >= UI_TALL_PX ? ui_layout.medium : ui_layout.small;
	int pad = gfx_height() >= UI_TALL_PX ? 4 : 2;
	gfx_fill(0, y, gfx_width(), f->h + 2 * pad, bg);
	gfx_text(f, center_x(f, word), y + pad, word, fg);
}

static void fut_home(const radio_view_t *v, const ui_state_t *s, const w2_pal_t *p, const char *emer_who)
{
	const ui_layout_t *L = &ui_layout;
	int w = gfx_width();
	char buf[40];
	sbuf_t b;
	ui_w2_facts_t f;
	ui_w2_facts(v, s, &f);
	gfx_clear(p->bg);
	// A short screen (160x128 class): the same parts, stacked from the fonts' heights, the event in the small font
	// (w2wfp.md 30.1)
	bool tall = gfx_height() >= UI_TALL_PX;
	const font_t *mid = tall ? L->medium : L->small;

	// Status row: the signal left, the clock (only with a valid time) in the middle, the battery right
	fut_signal(0, tall ? 3 : 1, f.bars, p);
	if (f.clock) {
		sb_init(&b, buf, sizeof buf);
		clock_text(&b, &f);
		gfx_text(L->small, center_x(L->small, buf), tall ? 2 : 3, buf, p->ink);
	}
	if (!s->no_battery) {
		if (tall)
			gfx_icon_battery(w - 34, 4, 32, 14, s->battery_pct, p->ink, batt_low(v, s) ? p->em_bg : p->accent);
		else
			gfx_icon_battery(w - 26, 4, 24, 11, s->battery_pct, p->ink, batt_low(v, s) ? p->em_bg : p->accent);
	}
	int y = tall ? 24 : 19;
	gfx_fill(0, y, w, tall ? 2 : 1, p->ink);
	y += tall ? 10 : 4;
	fut_icons(s, &f, p, y);

	// The channel large, the zone under it
	y = tall ? 78 : y + L->tiny->h + 5;
	text_center_scaled(L->large, y, ui_title(v), w, p->ink);
	y += L->large->h + (tall ? 4 : 1);
	text_center_scaled(mid, y, v->zone_name, w, tall ? p->ink : p->dim);
	y += mid->h + (tall ? 8 : 3);
	if ((ui_svc_w2_style_extras() & 2) && !s->w2_home) {
		sb_init(&b, buf, sizeof buf);
		sb_str(&b, f.proto);
		if (f.info_r[0]) {
			sb_str(&b, "  ");
			sb_str(&b, f.info_r);
		}
		if (f.info_l[0]) {
			sb_str(&b, "  ");
			sb_str(&b, f.info_l);
		}
		if (tall)
			text_center(L->small, y, buf, w, p->dim);
	}
	if (tall)
		y += L->small->h + 22;

	// The event banner, only while something happens, and who under it
	const char *under = NULL;
	if (emer_who != NULL || (f.rx && f.emergency)) {
		fut_banner(y, TR(EMERG_STATE_EMERGENCY, "EMERGENCY"), p->em_bg, p->em_fg);
		under = emer_who != NULL ? emer_who : f.who;
	} else if (f.tx) {
		fut_banner(y, f.waiting ? TR(CALL_STATE_WAITING, "WAITING") : "TX", p->tx_bg, p->tx_fg);
		under = f.target[0] && !s->w2_home ? f.target : f.who;	// simple mode shows no talkgroup
	} else if (f.rx) {
		color_t cb = p->rx_bg, cf = p->rx_fg;	// the caller's or its talkgroup's color (w2wfp.md 38)
		(void)contact_colors(f.color, &cb, &cf);
		fut_banner(y, "RX", cb, cf);
		under = f.who;
	} else if (f.scan) {
		sb_init(&b, buf, sizeof buf);
		sb_str(&b, TR(TOP_CHIP_SCAN, "SCAN"));
		if (f.scan_name != NULL) {
			sb_str(&b, "  ");
			sb_str(&b, f.scan_name);
		}
		char fit[40];
		gfx_text_fit(mid, buf, w - 8, fit, sizeof fit);
		fut_banner(y, fit, p->sc_bg, p->sc_fg);
	} else if (f.note != NULL) {
		// A trunked system's state between calls, where the banner goes, as Standard's talk line says it
		text_center(L->small, y + (tall ? 6 : 2), f.note, w, f.note_warn ? p->ink : p->dim);
	} else if (tall && s->last_call.ms != 0) {
		// KE0TSE: the last call and its caller's details (w2wfp.md 52), in place of the optional LAST line
		const ui_last_call_look_t look = { RGB565(28, 39, 51), RGB565(255, 255, 255), p->ink, p->dim, false, s->w2_home };
		(void)ui_draw_last_call(s, y - 14, gfx_height() - y + 14, &look);
	} else if ((ui_svc_w2_style_extras() & 1) && f.last[0]) {
		sb_init(&b, buf, sizeof buf);
		sb_str(&b, TR(W2_STYLE_LAST, "LAST: "));
		sb_str(&b, f.last);
		text_center(L->small, y + (tall ? 6 : 2), buf, w, p->dim);
	}
	y += mid->h + (tall ? 14 : 6);
	if (under != NULL && under[0])
		text_center_scaled(mid, y, under, w, p->ink);
	// The talk group under the caller (full mode; simple mode hides it)
	int ny = y + mid->h + (tall ? 4 : 1);
	// While transmitting digital voice: the mic meter under who we talk to
	if (f.tx && ui_tx_bar_shown(v) && emer_who == NULL)
		ui_draw_mic_meter(6, ny + (tall ? 6 : 2), gfx_width() - 12, tall ? 14 : 7, p->ink, p->dim, p->accent, p->rx_bg,
				  p->em_bg);
	if (f.rx && !s->w2_home && f.target[0] && emer_who == NULL) {
		text_center(L->small, ny, f.target, w, p->dim);
		ny += L->small->h + (tall ? 6 : 2);
	}
	// KE0TSE: the rest of the caller's directory record (surname, city) while they talk
	if (tall && f.rx && f.note == NULL && emer_who == NULL && s->last_call.more[0] &&
	    s->now_ms - s->last_call.ms < 2000u)
		text_center(L->small, ny, s->last_call.more, w, p->dim);
	// A call heard but not played: why, in the banner's colors so it reads as the call's state (both modes)
	if (f.rx && f.note != NULL && emer_who == NULL && !f.emergency) {
		int tw = gfx_text_width(L->small, f.note) + 12;
		if (tw > w)
			tw = w;
		gfx_fill((w - tw) / 2, ny - 2, tw, L->small->h + 4, p->rx_bg);
		text_center(L->small, ny, f.note, w, p->rx_fg);
	}
	style_toast(s, p, false);
}

#if CONFIG_FIELD_THEMES
// The tactical themes' own words, here because tools/i18n.py reads the .c files
enum { FIELD_TRANSMIT, FIELD_INCOMING, FIELD_STANDBY, FIELD_SIGNAL };
static const char *field_word(int k)
{
	return k == FIELD_TRANSMIT ? TR(FIELD_STATE_TRANSMIT, "TRANSMIT") :
		k == FIELD_INCOMING ? TR(FIELD_STATE_INCOMING, "INCOMING") :
		k == FIELD_STANDBY ? TR(FIELD_STATE_STANDBY, "STANDBY") : TR(FIELD_LABEL_SIGNAL, "SIG");
}
#include "field_themes.inc"
#endif

// --- Every other screen's top (w2wfp.md 33) ---

// A word in a solid block the strip's height (Tactical: inverted; Modern: a rounded chip in its banner colors)
static int strip_chip(const font_t *f, int x, int h, const char *word, color_t bg, color_t fg, bool round)
{
	int w = gfx_text_width(f, word) + 8;
	if (round)
		gfx_round_fill(x, 0, w, h, bg);
	else
		gfx_fill(x, 0, w, h, bg);
	gfx_text(f, x + 4, (h - f->h + 1) / 2, word, fg);
	return x + w;
}

// Modern's header band (w2wfp.md 33): a dark slate in both modes, white on it, the green of Dark mode's bars
static const w2_pal_t fut_band = {
	RGB565(28, 39, 51), RGB565(255, 255, 255), RGB565(110, 120, 130), RGB565(151, 196, 89),
	RGB565(239, 159, 39), RGB565(65, 36, 2), RGB565(226, 75, 74), RGB565(255, 255, 255),
	RGB565(47, 111, 208), RGB565(255, 255, 255), RGB565(95, 94, 90), RGB565(255, 255, 255)
};

int ui_w2_style_top(const radio_view_t *v, const ui_state_t *s, radio_state_t st, const char *prefix, const char *name)
{
	const w2_pal_t *p = style_pal(s->w2_style);
	if (p != NULL && s->w2_style == UI_W2_STYLE_MODERN)
		p = &fut_band;
	bool tac = s->w2_style == UI_W2_STYLE_TACTICAL;
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL) {
		p = &field_band;
		tac = false;
	}
#endif
	const ui_layout_t *L = &ui_layout;
	if (p == NULL || gfx_bpp() == 1 || gfx_height() < UI_TALL_PX)
		return -1;
	const font_t *f = L->small;
	int w = gfx_width(), h = L->strip_h, ty = (h - f->h + 1) / 2;
	char buf[16];
	sbuf_t b;
	ui_w2_facts_t fa;
	ui_w2_facts(v, s, &fa);
	// The state as the standard strip says it (P5: the word, never the color alone)
	const char *word = NULL;
	color_t cb = p->ink, cf = p->bg;
	if (st == RS_TX) {
		word = "TX";
		cb = p->tx_bg;
		cf = p->tx_fg;
	} else if (st == RS_RX || (st == RS_IDLE && v->monitor && v->ch.mode != RADIO_MODE_DMR)) {
		word = "RX";
		cb = p->rx_bg;
		cf = p->rx_fg;
		if (!tac && fa.rx && !fa.emergency)
			(void)contact_colors(fa.color, &cb, &cf);
	} else if (st == RS_TX_DENIED) {
		word = TR(TOP_STATE_NO_TX, "NO TX");
		cb = p->em_bg;
		cf = p->em_fg;
	} else if (fa.scan) {
		word = TR(TOP_CHIP_SCAN, "SCAN");
		cb = p->sc_bg;
		cf = p->sc_fg;
	}
	gfx_fill(0, 0, w, h, p->bg);
	int rx = w;
	if (tac) {
		// PT (or the state) inverted, the power boxed, the mode; the battery right, inverted when low
		int x = strip_chip(f, 0, h, word != NULL ? word : "PT", p->ink, p->bg, false) + 6;
		int pw = gfx_text_width(f, fa.power) + 6;
		gfx_rect(x, 0, pw, h, p->ink);
		gfx_text(f, x + 3, ty, fa.power, p->ink);
		gfx_text(f, x + pw + 6, ty, fa.proto, p->ink);
		int left = x + pw + 6 + gfx_text_width(f, fa.proto) + f->w;
		if (fa.clock) {	// the clock in the middle, as Home's, clear of the mode (w2wfp.md 38)
			sb_init(&b, buf, sizeof buf);
			clock_text(&b, &fa);
			int cx = center_x(f, buf);
			gfx_text(f, cx < left ? left : cx, ty, buf, p->ink);
		}
		if (!s->no_battery) {
			sb_init(&b, buf, sizeof buf);
			sb_str(&b, TR(W2_STYLE_BAT, "BAT "));
			sb_u32(&b, s->battery_pct, 1);
			sb_chr(&b, '%');
			if (batt_low(v, s))
				strip_chip(f, w - gfx_text_width(f, buf) - 8, h, buf, p->ink, p->bg, false);
			else
				gfx_text(f, w - gfx_text_width(f, buf) - 2, ty, buf, p->ink);
		}
	} else {
		// The tower and bars, the state chip; the clock in the middle; the lock and the battery right
		int x = 0;
		if (h >= 17)
			fut_signal(0, (h - 16) / 2, fa.bars, p);
		x = 38;
		if (word != NULL)
			strip_chip(f, x, h, word, cb, cf, true);
		if (fa.clock) {
			sb_init(&b, buf, sizeof buf);
			clock_text(&b, &fa);
			gfx_text(f, center_x(f, buf), ty, buf, p->ink);
		}
#if CONFIG_FIELD_THEMES
		else if (ui_field != NULL && prefix == NULL && name == NULL && word == NULL)
			gfx_text(f, center_x(f, "MM COMTECH") - 6, ty, "MM COMTECH", p->accent);
#endif
		if (!s->no_battery) {
#if CONFIG_FIELD_THEMES
			if (ui_field != NULL) {	// the per cent beside the battery
				sb_init(&b, buf, sizeof buf);
				sb_u32(&b, s->battery_pct, 1);
				sb_chr(&b, '%');
				rx -= gfx_text_width(f, buf) + 2;
				gfx_text(f, rx, ty, buf, batt_low(v, s) ? p->em_bg : p->ink);
			}
#endif
			rx -= 30;
			gfx_icon_battery(rx, (h - 12) / 2, 28, 12, s->battery_pct, p->ink, batt_low(v, s) ? p->em_bg : p->accent);
		}
		if (h >= 17 && s->locked) {
			rx -= 20;
			icon_lock(rx, (h - 16) / 2, p->ink, p->bg);
		}
	}
	if (prefix == NULL && name == NULL)
		return h;
	// The title row: Tactical's with its two-pixel rule, Modern's on the header band
	int y = h;
	color_t dim = ui_col.dim;
	if (tac) {
		// Its rule doubled, as Home's: an inverted title would run into the inverted selection under it
		gfx_fill(0, y, w, f->h + 2, p->bg);
		ui_draw_title(f, 0, y, w, prefix, name, p->ink);
		gfx_fill(0, y + f->h, w, 2, p->ink);
	} else {
		// On the band, under the strip: the band itself ends the header, no rule
		gfx_fill(0, y, w, f->h + 2, p->bg);
		ui_col.dim = p->dim;
		ui_draw_title(f, 0, y, w, prefix, name, p->ink);
	}
	ui_col.dim = dim;
	return y + f->h + 2;
}

bool ui_w2_style_home(const radio_view_t *v, const ui_state_t *s)
{
	const w2_pal_t *p = style_pal(s->w2_style);
	if (p == NULL || gfx_bpp() == 1)
		return false;
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL)
		field_home(v, s, NULL);
	else
#endif
	if (s->w2_style == UI_W2_STYLE_TACTICAL)
		tac_home(v, s, p, NULL);
	else
		fut_home(v, s, p, NULL);
	ui_draw_banner(s);
	return true;
}

bool ui_w2_style_emergency(const radio_view_t *v, const ui_state_t *s, uint32_t id, const char *name)
{
	const w2_pal_t *p = style_pal(s->w2_style);
	if (p == NULL || gfx_bpp() == 1)
		return false;
	char who[24];
	sbuf_t b;
	sb_init(&b, who, sizeof who);
	if (name != NULL && name[0]) {
		sb_str(&b, name);
	} else {
		sb_str(&b, "ID ");
		sb_u32(&b, id, 1);
	}
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL)
		field_home(v, s, who);
	else
#endif
	if (s->w2_style == UI_W2_STYLE_TACTICAL)
		tac_home(v, s, p, who);
	else
		fut_home(v, s, p, who);
	// How to answer it, small at the foot (the received emergency asks for OK; Home itself shows no keys)
	if (s->toast == NULL) {
		const font_t *f = ui_layout.tiny;
		const char *h = TR(EMERG_HINT, "OK acknowledge  Back hide");
		gfx_text(f, center_x(f, h), gfx_height() - f->h - 2, h, p->dim);
	}
	return true;
}
#endif
