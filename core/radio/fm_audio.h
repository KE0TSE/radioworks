// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The FM receiver's audio for the pager's tone decoder and the MDC-1200 decoder (docs/spec/paging.md 2.2,
// docs/spec/mdc1200.md 6): on a channel that has one, the board's FM receive audio path (the HR_C7000's copy on the
// DM-32, hal_afsk.h) is started by the radio task and drained here, and each block goes to whichever decoders are on.
// One drain serves both, so a channel that pages and carries MDC costs one audio path, not two.
#ifndef CORE_RADIO_FM_AUDIO_H
#define CORE_RADIO_FM_AUDIO_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "mdc/mdc1200.h"
#include "noaa/noaa_same.h"

// The channel wants the FM audio (it is FM, with a pager or MDC receive in force). Takes effect on the next service,
// which starts or stops the board's path
void fm_audio_want(bool on);
bool fm_audio_active(void);
// KE0TSE (docs/spec/noaa-alert.md 3): the NOAA 1050 Hz detector on this audio, on a weather channel; true once per
// alert tone heard. CONFIG_NOAA_ALERT builds only (no-ops otherwise)
void fm_audio_noaa(bool on);
bool fm_audio_take_noaa(void);
// KE0TSE weather check (noaa-alert.md 9): the 1050 Hz detector's run of 80 ms windows with the tone, now
uint16_t fm_audio_noaa_run(void);
// KE0TSE (noaa-alert.md 7): a SAME header read since the last call (NOAA_SAME_HEADER, *out filled), an end of message
// (NOAA_SAME_EOM), or NOAA_SAME_NONE
uint8_t fm_audio_take_same(noaa_same_header_t *out);
// The radio task, every poll: start or stop the path, drain what it has and feed the decoders
void fm_audio_service(uint32_t now_ms);
// A burst the MDC decoder has just read: true once, and it is cleared. CONFIG_MDC builds only
bool fm_audio_take_mdc(mdc_frame_t *f);
// Counters for the debug link: blocks read, starts the board refused
void fm_audio_stats(uint32_t *blocks, uint32_t *refusals);

#endif
