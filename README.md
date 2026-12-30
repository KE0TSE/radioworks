<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

<p align="center">
<img src="docs/img/mm-comtech-logo.png" width="180" alt="Mountain Man ComTech">
</p>

# MM ComTech Firmware

**Free firmware that makes a Baofeng DM-32UV work more like a professional radio.** It does DMR, P25, NXDN, D-STAR, YSF
and FM, follows P25 trunked systems, and talks to Kenwood NXDN radios and repeaters. There is also an image for the
DM-36UV, which is still being tested.

Made by KE0TSE (Mountain Man ComTech). Based on [RadioWorks](https://github.com/w2wfp/radioworks) by W2WFP and
[RadioFoundry](https://github.com/radiofoundry/radiofoundry).

**[Install](https://ke0tse.github.io/RadioFoundry/flash/index.html)** · **[Codeplug Editor](https://ke0tse.github.io/RadioFoundry/codeplug/index.html)** ·
**[User guide](docs/guide/README.md)** · **[Buy me a coffee](https://ko-fi.com/ke0tse)**

📻 **Put a radio on the test bench.** Every radio gifted from my [Throne wishlist](https://throne.com/ke0tse) becomes the
next one this firmware supports. Yours could be next.

<p align="center">
<img src="docs/w2wfp/img/modern-dark-rx.png" width="160" alt="Modern style, receiving a P25 call">
<img src="docs/w2wfp/img/modern-light.png" width="160" alt="Modern style, Bright mode">
<img src="docs/w2wfp/img/tactical-day-rx.png" width="160" alt="Tactical style, day, receiving">
<img src="docs/w2wfp/img/tactical-nvg.png" width="160" alt="Tactical style, night vision friendly">
<img src="docs/w2wfp/img/tactical-menu.png" width="160" alt="Tactical style menu">
</p>

## Get started

New here? Read the **[user guide](docs/guide/README.md)**.

1. **Open** the [MM ComTech web installer](https://ke0tse.github.io/RadioFoundry/flash/index.html) in Chrome or Edge.
2. **Plug in** your radio with its programming cable and turn it on.
3. **Install:** pick your radio and follow the steps. Make a backup of the radio when the installer offers it.
4. **Program:** set up your channels, zones and contacts in the [Codeplug Editor](https://ke0tse.github.io/RadioFoundry/codeplug/index.html), then write
   them to the radio.

**Updating later:** open the installer again and choose the update. Your channels stay on the radio.

## What it does

| | |
|---|---|
| **DMR** | Tier II talkgroups, private calls, text messages, talker alias, RX group lists, digital monitor |
| **P25** | Conventional voice in and out; trunked systems followed by control channel, receive only for imported talkgroups |
| **P25 trunked scan** | Scan the talkgroups of a zone while the radio stays on the control channel, like a Harris or Kenwood radio. The screen shows which talkgroup is talking |
| **NXDN** | Conventional 4800 and 9600, works through Kenwood NXR repeaters, sends a Kenwood-style alias, and shows when the repeater confirmed your call |
| **D-STAR and YSF** | Voice in and out, with the caller's callsign on the screen |
| **FM** | Tones (CTCSS and DCS), 12.5 and 25 kHz |
| **Scan** | Scan lists with two priority channels, look-back, and scan resume after you talk |
| **Screen styles** | Standard, **Tactical** (manpack style, one color, night vision friendly) and **Modern** (clean public safety look), each in Bright or Dark mode. Menus match the style |
| **Simple mode** | A Kenwood-style home screen: zone and channel, who is talking, nothing else |
| **Night mode** | A dim red or green screen for dark places |
| **Tactical themes** | Eight field color sets, four with camouflage |
| **Easy read themes** | Large text on Home, dual watch and every menu, for people who don't see well |
| **Caller card** | Who is calling, or your own channel and talk group, while the radio receives or transmits |
| **Tools** | Spectrum scope, RSSI graph, digital tuning, and experimental 700/800 MHz receive |
| **Programming** | A web installer and a Codeplug Editor. Nothing to install on your computer |

## Good to know

- **Radios:** the Baofeng DM-32UV, and the DM-36UV in testing. The TYT, Retevis and AnyTone builds are in
  [KE0TSE/RadioFoundry](https://github.com/KE0TSE/RadioFoundry).
- **DMR voice needs your radio's own codec.** The installer copies it from your radio's original firmware during
  install. This project never includes it.
- **Amateur radio use.** Modified firmware is not covered by the radio's FCC certification for business or public
  safety (Part 90) use. Imported public safety talkgroups are receive only. Encryption is never allowed on amateur
  channels.
- **No warranty.** It is free software, provided as is. Back up your radio before you install. The installer does this
  for you.

## Help

- **[User guide](docs/guide/README.md):** how to set up FM, DMR, P25 and NXDN, scanning, screens, audio and imports, with
  examples. Start here.
- **Full manual:** every setting, in [docs/user](docs/user/README.md).
- **Found a problem?** [Open an issue](https://github.com/KE0TSE/RadioFoundry/issues/new/choose). Tell us your radio, what
  you did, and what happened. A photo of the screen helps.

## Support the project

This firmware is free. If it helps you, you can **[buy me a coffee on Ko-fi](https://ko-fi.com/ke0tse)**.

RadioWorks, which this firmware is based on, is made by W2WFP. You can support that work at
[ko-fi.com/w2wfp](https://ko-fi.com/w2wfp).

## Credits and license

This firmware is based on [RadioWorks](https://github.com/w2wfp/radioworks) by W2WFP, which is built on
[RadioFoundry](https://github.com/radiofoundry/radiofoundry) by The RadioFoundry Authors. The original project's README is
in [README.radiofoundry.md](README.radiofoundry.md).

The street map behind the APRS map comes from [N2UGS Firmware](https://github.com/einsteine77/n2ugs-cps) by N2UGS (MIT).
Map data © [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors.

RadioWorks and RadioFoundry are released under the [MIT license](LICENSE). The MM ComTech firmware image is
GPL-3.0-or-later because of its D-STAR code. Its source is on the
[`p25-tx-audio`](https://github.com/KE0TSE/radioworks/tree/p25-tx-audio) branch. Keep the license and the copyright lines
if you reuse the code. If you copy MM ComTech code, credit it with a link to this page ([NOTICE.md](NOTICE.md) explains how).

Kenwood, Harris, Motorola, Baofeng, TYT, AnyTone and Retevis are trademarks of their owners. This project is not made by
or connected with any of them.
