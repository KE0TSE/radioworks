// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Microphone gain (mic_gain.h; docs/spec/radio-features.md 3.6)
#include "radio/mic_gain.h"
#include "radio/voice_audio.h"
#if CONFIG_DMR
#include "dmr/ambe/ambeVoice.h"
#endif
#if CONFIG_P25 && CONFIG_IMBE
#include "p25/p25Voice.h"
#endif
#if CONFIG_DSTAR
#include "dstar/radio_dstar.h"
#endif

static volatile uint8_t mic_step = MIC_GAIN_UNITY;
static volatile uint8_t mic_sens = MIC_SENS_MEDIUM;
// W2WFP (w2wfp.md 36.4): the gain of each mode (MIC_GAIN_MODE_*), MIC_GAIN_MODE_UNSET until one is set, and the mode
// the current gain was resolved for
static volatile uint8_t mode_step[MIC_GAIN_MODES] = { MIC_GAIN_MODE_UNSET, MIC_GAIN_MODE_UNSET, MIC_GAIN_MODE_UNSET,
						     MIC_GAIN_MODE_UNSET };
static volatile uint8_t live_mode;

// The step and the sensitivity to the board's gain or the voice paths' scaling. Sensitivity Medium sends the step as
// it always went, so a radio that never sets it behaves as before
// The step a mode uses: its own when it has one, else the radio's
static uint8_t step_of(uint8_t mode)
{
	uint8_t own = mode < MIC_GAIN_MODES ? mode_step[mode] : MIC_GAIN_MODE_UNSET;
	return own <= MIC_GAIN_STEPS ? own : mic_step;
}

// A radio_mode_t as an index: FM, DMR, NXDN and P25 have one each, anything else is DMR's (the mode a digital
// transmission without its own gain behaves as)
static uint8_t index_of(uint8_t radio_mode)
{
	const radio_mode_t m = (radio_mode_t)radio_mode;
	if (m == RADIO_MODE_FM) {
		return 0;
	}
	if (m == RADIO_MODE_NXDN) {
		return 2;
	}
	if (m == RADIO_MODE_P25 || m == RADIO_MODE_DSTAR) {
		return 3;	// D-STAR: P25's, the other software codec's
	}
	return 1;
}

static void apply(void)
{
	uint8_t step = step_of(live_mode);
	int db = mic_gain_offset_db(step) + mic_sens_db(mic_sens);
	bool hw = mic_gain_on_board();
	if (hw) {
		board.radio->mic_gain((int8_t)db);
	}
	// With the board's gain the samples stay as they are: scaling them too would count the step twice
#if CONFIG_DMR
	if (hw) {
		ambeVoiceSetMicGain((uint8_t)MIC_GAIN_UNITY);
	} else if (mic_sens == MIC_SENS_MEDIUM) {
		ambeVoiceSetMicGain(step);
	} else {
		ambeVoiceSetMicGainDb((int8_t)db);
	}
#endif
#if CONFIG_P25 && CONFIG_IMBE
	if (hw) {
		p25VoiceSetMicGain((uint8_t)MIC_GAIN_UNITY);
	} else if (mic_sens == MIC_SENS_MEDIUM) {
		p25VoiceSetMicGain(step);
	} else {
		p25VoiceSetMicGainDb((int8_t)db);
	}
#endif
#if CONFIG_DSTAR
	radio_dstar_set_mic_gain_db((int8_t)(hw ? 0 : db));
#endif
}

void radio_set_mic_gain(uint8_t step)
{
	if (step > MIC_GAIN_STEPS) {
		step = MIC_GAIN_STEPS;
	}
	mic_step = step;
	apply();
}

void radio_set_mic_sens(uint8_t sens)
{
	mic_sens = sens <= MIC_SENS_HIGH ? sens : MIC_SENS_MEDIUM;
	apply();
}

uint8_t radio_mic_sens(void)
{
	return mic_sens;
}

uint8_t radio_mic_gain(void)
{
	return mic_step;
}

void radio_set_mic_gain_for(uint8_t mode, uint8_t step)
{
	if (mode >= MIC_GAIN_MODES) {
		return;
	}
	mode_step[mode] = step <= MIC_GAIN_STEPS ? step : MIC_GAIN_MODE_UNSET;
	if (mode == live_mode) {
		apply();
	}
}

uint8_t radio_mic_gain_for(uint8_t mode)
{
	return step_of(mode);
}

void radio_mic_gain_use(uint8_t radio_mode)
{
	const uint8_t mode = index_of(radio_mode);
	if (mode == live_mode) {
		return;	// the gain in force is this mode's already: no work at every keying of the same mode
	}
	live_mode = mode;
	apply();
}

uint8_t radio_mic_gain_mode(void)
{
	return live_mode;
}
