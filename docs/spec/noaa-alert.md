<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 Joseph Bay (KE0TSE) -->

# NOAA weather alerts

The radio listens for the NOAA Weather Radio warning alarm tone on the seven weather channels and puts an alert on
the screen when it hears one. The weather frequencies never transmit. Build switch `CONFIG_NOAA_ALERT` (on with FM).

**Built:** the channel table (1), the 1050 Hz detector (2), its feed from the FM receive audio on a weather channel
(3), the transmit refusal (4), the alert on the screen (5), SAME header decoding (7) and Settings > Talk & listen >
Weather alerts with weather standby (8). **Not yet:** a county filter and a set alert volume (6). The detectors'
thresholds and timing come from simulated audio; they still need checking against off-air audio.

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

- A county filter: alert only for the SAME location codes the user picks.
- The alert at a set volume in standby, whatever the volume knob says.
- A standby that scans the seven channels for the strongest station.

## 7. SAME headers

NOAA stations send a Specific Area Message Encoding header three times before an alert, about a second apart, and
"NNNN" three times after it. `core/noaa/noaa_same.c` (MIT) reads them from the same audio as the tone detector:

- two quadrature correlators, 2083.3 Hz (a 1) and 1562.5 Hz (a 0), over one bit (15 samples), fixed point;
- a bit clock at 520.83 baud pulled toward the middle of each bit by the decision's transitions;
- byte sync on 0xAB (the preamble), then bytes least significant bit first until a header is complete
  (`ZCZC-ORG-EEE-PSSCCC...+TTTT-JJJHHMM-LLLLLLLL-`), "NNNN", or a byte that isn't text;
- the same header again within 12 s is a repeat and gives nothing; a header that doesn't parse gives nothing.

Each new header adds one to `radio_view_t.wx_headers` and fills `wx_event`, `wx_area` (the first location),
`wx_areas` and `wx_duration_min`. The UI shows the event's name ("Tornado Warning", a table of the common codes,
else "NOAA <code>") and "Area 048141 +1, 45 min" in a banner that stays until a key, with the emergency vibration. The
weekly and monthly tests (RWT, RMT) show a banner that goes by itself, without the vibration. A 1050 Hz tone within
60 s of a header is that alert's own and shows nothing more.

`tests/host/noaaSameTest.c` checks the parser and the decoder on synthetic bursts: clean, under noise, with the
baud rate 2% fast and slow, three repeats giving one header, the end of message once, and nothing from a 1050 Hz
tone or noise. `radioCoreTest` plays bursts through the radio task (8).

## 8. Settings and weather standby

Settings > Talk & listen > **Weather alerts** (`settings_t.wx_mode`, the byte that was `reserved_tune`, 0 in an older
record; `radio_settings_t.wx_mode`):

| Value | What it does |
|---|---|
| Alert (0, the default) | The tone and SAME headers raise alerts; the speaker plays the weather channel as usual |
| Standby (2) | As Alert, and on a weather channel the speaker stays silent until an alert: a tone or a header (not RWT) plays the channel for 5 minutes after the last of them, or 3 s after the end of message. Monitor plays it at any time |
| Off (1) | Nothing decoded on the weather channels; they still never transmit |

Standby holds the speaker with the board's `speaker_mute` where it has one (the DM-32UV and DM-36 now do: the
amplifier alone, so the FM receive audio still reaches the decoders), else with `audio(false)`, the same hold as
APRS > Mute APRS audio. `radio_view_t.wx_standby` says when it holds; the UI shows "Weather standby: silent until an
alert" when it starts.

`radioCoreTest` (`test_noaa_alert`) checks standby on the 162.550 MHz channel: silent with the squelch open, a TOR
header read once and played, the tone after it, silent again after "NNNN", an RWT read but silent, Monitor playing
it, and Off decoding nothing.

## 9. Weather check

Settings > Talk & listen > **Weather check** (Off, the default, or On) and **Weather channel** (WX1 to WX7, default
WX1) are one codeplug key, `CODEPLUG_KEY_KE_WX_CHECK` (0x805A: on, 1 or 0, then the channel; absent = off, WX1; the
key goes when both are back at their defaults). The radio core reads it in `kv_load`, so a change applies at once.

With it on, and Weather alerts not Off, the radio looks at the weather channel in the background (`wxc_*` in
`core/radio/radio_sm.c`, kept in plain RAM):

- **When.** Every 2.5 s, while the radio is idle on an FM or DMR channel: squelch closed, no call, no DMR reply window
  or one-shot target, the last reception over for 3 s, no PTT, Monitor off. Never while scanning or in dual watch
  (they move the receiver themselves), on a weather channel (it hears the alerts itself, section 3), on a P25, NXDN,
  YSF, D-STAR, trunked or AM channel, in hotspot mode, during an APRS job, a frequency search, a start tone, a CW ID or
  a debug link detour. A board without `speaker_mute` doesn't look (the hold below needs it).
- **A look.** 480 ms (six of the detector's windows) on the weather channel, FM, 25 kHz, no tone, with the speaker held
  by `speaker_mute` and the FM receive audio open for the detector. On DMR the stack stops for the look (`dmr_end`);
  the channel's talk target for now and hear all latch are kept and come back. Then the radio tunes back (`tune`).
- **The tone.** A look whose last two windows or more held the 1050 Hz tone stays on the weather channel for up to
  6 s, or until the tone has been gone 1 s after the first second, so the detector can count its 3 s (section 2). The
  tone lasts 8 to 10 s, so a look every 2.5 s catches it.
- **The alert.** The tone, or a SAME header that isn't the weekly test, starts the alert as on the weather channel
  (section 5): the banner, and the speaker plays the weather channel for 5 minutes after the last tone or header, or 3 s
  after the end of message. The screen still shows the channel. Then the radio tunes back and the looks go on.
- **PTT** at any time, or any tune (a channel or zone change), ends a look or an alert at once: PTT talks on the
  channel. The setting off, or Weather alerts Off, ends it too.

What it costs: the receiver is off the channel 480 ms in every 2.5 s, so a call that starts then can lose its first
half second, and on DMR the call may need a moment more to be picked up. Turn the check off where that matters.

`radioCoreTest` (`test_wx_check`) checks the setting's write and read, the looks on an FM and a DMR channel and the
channel coming back each time, none during a reception or 3 s after it, a tone heard on a look becoming an alert that
plays and ends with its end of message, PTT during an alert transmitting on the channel, no look on the weather
channel, and none once it is off.
