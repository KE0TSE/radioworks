# D-STAR DV (CONFIG_DSTAR)

D-STAR digital voice on the Baofeng DM-32UV. It is ported from **DM32-nxdn-p25** by lyra XE1POC
(https://github.com/donttellmeimcute/DM32-nxdn-p25), which is licensed GPL-3.0-or-later. A firmware image built with
`CONFIG_DSTAR=y` is therefore distributed under the GPL-3.0-or-later as a whole (NOTICE.md). The rest of the source tree
keeps its own licenses.

## 1. What runs where

| Part | Files | License |
| --- | --- | --- |
| AMBE 2400 (first-generation AMBE, D-STAR's codec): analysis and synthesis in software | `core/dstar/ambe2400.c`, `ambe2400_tables.h` | ISC (mbelib tables) |
| The rest of D-STAR: framing, FEC, slow data, the engine, the radio glue | `core/dstar/*` | GPL-3.0-or-later |
| The microphone gain helpers | `core/radio/mic_gain_pcm.h` | GPL-3.0-or-later |
| GMSK receive on the air softmodem (2-level Gaussian threshold) | `core/air/air_softmodem.c` | changes GPL-3.0-or-later |
| GMSK transmit through the HR_C7000's FM sample RAM (BT 0.45; RF-B at BT 0.49) | `drivers/modem/hrc7000/hrc7000_air.c`, `hrc7000_gmsk_rfb.inc` | changes GPL-3.0-or-later; `.inc` MIT |
| The codec's RAM window lent to D-STAR | `platform/hrc7000/vocoder.c`, `call_on_stack.S`, `hal/hal_vocoder.h` | changes GPL-3.0-or-later; `.S` MIT |

- **Air interface:** 4800 bit/s GMSK, 6.25 kHz channel step in the VFO, 12.5 kHz receiver width.
- **Memory:** D-STAR's codec and its stack run inside the DMR codec's RAM window. `lend_window` gives it to D-STAR
  while a D-STAR channel runs, and `reclaim_window` gives it back. DMR voice isn't available while D-STAR runs.
  Main RAM holds only the last caller's record and a few pointers.

## 2. Channels and the VFO

- **Channel kind 9, `D-STAR`** (`codeplug_modes.h`). The record underneath is a DMR record; the tag's parameters hold
  the route as 24 bytes:
  - URCALL, RPT1, RPT2, 8 characters each, space padded.
  - Empty: CQCQCQ, simplex (RPT1 and RPT2 `DIRECT`).
  - RPT1 and RPT2 carry their module in the 8th column ("KE0TSE B", "KE0TSE G"). Both are set, or neither.
- **The VFO's mode tile** steps FM → DMR → P25 → NXDN → D-STAR → FM, where the board runs each. In the VFO, D-STAR is
  always CQCQCQ simplex.
- **The Codeplug Editor** has D-STAR channels with URCALL, RPT1 and RPT2 fields
  (`site/static/js/codeplug/mode_dstar.js`, MIT, from DM32-nxdn-p25). It offers them when the radio reports `DSTAR`.
- **The radio's channel editor** (Mode row) offers D-STAR after NXDN. A D-STAR channel shows URCALL, RPT1 and RPT2 in place of
  the tone, width and DMR rows. Save checks the route (`dstar_route_pack`) and writes the tag
  (`dstar_channel_save`).
- **MYCALL** is the radio name (Settings > My ID > Radio name), upper-cased. If the name isn't a callsign, PTT is
  refused with "Radio name: set your callsign" (`TXDENY_NO_CALLSIGN`).
- **MY suffix:** the codeplug key `0x000B`, up to 4 characters (Settings > D-STAR > MY suffix).

### 2.1 Through a hotspot (MMDVM / Pi-Star / WPSD) to a reflector

| Row | Value | Meaning |
| --- | --- | --- |
| URCALL | `REF030CL` | link module C of REF030 (`       U` unlinks, `       I` asks for info, `CQCQCQ` talks) |
| RPT1 | `KE0TSE B` | the hotspot's callsign and module (B for its usual 70 cm module) |
| RPT2 | `KE0TSE G` | the gateway: the same callsign, module G |

Talk with URCALL `CQCQCQ` and the same RPT1 and RPT2 once linked. Hotspot software that accepts DIRECT works with the
VFO as is.

## 3. Transmit and receive

- **PTT:**
  1. The route is read from the channel's tag at PTT, so an edit needs no retune.
  2. The header goes out with MY, UR, RPT1, RPT2 and the suffix.
  3. The voice is AMBE 2400 with the frame sync and slow data (the message from the codeplug key `0x0A09`; D-PRS
     when `settings.dstar_dprs` is 1 and the radio has a fix).
- **Codec overload:** a codec that falls behind for longer than a few frames unkeys with "Codec too slow: try again"
  (`TXDENY_CPU`). The next PTT tries again.
- **Mic gain:** D-STAR uses P25's microphone gain step (the other software codec), a +30 dB board preamp
  (`hal_radio_t.dstar_mic_preamp_q8`), a per-block peak limiter, and the transmit tone (`settings.dstar_tx_eq`,
  default Treble). The transmit mic bar follows the voice as it is encoded.
- **Receive:**
  1. A call plays through the W2WFP speaker EQ and level (`voice_audio_rx`).
  2. Home shows the caller's callsign, large, and its slow-data message under it.
  3. The green LED and the rx-sensitivity gate work as on P25.

## 4. Debug link

- `radio vfo` and `DMR_FIELDS` take mode 4 (`dstar`, `tools/rfoundry_debug.py CHANNEL_MODES`).
- The status line names the mode `DSTAR`.
- `VERSION`'s modes list ends `DSTAR,` where the board runs it (`build_modes_now`).

## 5. Settings > D-STAR

The group comes after My radio, past the number keys, so the groups before it keep their keys and the last three stay
last.

| Row | What it is | Kept in |
| --- | --- | --- |
| Last heard | The last caller that sent its text or position, kept after the call (see below) | RAM |
| TX message | The slow-data text sent with each transmission, up to 20 characters ("None": nothing) | codeplug key `0x0A09` |
| MY suffix | Up to 4 characters after MYCALL in the header ("None": spaces) | codeplug key `0x000B` |
| TX tone | Normal, Low cut, Bright or Treble (default Treble), the microphone's shaping before the encoder | `settings.dstar_tx_eq` |
| D-PRS on PTT | Send this radio's position (GPS, computer or fixed) as D-PRS with each transmission | `settings.dstar_dprs` |

All of them take effect at the next PTT. The message and the suffix are storage jobs, as the radio name is: one at a time.

**Last heard** (`core/ui/ui_dstar.c`) lists these rows:
- the station and its message (OK opens the whole text), and how old the message is;
- its D-PRS latitude and longitude, and how old they are;
- this radio's position source and coordinates;
- the distance between the two.

A row with nothing yet shows "--".

## 6. Tests

- `radioCoreTestDstar`:
  - A channel runs the engine.
  - The no-callsign refusal.
  - The header's MY, UR, RPT1 and RPT2 from the tag, received by a second engine on the fake air.
  - A far station's call plays and shows its callsign.
  - A partial route is refused.
- `uiFlowTestDstar`:
  - The editor's Mode step, Save and reopening.
  - The VFO tile and Home's caller line.
  - The D-STAR settings: message, suffix, tone.
  - Last heard and its text page.
- `radioCoreTestDstar` also checks:
  - The settings' storage, including Normal stored as 3.
  - The message and suffix codeplug jobs.
  - The suffix in the next header.
- `hrc7000AirTestDstar`: the HR_C7000 air interface with the GMSK path built.
- `dstarLateHeaderTest`, `dstarTxEqTest`: from DM32-nxdn-p25.
