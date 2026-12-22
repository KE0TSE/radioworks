<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 Joseph Bay (KE0TSE) -->

# NOAA weather alerts

The radio listens for the NOAA Weather Radio warning alarm tone on the seven weather channels and puts an alert on
the screen when it hears one. The weather frequencies never transmit. Build switch `CONFIG_NOAA_ALERT` (on with FM).

**Built:** the channel table (1), the 1050 Hz detector (2), its feed from the FM receive audio on a weather channel
(3), the transmit refusal (4) and the alert on the screen (5). **Not yet:** a weather standby that keeps the speaker
muted until an alert, SAME header decoding (which counties, which event), and codeplug settings for any of it (6).
The detector's thresholds come from simulated audio; they still need checking against recorded off-air audio.

## 1. The weather channels

| Channel | MHz |
|---|---|
| WX1 | 162.550 |
| WX2 | 162.400 |
| WX3 | 162.475 |
| WX4 | 162.425 |
| WX5 | 162.450 |
| WX6 | 162.500 |
| WX7 | 162.525 |

`core/noaa/noaa_channels.h`: `noaa_channel_hz(1..7)` and `noaa_is_channel_hz(hz)`, an exact match on the receive
frequency. A channel is a weather channel by its frequency alone, whatever its name or settings.

## 2. The alarm tone and the detector

NOAA stations send a 1050 Hz tone for 8 to 10 s ahead of a warning (after the SAME header bursts). The detector
(`core/noaa/noaa_tone.h`, header-only, MIT) runs a Goertzel resonator over 80 ms windows of 8 kHz audio (640 samples,
1050 Hz exactly 84 cycles):

- a window is a hit when the audio is loud enough and at least 3/8 of its energy is at 1050 Hz;
- 38 hits in a row (about 3 s) are one alert; the tone held on gives no more;
- one miss starts the count over, so voice, the EAS 853/960 Hz two-tone, nearby tones, noise and a tone broken up by
  fading give nothing.

`tests/host/noaaToneTest.c` checks the channel table, a clean tone, one alert per tone, a second alert after a gap,
a tone under noise, the near frequencies, silence, noise, a weak tone, a 2 s tone, a broken tone and a full-scale one.

## 3. Where the audio comes from

The same receive audio copy that feeds the MDC-1200 decoder and the pagers (`core/radio/fm_audio.c`, the board's
`afsk` receive path, 8 kHz). The radio task (`w2_fm_audio_tick` in `radio_sm.c`) asks for it whenever the radio
listens in FM on a weather channel, a scan's stop included, and not while transmitting, in a hotspot, on AM or
broadcast receive, or while APRS has the path. `fm_audio_noaa(true)` turns the detector on; changing channel, a new
start of the path, or leaving the weather channel resets it. Each alert adds one to `radio_view_t.wx_alerts` and sets
`wx_alert_ms` (the time, `| 1` so never 0).

A board with no receive audio copy (`board.afsk->rx_start` NULL) gets no alerts; on the DM-32UV the copy is there.
A path running at another rate than 8 kHz is not fed to the detector.

## 4. No transmit

PTT on a channel whose receive or transmit frequency is a weather frequency is refused as receive-only
(`TXDENY_RX_ONLY`), even when the codeplug lets the channel transmit. They are NOAA's transmitters, never ours.

## 5. The alert

On a new `wx_alerts` count the UI (`core/ui/ui_app.c`) shows a banner, "NOAA weather alert" / "Alert tone on
<channel>", that stays until a key is pressed, wakes the screen and backlight, and vibrates the emergency pattern
where the radio has a vibrator. The station's own tone and announcement are already in the speaker: the radio was
receiving them.

`radioCoreTest` (`test_noaa_alert`) feeds a fake receive path on the codeplug's 162.550 MHz channel: no audio
routed on a non-weather channel, nothing from a 1000 Hz tone, one alert after about 3 s of 1050 Hz and no more while
it lasts, PTT refused, a second alert for a second tone, and the path stopped on leaving the channel.

## 6. Later

- Weather standby: stay on a weather channel with the speaker muted until the tone, then open it at a set volume.
- SAME (Specific Area Message Encoding) decoding: the 520.83 baud AFSK header before the tone, to name the event and
  filter by county codes.
- Codeplug or Settings options: on/off, the standby channel, the alert volume.
