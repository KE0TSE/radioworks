// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Joseph Bay (KE0TSE)
// Original: MM ComTech firmware, https://github.com/KE0TSE/radioworks
// The tactical themes (docs/spec/w2wfp.md 53): sets of colors, four of them with camouflage, drawn as cut-corner
// panels. Included by ui_w2_styles.c. The idea is from Capsule+ by W5ADH; the drawing, the layouts and the
// colors here are our own

// Contrast (tests/host/fieldThemeTest.c): the ink, soft, accent, call and warning colors on the panel and on the
// camouflage in it, and the background color as text on the accent, call and transmit bars
//   bg, panel, bar, line, accent, ink, soft, rx, tx, warn, camouflage on the screen (2), in a panel (2), camouflage?
#define F(r, g, b) RGB565(r, g, b)
static const ui_field_t field_themes[UI_FIELD_COUNT - 1] = {
	[UI_FIELD_NIGHT_VISION - 1] = { F(0, 10, 3), F(3, 26, 9), F(8, 46, 17), F(30, 100, 44), F(120, 255, 120),
		F(214, 255, 210), F(96, 190, 104), F(236, 255, 120), F(255, 150, 110), F(255, 220, 90),
		F(0, 18, 6), F(0, 18, 6), 0, 0, false },
	[UI_FIELD_RED_LIGHT - 1] = { F(8, 0, 0), F(30, 4, 4), F(54, 8, 8), F(124, 24, 20), F(255, 104, 88),
		F(255, 206, 196), F(214, 104, 92), F(255, 196, 84), F(255, 240, 236), F(255, 150, 64),
		F(18, 2, 2), F(18, 2, 2), 0, 0, false },
	[UI_FIELD_OLIVE - 1] = { F(24, 30, 14), F(42, 50, 24), F(64, 74, 38), F(116, 126, 76), F(226, 206, 140),
		F(246, 242, 222), F(196, 194, 152), F(166, 255, 132), F(255, 160, 132), F(255, 196, 92),
		F(30, 37, 17), F(30, 37, 17), 0, 0, false },
	[UI_FIELD_COYOTE - 1] = { F(20, 15, 10), F(46, 36, 25), F(72, 57, 40), F(134, 110, 80), F(232, 192, 134),
		F(250, 240, 222), F(204, 182, 150), F(150, 240, 150), F(255, 158, 130), F(255, 190, 80),
		F(28, 21, 14), F(28, 21, 14), 0, 0, false },
	[UI_FIELD_WOODLAND - 1] = { F(32, 40, 20), F(26, 32, 16), F(58, 66, 34), F(122, 124, 80), F(255, 186, 92),
		F(248, 244, 226), F(198, 194, 158), F(168, 255, 136), F(255, 160, 132), F(255, 214, 96),
		F(88, 90, 50), F(74, 50, 28), F(38, 42, 20), F(46, 32, 18), true },
	[UI_FIELD_DESERT - 1] = { F(214, 190, 144), F(226, 206, 164), F(196, 168, 118), F(120, 94, 58), F(108, 34, 2),
		F(28, 18, 6), F(76, 56, 28), F(10, 74, 28), F(124, 4, 8), F(104, 48, 0),
		F(182, 146, 98), F(232, 216, 180), F(214, 192, 148), F(234, 217, 180), true },
	[UI_FIELD_ARCTIC - 1] = { F(214, 222, 228), F(234, 239, 243), F(188, 200, 210), F(96, 112, 126), F(16, 76, 132),
		F(10, 18, 28), F(58, 72, 86), F(0, 90, 44), F(156, 6, 18), F(134, 66, 0),
		F(156, 170, 182), F(244, 247, 249), F(220, 227, 233), F(245, 248, 250), true },
	[UI_FIELD_BLACKOUT - 1] = { F(12, 13, 15), F(20, 22, 25), F(44, 48, 53), F(98, 104, 112), F(120, 200, 255),
		F(244, 247, 250), F(170, 178, 186), F(110, 240, 160), F(255, 128, 124), F(255, 196, 84),
		F(36, 39, 43), F(58, 62, 68), F(25, 28, 31), F(31, 34, 38), true },
	// Easy read: the strongest contrast there is, one highlight color, no pattern
	[UI_FIELD_EASY_DARK - 1] = { F(0, 0, 0), F(0, 0, 0), F(48, 48, 48), F(170, 170, 170), F(255, 224, 0),
		F(255, 255, 255), F(232, 232, 232), F(96, 255, 128), F(255, 140, 136), F(255, 176, 48),
		F(0, 0, 0), F(0, 0, 0), 0, 0, false, true },
	[UI_FIELD_EASY_LIGHT - 1] = { F(255, 255, 255), F(255, 255, 255), F(214, 214, 214), F(104, 104, 104), F(0, 40, 144),
		F(0, 0, 0), F(32, 32, 32), F(0, 80, 24), F(152, 0, 0), F(112, 48, 0),
		F(255, 255, 255), F(255, 255, 255), 0, 0, false, true },
	[UI_FIELD_EASY_YELLOW - 1] = { F(0, 0, 0), F(0, 0, 0), F(56, 48, 0), F(176, 152, 0), F(255, 255, 255),
		F(255, 232, 0), F(255, 232, 0), F(96, 255, 128), F(255, 140, 136), F(255, 176, 48),
		F(0, 0, 0), F(0, 0, 0), 0, 0, false, true },
};
#undef F

const ui_field_t *ui_field;
static w2_pal_t field_pal, field_band;	// what the display styles' shared pieces take: the screen's, the header band's

void ui_field_set(uint8_t theme)
{
	if (!CONFIG_UI_COLOR || gfx_bpp() == 1 || gfx_height() < UI_TALL_PX || theme >= UI_FIELD_COUNT)
		theme = UI_FIELD_OFF;
	ui_field = theme == UI_FIELD_OFF ? NULL : &field_themes[theme - 1];
	if (ui_field != NULL) {
		const ui_field_t *t = ui_field;
		field_pal = (w2_pal_t){ t->bg, t->ink, t->soft, t->accent, t->rx, t->bg, t->tx, t->bg, t->tx, t->bg,
			t->warn, t->bg };
		field_band = field_pal;
		field_band.bg = t->bar;
	}
	ui_theme_set(ui_theme_get());
}

// Every color of the theme gets its place in a 16-color screen's palette before the text's soft edges can take it
void ui_field_colors(ui_colors_t *c)
{
	const ui_field_t *t = ui_field;
	c->bg = c->focus_fg = c->pill_fg = c->pill_dark_fg = c->strip_warn = t->bg;
	c->fg = c->idle_fg = t->ink;
	c->dim = t->soft;
	c->line = t->line;
	c->idle = c->hint_bg = t->bar;
	c->tx = t->tx;
	c->rx = t->rx;
	c->warn = t->warn;
	c->focus = c->chnum = c->strip_bg = c->priv = t->accent;
}

static unsigned field_hash(int x, int y)
{
	uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return (h >> 16) & 0xFFu;
}

// Which of the three camouflage colors a block of the screen has: clumps from a coarse grid, their edges from a fine one
static int field_tone(int x, int y)
{
	unsigned v = field_hash((x + (y & 1)) / 4, y / 3) * 5u + field_hash(x / 2 + 91, y + 17) * 3u;	// 0..2040
	return v < 700u ? 1 : v > 1360u ? 2 : 0;
}

#define FIELD_BLOCK_W	8
#define FIELD_BLOCK_H	6

// The camouflage over a rectangle filled with its base color: blocks fixed to the screen, so panels and the screen
// behind them share one pattern
static void field_camo(int x, int y, int w, int h, color_t one, color_t two)
{
	int x1 = x + w, y1 = y + h;
	for (int by = y / FIELD_BLOCK_H; by * FIELD_BLOCK_H < y1; by++) {
		int top = by * FIELD_BLOCK_H, end = top + FIELD_BLOCK_H;
		if (top < y)
			top = y;
		if (end > y1)
			end = y1;
		int start = x / FIELD_BLOCK_W, tone = field_tone(start, by);
		for (int bx = start + 1;; bx++) {
			bool last = bx * FIELD_BLOCK_W >= x1;
			int next = last ? -1 : field_tone(bx, by);
			if (next == tone)
				continue;
			int l = start * FIELD_BLOCK_W, r = last ? x1 : bx * FIELD_BLOCK_W;
			if (l < x)
				l = x;
			if (tone != 0)
				gfx_fill(l, top, r - l, end - top, tone == 1 ? one : two);
			if (last)
				break;
			start = bx;
			tone = next;
		}
	}
}

void ui_field_backdrop(int y)
{
	const ui_field_t *t = ui_field;
	if (t->easy) {
		gfx_fill(0, y, gfx_width(), gfx_height() - y, t->bg);
		return;
	}
	if (t->camo) {
		field_camo(0, y, gfx_width(), gfx_height() - y, t->camo1, t->camo2);
		return;
	}
	// Plain themes: a fine grid, as on a plotting board
	for (int gy = y; gy < gfx_height(); gy += 16)
		gfx_hline(0, gy, gfx_width(), t->camo1);
	for (int gx = 6; gx < gfx_width(); gx += 16)
		gfx_vline(gx, y, gfx_height() - y, t->camo1);
}

// A cut-corner shape: the top right and bottom left corners cut by cut pixels, the other two by a third of it, with a
// line n pixels wide round it
static void field_shape(int x, int y, int w, int h, int cut, int n, color_t edge, color_t fill)
{
	int small = cut / 3;
	for (int i = 0; i < h; i++) {
		int up = i, down = h - 1 - i;
		int l = up < small ? small - up : 0, r = up < cut ? cut - up : 0;
		if (down < cut && cut - down > l)
			l = cut - down;
		if (down < small && small - down > r)
			r = small - down;
		if (up < n || down < n) {
			gfx_hline(x + l, y + i, w - l - r, edge);
			continue;
		}
		int in = l + r ? n + 1 : n;
		gfx_hline(x + l, y + i, in, edge);
		gfx_hline(x + l + in, y + i, w - l - r - 2 * in, fill);
		gfx_hline(x + w - r - in, y + i, in, edge);
	}
}

void ui_field_tile(int x, int y, int w, int h, int cut, color_t edge, color_t fill)
{
	field_shape(x, y, w, h, cut, 1, edge, fill);
}

// A panel with the camouflage quietly in it. active: the one in use, a line twice as wide and a bracket in its corner
void ui_field_panel(int x, int y, int w, int h, int cut, color_t edge, bool active)
{
	const ui_field_t *t = ui_field;
	int n = active ? 2 : 1;
	field_shape(x, y, w, h, cut, n, edge, t->panel);
	if (t->camo) {
		field_camo(x + n, y + cut, w - 2 * n, h - 2 * cut, t->panel1, t->panel2);
		if (h > 4 * cut) {	// the cut ends keep clear of their corners
			field_camo(x + cut + n, y + n, w - 2 * cut - 2 * n, cut - n, t->panel1, t->panel2);
			field_camo(x + cut + n, y + h - cut, w - 2 * cut - 2 * n, cut - n, t->panel1, t->panel2);
		}
	}
	if (active)
		gfx_fill(x + cut / 3 + 4, y + 4, 12, 2, edge);
}

// A tick ruler: every fifth tick longer
static void field_ruler(int x, int y, int w, color_t c)
{
	gfx_hline(x, y, w, c);
	for (int i = 0; i * 7 < w; i++)
		gfx_vline(x + i * 7, y, i % 5 == 0 ? 6 : 3, c);
}

// The round meter: 15 segments over three quarters of a circle, lit of them on; text (up to two lines) in the middle
void ui_field_dial(int cx, int cy, int radius, int lit, color_t on, const char *big, const char *under)
{
	// 256 * cos and sin of 15 steps over 270 degrees: from the lower left over the top to the lower right
	static const int16_t dir[15][2] = { { -181, 181 }, { -231, 111 }, { -254, 29 }, { -250, -57 }, { -217, -136 }, { -160, -200 }, { -85, -242 }, {
		0, -256 }, { 85, -242 }, { 160, -200 }, { 217, -136 }, { 250, -57 }, { 254, 29 }, { 231, 111 }, { 181, 181 } };
	const ui_field_t *t = ui_field;
	for (int i = 0; i < 15; i++)
		for (int k = 0; k < 3; k++) {
			int r = radius - 2 * k;
			gfx_fill(cx + dir[i][0] * r / 256 - 1, cy + dir[i][1] * r / 256 - 1, 3, 3, i < lit ? on : t->line);
		}
	const font_t *f = ui_layout.small, *g = ui_layout.tiny;
	if (gfx_text_width(f, big) > 2 * radius - 14)
		f = g;
	gfx_text(f, cx - gfx_text_width(f, big) / 2, cy - f->h / 2 - 2, big, t->ink);
	if (under != NULL)
		gfx_text(g, cx - gfx_text_width(g, under) / 2, cy + radius - g->h + 1, under, t->soft);
}

// Signal (dBm; 0 none) as segments of the dial and an S-meter's words
int ui_field_signal(int dbm, char *out, size_t len)
{
	sbuf_t b;
	sb_init(&b, out, len);
	if (dbm >= 0 || dbm == INT16_MIN) {
		sb_str(&b, "--");
		return 0;
	}
	int s = (dbm + 147) / 6;	// S9 is -93 dBm above 30 MHz, 6 dB a unit
	if (s > 9) {
		sb_str(&b, "S9+");
	} else {
		sb_chr(&b, 'S');
		sb_u32(&b, s < 0 ? 0u : (uint32_t)s, 1);
	}
	int lit = (dbm + 130) / 5;
	return lit < 1 ? 1 : lit > 15 ? 15 : lit;
}

// Text in the largest of the fonts from first down that shows it whole in w, on first's middle line
static void field_text(const font_t *first, int x, int y, int w, const char *s, color_t c)
{
	const ui_layout_t *L = &ui_layout;
	const font_t *order[] = { L->large, L->medium, L->small };
	const font_t *f = L->small;
	static char fit[40];	// the UI task's alone: its stack has no room to spare
	for (unsigned k = first == L->large ? 0u : first == L->medium ? 1u : 2u; k < 3; k++) {
		if (gfx_text_width(order[k], s) <= w) {
			f = order[k];
			break;
		}
	}
	gfx_text_fit(f, s, w, fit, sizeof fit);
	gfx_text(f, x, y + (first->h - f->h) / 2, fit, c);
}

static void field_right(const font_t *f, int right, int y, const char *s, color_t c)
{
	gfx_text(f, right - gfx_text_width(f, s), y, s, c);
}

static void field_mhz(char *out, size_t len, uint32_t hz)
{
	sbuf_t b;
	sb_init(&b, out, len);
	sb_u32(&b, hz / 1000000u, 1);
	sb_chr(&b, '.');
	sb_u32(&b, hz / 100u % 10000u, 4);
	if (hz % 100u)
		sb_u32(&b, hz % 100u / 10u, 1);
}

// Home for one channel: the header band, the zone, the main panel (the channel and what it listens to; the caller while
// a call runs; whom we talk to while transmitting) and the last call panel
static void __attribute__((noinline)) field_home(const radio_view_t *v, const ui_state_t *s, const char *emer_who)
{
	const ui_field_t *t = ui_field;
	const ui_layout_t *L = &ui_layout;
	const font_t *sm = L->small;
	static ui_w2_facts_t f;		// static: as the buffers, off the UI task's stack
	static char buf[40];
	sbuf_t b;
	int w = gfx_width(), h = gfx_height();
	ui_w2_facts(v, s, &f);
	gfx_clear(t->bg);
	ui_field_backdrop(L->strip_h);
	(void)ui_draw_top(v, s, NULL, NULL);

	// The zone and the channel's place in it, on a band of their own
	int y = L->strip_h + 3, row = sm->h + 2;
	gfx_fill(0, y, w, row, t->bar);
	gfx_fill(0, y, 4, row, t->accent);
	sb_init(&b, buf, sizeof buf);
	sb_str(&b, "CH ");
	sb_u32(&b, v->zone_pos + 1u, 2);
	int cw = gfx_text_width(sm, buf) + 8;
	field_right(sm, w - 5, y + 1, buf, t->accent);
	field_text(sm, 9, y + 1, w - cw - 12, v->zone_name, t->ink);
	y += row + 4;

	int last_h = sm->h + 2 + L->medium->h + 2 * sm->h + 14, main_h = h - y - last_h - 4;
	bool emer = emer_who != NULL || (f.rx && f.emergency), call = f.rx || f.tx || emer;
	color_t live = emer || f.tx ? t->tx : f.rx ? t->rx : f.scan ? t->warn : t->accent;
	ui_field_panel(0, y, w, main_h, 14, live, true);
	int x = 10, in = w - 2 * x - 4, ty = y + 9;

	// What is happening, in a filled tag; the mode and the power boxed on its right
	const char *word = emer ? TR(EMERG_STATE_EMERGENCY, "EMERGENCY") : f.tx ? f.waiting ? TR(CALL_STATE_WAITING, "WAITING") :
		field_word(FIELD_TRANSMIT) : f.rx ? field_word(FIELD_INCOMING) :
		f.scan ? TR(TOP_CHIP_SCAN, "SCAN") : field_word(FIELD_STANDBY);
	int tag = gfx_text_width(sm, word) + 12;
	if (call || f.scan) {
		gfx_fill(x, ty, tag, sm->h + 2, live);
		gfx_text(sm, x + 6, ty + 1, word, t->bg);
	} else {
		gfx_rect(x, ty, tag, sm->h + 2, t->line);
		gfx_text(sm, x + 6, ty + 1, word, t->soft);
	}
	int rx = w - 18 - gfx_text_width(sm, f.power) - 6;
	boxed(sm, rx, ty, f.power, t->ink);
	field_right(sm, rx - 6, ty + 1, f.proto, t->accent);
	ty += sm->h + 8;
	field_ruler(x, ty, in, t->line);
	ty += 10;

	// The large line, then what goes with it; the round meter in the lower right corner
	// The directory's callsign where the call's own name is only an ID (52)
	bool known = f.rx && s->last_call.who[0] && s->now_ms - s->last_call.ms < 2000u;
	const char *head = emer_who != NULL ? emer_who : f.rx ? known ? s->last_call.who : f.who : f.tx && f.target[0] && !s->w2_home ? f.target :
		ui_title(v);
	int radius = 28, cx = w - radius - 9, cy = y + main_h - radius - 8, side = cx - radius - x - 5;
	field_text(L->large, x, ty, in, head, call ? live : t->ink);
	ty += L->large->h + 3;
	int first = ty + sm->h <= cy - radius ? in : side;	// above the meter: the whole width
	if (f.scan && !call && f.scan_name != NULL) {
		field_text(sm, x, ty, first, f.scan_name, t->soft);
	} else if (f.note != NULL && emer_who == NULL) {
		field_text(sm, x, ty, first, f.note, f.note_warn ? t->warn : t->soft);
	} else if (f.rx && emer_who == NULL) {
		// The rest of the caller's directory record (surname, city) while they talk (52)
		if (known && s->last_call.more[0])
			field_text(sm, x, ty, first, s->last_call.more, t->ink);
	} else if (!f.tx && emer_who == NULL && !s->w2_home) {
		field_text(sm, x, ty, first, f.info_r, t->accent);
	}
	ty += sm->h + 2;
	if (f.rx && f.target[0] && !s->w2_home && emer_who == NULL)
		field_text(sm, x, ty, side, f.target, t->accent);
	else if (f.tx || (f.rx && emer_who == NULL) || emer_who != NULL)
		field_text(sm, x, ty, side, ui_title(v), t->soft);
	else if (!s->w2_home)
		field_text(sm, x, ty, side, f.info_l, t->soft);
	// The foot: the frequency, or the microphone's level while we transmit digital voice
	int fy = y + main_h - sm->h - 9;
	if (f.tx && ui_tx_bar_shown(v)) {
		ui_draw_mic_meter(x, fy, side, sm->h - 2, t->ink, t->line, t->rx, t->warn, t->tx);
	} else if (fy > ty + sm->h) {
		field_mhz(buf, sizeof buf, f.tx ? v->ch.tx_hz : v->ch.rx_hz);
		gfx_hline(x, fy - 4, side, t->line);
		field_text(sm, x, fy, side, buf, t->ink);
	}
	if (f.tx) {	// the time out timer runs down
		unsigned used = v->tx_elapsed_ms / 1000u, left = v->tot_s > used ? v->tot_s - used : 0u;
		sb_init(&b, buf, sizeof buf);
		sb_mmss(&b, used);
		ui_field_dial(cx, cy, radius, v->tot_s ? (int)(15u * left / v->tot_s) : 15, t->tx, buf, "TX");
	} else {
		int lit = ui_field_signal(f.rx || v->state == RS_RX ? v->rssi_dbm : 0, buf, sizeof buf);
		ui_field_dial(cx, cy, radius, lit, t->rx, buf, field_word(FIELD_SIGNAL));
	}
	y += main_h + 4;

	// The last call (52), its bar the panel's head
	ui_field_panel(0, y, w, last_h, 10, t->line, false);
	const ui_last_call_look_t look = { t->bar, t->accent, t->ink, t->soft, true, s->w2_home };
	if (ui_draw_last_call(s, y, last_h - 2, &look) == 0) {
		gfx_fill(0, y, w, sm->h + 2, t->bar);
		gfx_text(sm, 4, y + 1, TR(HOME_LABEL_LAST_CALL, "LAST CALL"), t->accent);
		text_center(sm, y + (last_h + sm->h) / 2 - 2, TR(EMPTY_NO_CALLS_HEARD, "No calls heard yet"), w - 16, t->soft);
	}
	style_toast(s, &field_pal, false);
}
