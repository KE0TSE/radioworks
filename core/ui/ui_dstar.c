// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 lyra XE1POC (changes)
// Settings > D-STAR > Last heard: the last caller's text and position, kept after the call, and how far it is (from
// DM32-nxdn-p25; KE0TSE radioworks: reached from Settings, its services in ui_svc_storage.c)
#include "config.h"
#if CONFIG_DSTAR
#include <string.h>
#include "ui_nav.h"
#include "ui_svc.h"

enum { DS_FROM, DS_MESSAGE, DS_MESSAGE_AGE, DS_RX_LAT, DS_RX_LON, DS_POSITION_AGE,
       DS_OWN_SOURCE, DS_OWN_LAT, DS_OWN_LON, DS_DISTANCE, DS_COUNT };

static ui_dstar_received_t received;
static uint16_t message_first, message_max;

static uint16_t received_count(void)
{
	// One snapshot for all rows in this drawing pass: a new caller cannot mix with the old coordinates.
	ui_svc_dstar_received(&received);
	return DS_COUNT;
}

static void received_item(uint16_t row, ui_item_t *it)
{
	static const tr_id_t names[] = {
		TRN(DSTAR_RX_FROM, "Station"), TRN(WORD_MESSAGE, "Message"), TRN(DSTAR_RX_TEXT_AGE, "Text age"),
		TRN(DSTAR_RX_LAT, "RX latitude"), TRN(DSTAR_RX_LON, "RX longitude"),
		TRN(DSTAR_RX_POSITION_AGE, "Position age"), TRN(DSTAR_RX_OWN_SOURCE, "My source"),
		TRN(DSTAR_RX_OWN_LAT, "My latitude"), TRN(DSTAR_RX_OWN_LON, "My longitude"),
		TRN(DSTAR_RX_DISTANCE, "Distance")
	};
	if (row >= DS_COUNT)
		return;
	str_copy(it->label, sizeof it->label, tr(names[row]));
	sbuf_t b;
	sb_init(&b, it->value, sizeof it->value);
	bool available = true;
	switch (row) {
	case DS_FROM:
		available = received.rx.source[0] != '\0';
		if (available) sb_str(&b, received.rx.source);
		break;
	case DS_MESSAGE:
		available = received.rx.has_message;
		if (available) sb_str(&b, received.rx.message);
		break;
	case DS_MESSAGE_AGE:
		available = received.rx.has_message;
		if (available) sb_age_long(&b, received.now_ms - received.rx.message_ms);
		break;
	case DS_RX_LAT: case DS_RX_LON:
		available = received.rx.has_position;
		if (available) sb_degrees(&b, row == DS_RX_LAT ? received.rx.lat_e7 : received.rx.lon_e7);
		break;
	case DS_POSITION_AGE:
		available = received.rx.has_position;
		if (available) sb_age_long(&b, received.now_ms - received.rx.position_ms);
		break;
	case DS_OWN_SOURCE:
		switch (received.own_source) {
		case UI_DSTAR_POS_GPS: sb_str(&b, tr(TRX(WORD_GPS, "GPS"))); break;
		case UI_DSTAR_POS_HOST: sb_str(&b, TR(POS_VALUE_COMPUTER, "Computer")); break;
		case UI_DSTAR_POS_FIXED: sb_str(&b, TR(POS_VALUE_FIXED, "Fixed")); break;
		default: sb_str(&b, TR(APRS_BODY_NO_POSITION, "No position")); break;
		}
		break;
	case DS_OWN_LAT: case DS_OWN_LON:
		available = received.own_source != UI_DSTAR_POS_NONE;
		if (available) sb_degrees(&b, row == DS_OWN_LAT ? received.own_lat_e7 : received.own_lon_e7);
		break;
	case DS_DISTANCE:
		available = received.distance_valid;
		if (available) {
			uint32_t m = received.distance_m;
			if (m < 1000u) {
				sb_u32(&b, m, 1);
				sb_str(&b, " m");
			} else {
				uint32_t tenths = (m + 50u) / 100u;
				sb_u32(&b, tenths / 10u, 1);
				sb_chr(&b, '.');
				sb_u32(&b, tenths % 10u, 1);
				sb_str(&b, " km");
			}
		}
		break;
	default: break;
	}
	if (!available)
		sb_str(&b, "--");
}

static void received_select(uint16_t row, bool hold)
{
	(void)hold;
	if (row == DS_MESSAGE && received.rx.has_message)
		ui_push(SCR_DSTAR_MESSAGE, 0);
}

const ui_scr_def_t ui_dstar_received_screen = {
	.name = "dstar-rx", .flags = SF_LIST | SF_FIELD, .prefix = TRN(DSTAR_RX_TITLE, "D-STAR RX"),
	.hint = TRN(DSTAR_RX_HINT, "OK text  Back"), .count = received_count,
	.item = received_item, .select = received_select,
};

static void message_draw(void)
{
	message_max = (uint16_t)ui_draw_text_page(ui_view(), &ui_st, received.rx.source,
		received.rx.has_message ? received.rx.message : TR(DSTAR_RX_NO_TEXT, "No received text"),
		&message_first, false);
}

static bool message_key(const input_event_t *ev)
{
	int step = 0;
	if (ev->action == ACT_ENC_STEP && ev->gesture != GESTURE_UP) {
		step = ev->value;
	} else if (ev->gesture == GESTURE_PRESS || ev->gesture == GESTURE_LONG || ev->gesture == GESTURE_REPEAT) {
		if (ev->action == ACT_NAV_UP) step = -1;
		if (ev->action == ACT_NAV_DOWN) step = 1;
	}
	if (step == 0)
		return false;
	int next = (int)message_first + step;
	message_first = (uint16_t)(next < 0 ? 0 : next > message_max ? message_max : next);
	ui_dirty();
	return true;
}

static void message_enter(void)
{
	// Keep the sender and full text stable while this detail page is open.
	ui_svc_dstar_received(&received);
	message_first = message_max = 0;
}

const ui_scr_def_t ui_dstar_message_screen = {
	.name = "dstar-message", .flags = 0, .draw = message_draw,
	.key = message_key, .enter = message_enter,
};
#endif
