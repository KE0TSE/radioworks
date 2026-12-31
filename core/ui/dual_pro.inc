// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Joseph Bay (KE0TSE)
// Original: MM ComTech firmware, https://github.com/KE0TSE/radioworks
// Modern Pro dual watch. Included by ui_screens.c inside CONFIG_DUAL_WATCH.
// Use a small fixed palette on the indexed display. Draw the background muted
// during a call instead of allocating a second frame buffer for the overlay.
// A tactical theme (w2wfp.md 53) lends its own colors
// The card of one channel (docs/spec/w2wfp.md 54) comes over every theme, so there it takes the theme's colors
static bool pro_themed;
#if CONFIG_FIELD_THEMES
#define PRO_COL(role, normal, themed) (ui_field != NULL ? ui_field->role : pro_themed ? ui_col.themed : normal)
#else
#define PRO_COL(role, normal, themed) (pro_themed ? ui_col.themed : normal)
#endif
#define PRO_BG PRO_COL(bg, RGB565(2, 9, 22), bg)
#define PRO_PANEL PRO_COL(panel, RGB565(7, 23, 45), bg)
#define PRO_BAR PRO_COL(bar, RGB565(15, 40, 71), hint_bg)
#define PRO_LINE PRO_COL(line, RGB565(56, 83, 117), line)
#define PRO_BLUE PRO_COL(accent, RGB565(16, 155, 255), priv)
#define PRO_TEXT PRO_COL(ink, RGB565(248, 252, 255), fg)
#define PRO_SOFT PRO_COL(soft, RGB565(164, 186, 208), dim)
#define PRO_RX PRO_COL(rx, RGB565(66, 245, 161), rx)
#define PRO_TX PRO_COL(tx, RGB565(255, 106, 111), tx)

// Keep tactical patterns in the gutters, away from text and rules.
static bool pro_sharp(const ui_state_t *s)
{
#if CONFIG_FIELD_THEMES
	return s->dual.on && s->dual.pro2 && ui_field && !ui_field->easy;
#else
	return false;
#endif
}

// A tactical theme on a big screen: the boxes reach both edges, and the text takes the room
static bool pro_wide(void)
{
#if CONFIG_FIELD_THEMES
	return ui_field != NULL && gfx_width() >= 220 && gfx_height() >= 280;
#else
	return false;
#endif
}

// Single-pixel, stepped corners. Keep both vertical strokes the same
// weight even where the opposite corner is cut.
static void pro_frame(int x, int y, int w, int h, color_t edge)
{
	gfx_fill(x + 1, y + 1, w - 2, h - 2, PRO_PANEL);
	gfx_hline(x + 2, y, w - 4, edge);
	gfx_hline(x + 2, y + h - 1, w - 4, edge);
	for (int side = 0; side < 2; side++) {
		int dx = side ? w - 1 : 0;
		int inset = side ? -1 : 1;
		gfx_vline(x + dx, y + 2, h - 4, edge);
		gfx_pixel(x + dx + inset, y + 1, edge);
		gfx_pixel(x + dx + inset, y + h - 2, edge);
	}
}

static void pro_box(int x, int y, int w, int h, int r, color_t edge, color_t inside)
{
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL && inside == ui_field->panel) {
		ui_field_panel(x, y, w, h, h >= 60 ? 12 : 6, edge, h >= 60 && edge != ui_field->line);
		return;
	}
#endif
	for (int i = 0; i < h; i++) {
		int n = i < h - 1 - i ? i : h - 1 - i;
		int inset = n < r ? r - n : 0;
		int width = w - 2 * inset;
		gfx_hline(x + inset, y + i, width, edge);
		if (n)
			gfx_hline(x + inset + 1, y + i, width - 2, inside);
	}
}

// Fit the complete string before resorting to the normal text shortening rule.
static void pro_text(const font_t *f, int x, int y, int w, int h, const char *s, int align, color_t c)
{
	if (w <= 0 || !s || !*s)
		return;
	const font_t *sizes[] = { ui_layout.medium, ui_layout.small, ui_layout.tiny, &font_aa_6x12, &font_5x8 };
	for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0] && gfx_text_width(f, s) > w; i++)
		if (sizes[i]->h <= h && sizes[i]->w < f->w)
			f = sizes[i];
#ifdef DM36_UI_LOW_STACK
	// Classic's row scratch is idle while the UI task draws Pro or a card.
	_Static_assert(sizeof dual_r3 >= 64, "dual text scratch");
	char *fit = dual_r3;
#else
	char fit[64];
#endif
	gfx_text_fit(f, s, w, fit, 64);
	int extra = w - gfx_text_width(f, fit);
	gfx_text(f, x + (align < 0 ? 0 : align ? extra : extra / 2), y + (h - f->h) / 2, fit, c);
}

static void pro_meter(int x, int y, int w, int h, int dbm, color_t c)
{
	int n = dbm < 0 ? (dbm + 130) / 6 : 0;
	for (int i = 0; i < 10; i++)
		gfx_fill(x + i * w / 10, y, w / 10 - 1, h, i < n ? c : PRO_LINE);
}

static void pro_freq(char *out, size_t len, const char *prefix, uint32_t hz)
{
	sbuf_t b;
	sb_init(&b, out, len);
	sb_str(&b, prefix);
	if (!hz) {
		sb_str(&b, "--");
		return;
	}
	sb_u32(&b, hz / 1000000u, 1);
	sb_chr(&b, '.');
	sb_u32(&b, hz / 100u % 10000u, 4);
	if (hz % 100u)
		sb_u32(&b, hz % 100u, 2);
}

// Twenty samples around the dial. No trigonometry or framebuffer allocation on the radio.
static void pro_dial(int x, int y, int radius, int percent, color_t accent)
{
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL && radius > 18) {	// the number is drawn over it
		ui_field_dial(x, y, radius, percent * 15 / 100, accent, "", NULL);
		return;
	}
#endif
	static const int8_t sine[] = {0, 31, 59, 81, 95, 100, 95, 81, 59, 31, 0, -31, -59, -81, -95, -100, -95, -81, -59, -31};
	for (int i = 0; i < 20; i++) {
		int dx = radius * sine[i] / 100, dy = radius * sine[(i + 5) % 20] / 100;
		gfx_fill(x + dx - 1, y - dy - 1, 3, 3, i * 5 < percent ? accent : PRO_LINE);
	}
}

void ui_draw_command(const radio_view_t *v, const ui_state_t *s, unsigned focus, unsigned mask, const char *grid)
{
	static const char *const names[] = {"Radio", "Scan", "Scope", "Satellite", "Logbook", "Recent", "Buddies", "GPS", "TG", "Quick"};
	int w = gfx_width(), h = gfx_height();
	bool mono = gfx_bpp() == 1, big = h >= 240 && w >= 200;
	color_t bg = mono ? 0 : PRO_BG, ink = mono ? 1 : PRO_TEXT, accent = mono ? 1 : PRO_BLUE;
	const font_t *f = big ? &font_aa_8x16 : &font_5x8;
	int gap = big ? 5 : 1, head = big ? 28 : 10, strip = big ? 55 : h >= 104 ? 24 : 0;
	int top = head + strip, row = (h - top) / 5, col = w / 2;
	char buf[32];
	sbuf_t b;
	gfx_clear(bg);
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL)
		ui_field_backdrop(head);
#endif
	gfx_fill(0, 0, w, head, mono ? ink : PRO_BAR);
	pro_text(f, gap, 0, w - gap * 2, head, "COMMAND CENTER", 0, mono ? bg : ink);
	if (strip) {
		for (int i = 0; i < 2; i++) {
			const ui_dual_pane_t *p = &s->dual.pane[i];
			int x = col * i + gap, width = col - 2 * gap;
			bool selected = s->dual.on ? s->dual.sel == i : i == 0;
			color_t edge = mono ? ink : selected ? PRO_RX : PRO_SOFT;
			sb_init(&b, buf, sizeof buf);
			sb_str(&b, i ? "B " : "A ");
			if (s->dual.on) sb_str(&b, p->name);
			else sb_str(&b, i ? "OFF" : ui_mode_name(v->ch.mode));
			pro_text(f, x, head, width, strip / 2, buf, -1, edge);
			if (s->dual.on || !i) {
				pro_freq(buf, sizeof buf, "", s->dual.on ? p->rx_hz : v->ch.rx_hz);
				pro_text(f, x, head + strip / 2, width, strip / 2 - 1, buf, -1, ink);
			}
			gfx_hline(x, top - 1, width, edge);
		}
	}
	for (unsigned i = 0; i < 10; i++) {
		int x = (i % 2) * col + gap, y = top + (i / 2) * row + gap / 2;
		bool active = focus == i, available = (mask & (1u << i)) != 0;
		color_t fg = active ? bg : mono || available ? ink : PRO_SOFT;
		int width = col - 2 * gap, height = row - gap;
		if (mono || row < 15)
			gfx_fill(x, y, width, height, active ? accent : bg);
		else
			pro_box(x, y, width, height, big ? 5 : 2, active ? accent : PRO_LINE, active ? accent : PRO_PANEL);
		sb_init(&b, buf, sizeof buf);
		sb_chr(&b, '0' + (i + 1) % 10);
		sb_chr(&b, available ? ' ' : '-');
		sb_str(&b, i == 7 && *grid ? grid : names[i]);
		if (i == 8) {
			sb_chr(&b, ' ');
			sb_u32(&b, ui_disconnect_tg(), 1);
		}
		pro_text(f, x + 2, y, width - 4, height, buf, 0, fg);
	}
}

// A pane's row: the slot and color code (or the tone, the NAC) and the talk group
static void pro_row_text(const ui_dual_pane_t *p, char *out, size_t len)
{
	sbuf_t b;
	sb_init(&b, out, len);
	sb_str(&b, p->detail);
	if (p->target[0]) {
		if (p->detail[0])
			sb_chr(&b, ' ');
		sb_str(&b, p->target);
	}
}

// --- KE0TSE: Duty, a public-safety portable's look on Modern Pro 2.0's panes (two channels, the same cards) ---
// Black, a status bar of signal bars, clock and battery, square panes with the zone in blue over the channel in large
// white, its mode and power in boxed tags, and a full-width RECEIVING (green) or TRANSMITTING (red) bar in the pane
#define DUTY_BG PRO_COL(bg, RGB565(0, 0, 0), bg)
#define DUTY_PANEL PRO_COL(panel, RGB565(4, 12, 24), bg)
#define DUTY_BAR PRO_COL(bar, RGB565(15, 40, 71), hint_bg)
#define DUTY_BUSY PRO_COL(warn, RGB565(239, 159, 39), warn)

// Four rising bars, lit by the signal (dBm; 0: none)
static void duty_bars(int x, int y, int h, int dbm, color_t on)
{
	int n = dbm < 0 && dbm != INT16_MIN ? (dbm + 125) / 12 + 1 : 0;
	if (n > 4)
		n = 4;
	for (int i = 0; i < 4; i++) {
		int bh = h * (i + 1) / 4;
		gfx_fill(x + i * 5, y + h - bh, 4, bh, i < n ? on : PRO_LINE);
	}
}

// A word in a box: inverted (fill) or outlined
static int duty_tag(const font_t *f, int x, int y, int h, const char *word, color_t c, bool fill)
{
	if (!word || !word[0])
		return 0;
	int w = gfx_text_width(f, word) + 6;
	if (fill)
		gfx_fill(x, y, w, h, c);
	else
		gfx_rect(x, y, w, h, c);
	gfx_text(f, x + 3, y + (h - f->h) / 2, word, fill ? DUTY_BG : c);
	return w;
}

static void duty_strip(const radio_view_t *v, const ui_state_t *s, int h)
{
	int w = gfx_width();
	const font_t *f = &font_aa_8x16;
	if (s->locked || s->unread || s->no_battery || s->battery_pct <= 15 || v->state == RS_TX) {
		ui_draw_top(v, s, NULL, NULL);
		return;
	}
	gfx_fill(0, 0, w, h - 1, DUTY_BAR);
	const ui_dual_t *d = &s->dual;
	unsigned at = d->rx != UI_DUAL_NONE && d->rx < 2 ? d->rx : d->sel < 2 ? d->sel : 0;
	duty_bars(5, 3, h - 7, d->pane[at].rx ? d->pane[at].rssi_dbm : 0, PRO_RX);
	char buf[16];
	sbuf_t b;
	sb_init(&b, buf, sizeof buf);
	ui_position_t pos;
	if (s->gps >= UI_GPS_SEARCH && ui_svc_position(&pos) && pos.utc_hms != 0xffffffffu) {
		uint32_t mins = pos.utc_hms / 10000u * 60u + pos.utc_hms / 100u % 100u;
		bool utc = true;
#if CONFIG_W2_STYLES
		uint8_t opts = ui_svc_w2_style_extras();
		utc = (opts & 8u) != 0;
		if (!utc)
			mins = clock_local_minutes(pos.date, pos.utc_hms, s->w2_utc_off,
				(opts & 16u) ? CLOCK_DST_US : (opts & 32u) ? CLOCK_DST_EU : CLOCK_DST_NONE);
#endif
		sb_u32(&b, mins / 60u % 24u, 2);
		sb_chr(&b, ':');
		sb_u32(&b, mins % 60u, 2);
		if (utc)
			sb_chr(&b, 'Z');
	} else {
		sb_str(&b, "DUAL");
	}
	pro_text(f, 0, 0, w, h, buf, 0, PRO_SOFT);
	int bw = 2 * f->w + 4, bh = f->h / 2 + 1;
	gfx_icon_battery(w - bw - 5, (h - bh) / 2, bw, bh, s->battery_pct, PRO_TEXT,
			 s->battery_pct <= 30 ? DUTY_BUSY : PRO_RX);
#if CONFIG_GPS
	if (s->gps != UI_GPS_NONE) {
		const gps_glyph_t *g = gps_glyph(bh);
		gps_icon(w - bw - 10 - g->w, (h - g->h) / 2, g, s->gps, PRO_TEXT);
	}
#endif
}

static void duty_pane(const ui_state_t *s, int i, int y, int h, bool dim, bool tx)
{
	const ui_dual_pane_t *p = &s->dual.pane[i];
	int w = gfx_width();
	bool sel = s->dual.sel == i;
	const font_t *f = ui_layout.small;
	int margin = pro_wide() ? 0 : 4, x = margin + 6, end = w - x, row = 20;
	color_t ink = dim ? PRO_LINE : PRO_TEXT, blue = dim ? PRO_LINE : PRO_BLUE, soft = dim ? PRO_LINE : PRO_SOFT;
	color_t edge = dim ? PRO_LINE : tx ? PRO_TX : p->rx ? PRO_RX : sel ? PRO_BLUE : PRO_LINE;
	pro_box(margin, y, w - 2 * margin, h, 2, edge, DUTY_PANEL);
	if (sel && !dim)
		pro_box(margin + 1, y + 1, w - 2 * margin - 2, h - 2, 2, edge, DUTY_PANEL);	// a 2 px edge on the selected one
	int top = y + 5;
	// The pane's letter, the zone in blue, the power right
	int tw = duty_tag(f, x, top, row, i ? "B" : "A", sel ? blue : soft, sel);
	const char *power = ui_power_name(p->power, p->tx_hz);
	int pw = gfx_text_width(f, power) + 6;
	pro_text(f, x + tw + 6, top, end - x - tw - pw - 12, row, p->vfo ? "VFO" : p->zone, -1, blue);
	duty_tag(f, end - pw, top, row, power, soft, false);
	// The channel, large
	char buf[48];
	dual_name(s, i, buf, sizeof buf);
	int bar = 22, by = y + h - bar - 4;
	int ny = top + row + 2;
	pro_text(ui_layout.large, x, ny, end - x, by - ny - 2, buf, -1, ink);
	// The bottom: the call's bar, else the mode in a box and the talk group or the channel's details
	if (!dim && (tx || p->rx || p->busy)) {
		color_t c = tx ? PRO_TX : p->rx ? PRO_RX : DUTY_BUSY;
		gfx_fill(margin + 2, by, w - 2 * margin - 4, bar, c);
		pro_text(ui_layout.small, x, by, end - x - 30, bar, tx ? "TRANSMITTING" : p->rx ? "RECEIVING" : "BUSY", -1, DUTY_BG);
		if (p->rx && !tx)
			duty_bars(end - 20, by + 4, bar - 8, p->rssi_dbm, DUTY_BG);
		return;
	}
	int mw = duty_tag(f, x, by + 1, bar - 2, dual_mode_word(p), blue, true);
	pro_row_text(p, buf, sizeof buf);
	if (buf[0])
		pro_text(f, x + mw + 6, by, end - x - mw - 6, bar, buf, -1, soft);
	else {
		pro_freq(buf, sizeof buf, "", p->rx_hz);
		pro_text(f, x + mw + 6, by, end - x - mw - 6, bar, buf, -1, soft);
	}
}

static void pro_strip(const radio_view_t *v, const ui_state_t *s, int h)
{
	int w = gfx_width();
	const font_t *f = h >= 18 ? &font_aa_8x16 : &font_5x8;
	if (s->locked || s->unread || s->no_battery || s->battery_pct <= 15 || v->state == RS_TX) {
		ui_draw_top(v, s, NULL, NULL);
		return;
	}
	gfx_fill(0, 0, w, h - 1, PRO_PANEL);
	if (pro_sharp(s))
		gfx_hline(0, h - 1, w, PRO_LINE);
	char buf[16];
	sbuf_t b;
	sb_init(&b, buf, sizeof buf);
	ui_position_t pos;
	if (s->gps >= UI_GPS_SEARCH && ui_svc_position(&pos) && pos.utc_hms != 0xffffffffu) {
		uint32_t mins = pos.utc_hms / 10000u * 60u + pos.utc_hms / 100u % 100u;
		bool utc = true;
#if CONFIG_W2_STYLES
		uint8_t opts = ui_svc_w2_style_extras();
		utc = (opts & 8u) != 0;
		if (!utc)
			mins = clock_local_minutes(pos.date, pos.utc_hms, s->w2_utc_off,
				(opts & 16u) ? CLOCK_DST_US : (opts & 32u) ? CLOCK_DST_EU : CLOCK_DST_NONE);
#endif
		sb_u32(&b, mins / 60u % 24u, 2);
		sb_chr(&b, ':');
		sb_u32(&b, mins % 60u, 2);
		if (utc)
			sb_chr(&b, 'Z');
	} else {
		sb_str(&b, "DUAL");
	}
	pro_text(f, 4, 0, 6 * f->w, h, buf, -1, PRO_TEXT);
	pro_text(f, 0, 0, w, h, s->dual.pro2 ? "MM PRO 2.0" : "MM COMTECH", 0, PRO_TEXT);
	sb_init(&b, buf, sizeof buf);
	sb_u32(&b, s->battery_pct, 1);
	sb_chr(&b, '%');
	int x = w - 3 - gfx_text_width(f, buf);
	pro_text(f, x, 0, w - x, h, buf, -1, PRO_TEXT);
	int bw = 2 * f->w, bh = f->h / 2 + 1;
	x -= bw + 4;
	gfx_icon_battery(x, (h - bh) / 2, bw, bh, s->battery_pct, PRO_TEXT, PRO_TEXT);
#if CONFIG_GPS
	if (s->gps != UI_GPS_NONE && h >= 18) {
		const gps_glyph_t *g = gps_glyph(bh);
		gps_icon(x - g->w - 3, (h - g->h) / 2, g, s->gps, PRO_TEXT);
	}
#endif
}

static void pro_pane(const ui_state_t *s, int i, int y, int h, bool dim, bool tx)
{
	const ui_dual_pane_t *p = &s->dual.pane[i];
	int w = gfx_width();
	bool big = gfx_height() >= 280, sel = s->dual.sel == i;
	bool wide = pro_wide();
	int margin = wide ? 0 : big ? 6 : 2, x = wide ? 7 : big ? 12 : 6, end = w - x;
	const font_t *f = big ? ui_layout.small : &font_5x8;
	int row = big ? 20 : 8;
	int title = big ? row : h >= 36 ? 12 : row;
	const font_t *label = !big && title == 12 ? &font_aa_6x12 : f;
	color_t ink = dim ? PRO_LINE : PRO_TEXT, blue = dim ? PRO_LINE : PRO_BLUE;
	color_t accent = dim ? PRO_LINE : tx ? PRO_TX : p->rx ? PRO_RX : sel ? PRO_BLUE : PRO_LINE;
	bool sharp = pro_sharp(s);
	if (sharp)
		pro_frame(margin, y, w - 2 * margin, h, accent);
	else
		pro_box(margin, y, w - 2 * margin, h, big ? 6 : 3, accent, PRO_PANEL);
	int top = y + (big ? 4 : 2);
	int tag = big ? 24 : 10;
	if (sharp) {
		int span = end - x - (big ? 54 : 0);
		gfx_fill(x - 1, top, span + 2, title, PRO_BAR);
		gfx_hline(x, top + title + (big ? 0 : 1), span, PRO_LINE);
	}
	if (!sharp || sel)
		gfx_fill(x, top, tag, title, blue);
	pro_text(label, x, top, tag, title, i ? "B" : "A", 0, sharp && !sel ? ink : PRO_BG);
	const char *state = tx ? "TX" : p->rx ? "RX" : p->busy ? "BUSY" : sel ? "PTT" : "";
	char buf[48];
	dual_name(s, i, buf, sizeof buf);
	if (s->dual.pro2 && big) {
		int cx = end - 25, cy = y + h / 2;
		int signal = p->rx && p->rssi_dbm < 0 ? p->rssi_dbm : 0;
		pro_dial(cx, cy, 22, signal ? (signal + 130) * 100 / 60 : 0, dim ? PRO_LINE : PRO_RX);
		char db[12];
		sbuf_t meter;
		sb_init(&meter, db, sizeof db);
		if (signal) sb_i32(&meter, signal);
		else sb_str(&meter, state[0] ? state : "--");
		pro_text(&font_aa_6x12, cx - 18, cy - 7, 36, 14, db, 0, ink);
		pro_text(f, x + tag + 5, top, 50, row, dual_mode_word(p), -1, blue);
		pro_text(f, x + tag + 55, top, end - x - tag - 110, row, ui_power_name(p->power, p->tx_hz), 1, ink);
		pro_text(ui_layout.large, x, top + row, end - x - 54, wide ? h - 70 : h - 66, buf, -1, ink);
		pro_freq(buf, sizeof buf, "", p->rx_hz);
		if (wide)
			pro_text(ui_layout.large, x, y + h - 46, end - x - 54, 24, buf, -1, ink);
		else
			pro_text(f, x, y + h - 42, end - x - 54, row, buf, -1, ink);
		pro_row_text(p, buf, sizeof buf);
		pro_text(f, x, y + h - row - 2, end - x, row, buf, -1, dim ? PRO_LINE : PRO_SOFT);
		return;
	}
	if (big) {
		int mx = x + tag + 6;
		gfx_fill(mx, top, 49, row, blue);
		pro_text(f, mx, top, 49, row, dual_mode_word(p), 0, PRO_BG);
		pro_text(f, mx + 56, top, end - mx - 94, row, ui_power_name(p->power, p->tx_hz), -1, ink);
		pro_text(f, end - 36, top, 36, row, state, 1, tx || p->rx ? accent : ink);
		pro_text(ui_layout.large, x, top + row, end - x, h - 66, buf, -1, ink);
	} else {
		pro_text(label, x + tag + 3, top, 28, title, dual_mode_word(p), -1, blue);
		pro_text(label, x + tag + 32, top, end - x - tag - 55, title, buf, -1, ink);
		pro_text(label, end - 22, top, 22, title, state, 1, ink);
	}
	int freq_h = big ? row : h >= 38 ? 12 : row;
	const font_t *freq = !big && freq_h == 12 ? &font_aa_6x12 : f;
	int fy = big ? y + h - 42 : top + title + (h - 4 - title - freq_h - row) / 2;
	int half = (end - x) / 2;
	if (sharp)
		gfx_vline(x + half, fy + 1, freq_h - 2, PRO_LINE);
	pro_freq(buf, sizeof buf, "RX ", p->rx_hz);
	pro_text(freq, x, fy, half - 1, freq_h, buf, -1, ink);
	pro_freq(buf, sizeof buf, "TX ", p->tx_hz);
	pro_text(freq, x + half, fy, half, freq_h, buf, 1, dim ? PRO_LINE : PRO_TX);
	pro_row_text(p, buf, sizeof buf);
	int dy = y + h - row - 2, mw = big ? 78 : 40;
	if ((s->dual.pro2 || s->dual.duty) && !big) {
		pro_text(f, x, dy, end - x - 35, row, buf, -1, dim ? PRO_LINE : PRO_SOFT);
		if (p->rx && p->rssi_dbm < 0 && p->rssi_dbm != INT16_MIN) {
			sbuf_t b;
			sb_init(&b, buf, sizeof buf);
			sb_i32(&b, p->rssi_dbm);
			pro_text(f, end - 34, dy, 34, row, buf, 1, dim ? PRO_LINE : PRO_RX);
		} else
			pro_meter(end - 30, dy + 2, 30, 4, 0, PRO_LINE);
		return;
	}
	pro_text(f, x, dy, end - x - mw - 3, row, buf, -1, dim ? PRO_LINE : PRO_SOFT);
	pro_meter(end - mw, dy + row / 4, mw, row / 2, p->rx ? p->rssi_dbm : 0, dim ? PRO_LINE : PRO_RX);
}

static void pro_history(const ui_state_t *s, int y, int bottom, bool dim)
{
	bool wide = pro_wide();
	int w = gfx_width(), left = wide ? 0 : 6, edge = wide ? 0 : 2;	// edge: the box's own, on a tactical theme
	bool big = bottom - y >= 70;
	const font_t *f = wide && big ? ui_layout.small : big ? &font_aa_8x16 : &font_5x8;
	color_t ink = dim ? PRO_LINE : PRO_TEXT;
	if (big) {
		gfx_fill(left, y, w - 2 * left, 18, PRO_BAR);
		pro_text(f, wide ? 7 : 12, y, w - 24, 18, "LAST HEARD", -1, ink);
		y += 18;
	}
	const ui_dual_t *d = &s->dual;
	int row = (bottom - y) / 3;
	if (row < 8)
		return;
#if CONFIG_FIELD_THEMES
	if (d->calls && pro_sharp(s))
		gfx_fill(edge, y, w - 2 * edge, bottom - y, PRO_PANEL);
	if (!d->calls && pro_sharp(s)) {
		int height = bottom - y;
		pro_frame(edge, y, w - 2 * edge, height, PRO_LINE);
		pro_text(f, left, y, w - left * 2, height, TR(EMPTY_NO_CALLS_HEARD, "No calls heard yet"), 0, PRO_SOFT);
		return;
	}
	if (!d->calls && ui_field != NULL)
		gfx_fill(left, y, w - left * 2, row, PRO_PANEL);	// over the camouflage
#endif
	if (!d->calls)
		pro_text(f, left, y, w - left * 2, row, TR(EMPTY_NO_CALLS_HEARD, "No calls heard yet"), 0, PRO_SOFT);
	for (int i = 0; i < d->calls && i < 3; i++, y += row) {
		int tw = big ? 16 : 9;
		gfx_fill(left, y, w - left * 2, row, PRO_PANEL);
		if (row > f->h)
			gfx_hline(left, y + row - 1, w - left * 2, PRO_LINE);
		int tx = wide ? 6 : left + 2;
		gfx_fill(tx, y + (row - f->h) / 2, tw, f->h, dim ? PRO_LINE : PRO_BLUE);
		pro_text(f, tx, y, tw, row, d->hist[i].pane ? "B" : "A", 0, PRO_BG);
		int x = tx + tw + 5, end = wide ? w - 6 : w - left - 3;
		char age[16];
		sbuf_t b;
		sb_init(&b, age, sizeof age);
		sb_age_long(&b, s->now_ms - d->hist[i].ms);
		const char *name = d->hist[i].caller;
		int aw = gfx_text_width(f, age);
		if (gfx_text_width(f, name) + aw + 2 * f->w <= end - x) {
			pro_text(f, end - aw, y, aw, row, age, 1, dim ? PRO_LINE : PRO_SOFT);
			end -= aw + f->w;
		}
		pro_text(f, x, y, end - x, row, name, -1, ink);
	}
}

// Use the visible dimensions after the display driver removes the bezel.
static bool pro_full_card(const ui_state_t *s)
{
#if defined(UI_FULL_CALLER) && UI_FULL_CALLER
	return gfx_width() >= 220 && gfx_height() >= 300 && gfx_bpp() != 1 &&
	       !s->toast && s->banner.kind == UI_BANNER_NONE;
#else
	return false;
#endif
}

static const font_t *pro_title_font(const char *text, int width)
{
	if (gfx_text_width(FONT_LARGEST, text) <= width)
		return FONT_LARGEST;
	return gfx_text_width(&font_12x24, text) <= width ? &font_12x24 : &font_8x16;
}

static void pro_pair(int x, int y, int width, int h, const char *label, const char *value, color_t fg)
{
	const font_t *f = h >= 28 ? &font_8x16 : h >= 16 ? &font_aa_8x16 : &font_5x8;
	int offset = gfx_text_width(f, label) + f->w;
	pro_text(f, x, y, offset, h, label, -1, fg);
	if (h >= 28 && gfx_text_width(&font_12x24, value) <= width - offset)
		f = &font_12x24;
	pro_text(f, x + offset, y, width - offset, h, value, 1, fg);
}

// The temporary volume overlay can be taller than the Modern Pro status strip.
static int pro_volume_height(const ui_state_t *s)
{
#if CONFIG_VOLUME_BAR
	if (s->volbar >= 0)
		return RFOUNDRY_VOLUME_B && s->volbar_b >= 0 ? gfx_height() - ui_volume_bars_y() : ui_layout.strip_h;
#endif
	return 0;
}

// The channel or the repeater isn't ours yet: nothing said now goes out
#if CONFIG_DMR
#define PRO_TX_WAITS(v) ((v)->ch.mode == RADIO_MODE_DMR && (v)->dmr.active && (v)->dmr.state == RDMR_TX_WAIT)
#else
#define PRO_TX_WAITS(v) false
#endif

// Keep the cached directory suffix intact. Its words may include both
// the surname and location. Balance long records across two rows.
static void pro_location(const char *extra, int y, int h, char *buf, size_t len)
{
	int width = gfx_width() - 16;
	if (gfx_text_width(&font_12x24, extra) <= width) {
		pro_text(&font_12x24, 8, y, width, h, extra, 0, PRO_TEXT);
		return;
	}
	str_copy(buf, len, extra);
	char *split = NULL;
	int best = 0;
	for (char *s = buf; *s; s++) {
		if (*s != ' ')
			continue;
		*s = 0;
		int left = gfx_text_width(&font_12x24, buf);
		int right = gfx_text_width(&font_12x24, s + 1);
		*s = ' ';
		int widest = left > right ? left : right;
		if (left && right && (!split || widest < best)) {
			best = widest;
			split = s;
		}
	}
	if (!split) {
		pro_text(&font_8x16, 8, y, width, h, buf, 0, PRO_TEXT);
		return;
	}
	*split++ = 0;
	const font_t *f = best <= width ? &font_12x24 : &font_8x16;
	pro_text(f, 8, y, width, h / 2, buf, 0, PRO_TEXT);
	pro_text(f, 8, y + h / 2, width, h / 2, split, 0, PRO_TEXT);
}

static void pro_identity(const ui_dual_t *d, const ui_dual_pane_t *p, const char *call,
			 const char *first, color_t accent, char *buf, size_t len)
{
	int w = gfx_width() - 16, footer = gfx_height() - 89;
	sbuf_t b;
	sb_init(&b, buf, len);
	sb_u32(&b, d->src, 1);
	bool numeric = !strcmp(buf, call);
	const char *person = numeric ? "DMR ID" : first && *first ? first : p->name;
	int y = d->extra[0] ? 36 : 58;
	pro_text(pro_title_font(call, w), 8, y, w, 44, call, 0, PRO_TEXT);
	pro_text(pro_title_font(person, w), 8, y + 44, w, 40, person, 0, accent);
	sb_init(&b, buf, len);
	if (numeric)
		sb_str(&b, p->name);
	else {
		sb_str(&b, "DMR ID ");
		sb_u32(&b, d->src, 1);
	}
	pro_text(&font_12x24, 8, y + 86, w, 32, buf, 0, PRO_TEXT);
	if (d->extra[0])
		pro_location(d->extra, y + 120, footer - y - 120, buf, len);
	gfx_hline(8, footer, w, PRO_LINE);
	sb_init(&b, buf, len);
	if (d->dst) {
		sb_u32(&b, d->dst, 1);
		size_t n = strlen(buf);
		if (d->group && !strncmp(p->target, "TG ", 3) && !strncmp(p->target + 3, buf, n) &&
		    p->target[3 + n] == ' ' && gfx_text_width(&font_8x16, p->target + 3) <= w - 80)
			sb_str(&b, p->target + 3 + n);
	} else
		sb_str(&b, "--");
	pro_pair(8, footer + 3, w, 28, d->group ? "Talkgroup" : "Private", buf, PRO_TEXT);
	pro_pair(8, footer + 31, w, 28, "Slot / Color", p->detail, PRO_TEXT);
	if (d->signal < 0 && d->signal != INT16_MIN) {
		sb_init(&b, buf, len);
		sb_i32(&b, d->signal);
		sb_str(&b, " dBm");
		pro_meter(8, footer + 68, w - 146, 11, d->signal, accent);
		pro_text(&font_8x16, 8 + w - 146, footer + 59, 72, 28, buf, 1, PRO_TEXT);
	}
	sb_init(&b, buf, len);
	sb_mmss(&b, d->seconds);
	pro_text(&font_12x24, 8 + w - 70, footer + 59, 70, 28, buf, 1, PRO_TEXT);
}

static void __attribute__((noinline)) pro_card(const radio_view_t *v, const ui_state_t *s, bool tx)
{
	const ui_dual_t *d = &s->dual;
	unsigned pane = !d->on ? 0 : tx ? d->sel : d->source_pane;	// off: the one channel, in pane 0 (docs/spec/w2wfp.md 54)
	const ui_dual_pane_t *p = &d->pane[pane];
	int w = gfx_width(), h = gfx_height();
	bool big = h >= 280, mono = gfx_bpp() == 1;
	bool full = pro_full_card(s);
	int pad = big ? 12 : mono ? 1 : 5, x = full ? 8 : pad + (big ? 11 : 4), width = w - 2 * x;
	int height = big ? 218 : mono ? 62 : 106, y = (h - height) / 2;
	int bars = pro_volume_height(s);
	if (!d->on && !mono) {		// one channel: under the status strip
		y = ui_layout.strip_h + (h - ui_layout.strip_h - height) / 2;
		if (big)
			y -= (h - ui_layout.hint_y) / 2;
	}
	if (bars > y && bars + height <= h)
		y = bars;
	color_t accent = mono ? 1 : tx ? PRO_TX : d->live ? PRO_RX : PRO_BLUE;
	color_t ink = mono ? 1 : PRO_TEXT, paper = mono ? 0 : PRO_BG;
	if (full) {
		gfx_fill(0, 0, w, h, accent);
		gfx_fill(1, 34, w - 2, h - 35, PRO_PANEL);
		y = 0;
	} else if (pro_sharp(s))
		pro_frame(pad, y, w - 2 * pad, height, accent);
	else
		pro_box(pad, y, w - 2 * pad, height, big ? 7 : 2, accent, mono ? 0 : PRO_PANEL);
	int head = full ? 34 : big ? 25 : mono ? 9 : 13;
	int hy = full ? 0 : y + 2;
	if (!full)
		gfx_fill(pad + 2, hy, w - 2 * pad - 4, head, accent);
	const font_t *f = full ? &font_8x16 : big ? &font_aa_8x16 : &font_5x8;
	pro_text(full ? &font_12x24 : big ? ui_layout.medium : f, x, hy, width - (big ? 55 : 32), head,
		 tx ? PRO_TX_WAITS(v) ? "WAITING" : "TRANSMITTING" : d->buddy ? "BUDDY" : d->live ? "RECEIVING" : "LAST CALL", -1, paper);
	pro_text(f, w - x - 5 * f->w, hy, 5 * f->w, head, !d->on ? dual_mode_word(p) : pane ? "VFO B" : "VFO A", 1, paper);
	y += head + 3;
	char value[48];
#ifdef DM36_UI_LOW_STACK
	// The name and its substring are drawn before the first detail row.
	char *name = value;
#else
	char name[48];
#endif
	bool more;
	gfx_text_alt(tx ? p->name : p->caller, 0, name, sizeof value, &more);
	char *first = !tx && d->src ? strchr(name, ' ') : NULL;
	if (first)
		*first++ = 0;
	if (!name[0])
		str_copy(name, sizeof value, dual_mode_word(p));
	if (full && !tx && d->src && p->mode == RADIO_MODE_DMR) {
		pro_identity(d, p, name, first, accent, value, sizeof value);
		return;
	}
	int title = full ? 45 : big ? 40 : mono ? 9 : 18;
	bool timer = (d->pro2 || d->duty) && tx && big && v->tot_s && !mono;
	if (timer) {
		unsigned used = v->tx_elapsed_ms / 1000u;
		unsigned left = used < v->tot_s ? v->tot_s - used : 0;
		pro_dial(x + width - 21, y + title / 2, 17, (int)(100u * left / v->tot_s), PRO_TX);
		char text[8];
		sbuf_t t;
		sb_init(&t, text, sizeof text);
		sb_u32(&t, left, 1);
		pro_text(&font_5x8, x + width - 34, y, 26, title, text, 0, ink);
	}
	int span = width - (timer ? 43 : 0);
	pro_text(full ? pro_title_font(name, span) : big ? ui_layout.large : mono ? f : &font_aa_8x16,
		 x, y, span, title, name, 0, ink);
	y += title;
	int sub = full ? 34 : big ? 24 : mono ? 8 : 12;
	pro_text(full ? &font_12x24 : big ? ui_layout.medium : mono ? f : &font_aa_6x12, x, y, width, sub,
		 first && *first ? first : tx ? p->target : p->name, 0, accent);
	y += sub;
	if (!mono) {
		int loc = full ? 30 : big ? 20 : 9;
		// The mode already appears in the single-channel header or dual-watch details.
		if (tx && ui_tx_bar_shown(v) && !PRO_TX_WAITS(v) && !sending_data(v) && !v->aprs_tx)
			ui_draw_mic_meter(x, y + 1, width, loc - 2, ink, PRO_LINE, PRO_RX, PRO_COL(warn, RGB565(255, 185, 45), warn), PRO_TX);
		else
			pro_text(f, x, y, width, loc, tx ? dual_mode_word(p) : d->extra, 0, PRO_SOFT);
		y += loc;
		gfx_hline(x, y, width, PRO_LINE);
		y += big ? 3 : 1;
	}
	int row = full ? (h - y - 1) / 5 : big ? 20 : mono ? 8 : 9;
	sbuf_t b;
	sb_init(&b, value, sizeof value);
	if (!tx && d->src) {
		sb_u32(&b, d->src, 1);
		pro_pair(x, y, width, row, p->mode == RADIO_MODE_DMR ? "DMR ID" : "Radio ID", value, ink);
	} else {
		pro_freq(value, sizeof value, "", tx ? p->tx_hz : p->rx_hz);
		pro_pair(x, y, width, row, tx ? "TX MHz" : "RX MHz", value, ink);
	}
	y += row;
	if ((!tx || !d->on) && d->dst) {
		sb_init(&b, value, sizeof value);
		sb_u32(&b, d->dst, 1);
		if (p->target[0] && !strncmp(p->target, "TG ", 3)) {
			size_t n = strlen(value);
			if (!strncmp(p->target + 3, value, n) && p->target[3 + n] == ' ')
				sb_str(&b, p->target + 3 + n);
		}
		pro_pair(x, y, width, row, d->group ? "Talkgroup" : "Private", value, ink);
	} else {
		pro_pair(x, y, width, row, "Mode", dual_mode_word(p), ink);
	}
	y += row;
	if (!mono) {
		pro_pair(x, y, width, row, p->mode == RADIO_MODE_DMR ? "Slot / Color" : "Channel", p->detail[0] ? p->detail : p->name, ink);
		y += row;
	}
	if (!tx && d->signal < 0 && d->signal != INT16_MIN) {
		sb_init(&b, value, sizeof value);
		sb_i32(&b, d->signal);
		sb_str(&b, " dBm");
		int mw = width - 9 * f->w;
		pro_meter(x, y + row / 4, mw, row / 2, d->signal, accent);
		pro_text(f, x + mw, y, width - mw, row, value, 1, ink);
	} else
		pro_pair(x, y, width, row, tx ? "Power" : "Signal", tx ? ui_power_name(v->power, p->tx_hz) : "--", ink);
	y += row;
	sb_init(&b, value, sizeof value);
	sb_mmss(&b, tx ? v->tx_elapsed_ms / 1000u : d->seconds);
	pro_pair(x, y, width, row, "Call duration", value, ink);
}

static bool __attribute__((noinline)) pro_home(const radio_view_t *v, const ui_state_t *s)
{
	const ui_dual_t *d = &s->dual;
	if (s->large_text || s->entry || ui_theme != UI_THEME_DARK || v->state == RS_TX_DENIED ||
	    v->aprs_tx || d->sel >= 2)
		return false;
	bool tx = v->state == RS_TX;
	bool show = d->hold != 2 && (tx || (d->card && !d->dismissed && d->source_pane < 2));
	int w = gfx_width(), h = gfx_height();
	bool big = h >= 280 && w >= 220;
	if (gfx_bpp() == 1) {
		if (!show || w < 128 || h < 64 || s->toast)
			return false;
		gfx_clear(0);
		pro_card(v, s, tx);
		return true;
	}
	if (!big && (h < 120 || w < 160))
		return false;
	if (show && pro_full_card(s)) {
		gfx_clear(PRO_BG);
		pro_card(v, s, tx);
		return true;
	}
	if (d->classic) {
		if (!show || s->toast)
			return false;
		dual_classic(v, s);
		pro_card(v, s, tx);
		return true;
	}
	bool duty = d->duty && big;	// KE0TSE: Duty on a big screen (a small one draws it as 2.0)
	gfx_clear(duty ? DUTY_BG : PRO_BG);
#if CONFIG_FIELD_THEMES
	if (ui_field != NULL)
		ui_field_backdrop(0);
#endif
	int top = big ? 23 : 13, gap = big ? 5 : 2;
	// The panes keep the full height whatever shows at the bottom: the key lock, talk back, a toast and a banner draw
	// over the last heard list. Reserving room for them shrank the panes below their minimum, so Home went back to
	// the classic layout every time one appeared.
	bool banner = s->banner.kind != UI_BANNER_NONE;
	bool status = s->toast || banner || (s->hints && (s->locked || d->back_to != UI_DUAL_NONE));
	int ph = (h - top - (big ? 86 : 25) - 2 * gap) / 2;
	if (ph < (big ? 90 : 28))
		return false;
	int bars = pro_volume_height(s);
	// Do not paint pane text behind the opaque card. Leave room for
	// the status strip only when it clears the top of the card.
	if (show && pro_sharp(s)) {
		if (top <= (h - (big ? 218 : 106)) / 2 && bars < top)
			pro_strip(v, s, top - 1);
	} else {
		if (!status && bars >= top) {
			// Keep the pane fonts and use space from the history while the bars cover the strip.
			top = bars + 1;
		} else if (duty) {
			duty_strip(v, s, top - 1);
		} else {
			pro_strip(v, s, top - 1);
		}
		for (int i = 0; i < 2; i++) {
			if (duty)
				duty_pane(s, i, top + i * (ph + gap), ph, show, tx && i == d->sel);
			else
				pro_pane(s, i, top + i * (ph + gap), ph, show, tx && i == d->sel);
		}
		pro_history(s, top + 2 * (ph + gap), h - 1, show);
	}
	if (show)
		pro_card(v, s, tx);
	if (status)
		ui_draw_bottom(s, dual_hint(v, s));
	if (banner)
		ui_draw_banner(s);
	return true;
}

// One channel (dual watch off): the call heard or our own transmission on the same card (docs/spec/w2wfp.md 54). False: Home as it is.
// Typed digits, a toast, a banner, large text and a refused transmission keep their own screens
static bool pro_single(const radio_view_t *v, const ui_state_t *s)
{
	const ui_dual_t *d = &s->dual;
	bool tx = v->state == RS_TX;
	if (d->hold == 2 || !(tx || (d->card && !d->dismissed)) || s->entry || s->large_text || s->toast != NULL ||
	    s->banner.kind != UI_BANNER_NONE || v->state == RS_TX_DENIED || v->aprs_tx || v->hotspot || sending_data(v) ||
	    s->w2_home)
		return false;
	int w = gfx_width(), h = gfx_height();
	bool mono = gfx_bpp() == 1, big = h >= 280 && w >= 220;
	if (mono ? w < 128 || h < 64 : !big && (h < 119 || w < 158))
		return false;
	pro_themed = !mono && ui_theme != UI_THEME_DARK;
	gfx_clear(mono ? 0 : PRO_BG);
	if (!mono && !pro_full_card(s)) {
#if CONFIG_FIELD_THEMES
		if (ui_field != NULL)
			ui_field_backdrop(ui_layout.strip_h);
#endif
		ui_draw_top(v, s, NULL, NULL);
	}
	if (big && !pro_full_card(s)) {	// room for the zone over the card and the hint row under it
		const font_t *f = ui_layout.small;
		int y = ui_layout.strip_h, room = (ui_layout.hint_y - y - 218) / 2;
		pro_box(12, y + (room - f->h) / 2 - 2, w - 24, f->h + 4, 2, PRO_LINE, PRO_BAR);
		pro_text(f, 20, y, w - 40, room, v->vfo ? "VFO" : v->zone_name, 0, PRO_TEXT);
		if (tx)
			ui_draw_bottom(s, TR(CALL_HINT_RELEASE_PTT, "Release PTT to stop"));
		else if (v->ch.mode == RADIO_MODE_DMR)
			ui_draw_bottom(s, TR(HINT_PTT_REPLIES, "PTT replies"));
	}
	pro_card(v, s, tx);
	pro_themed = false;
	return true;
}
