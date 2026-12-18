<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

<p align="center">
<img src="docs/w2wfp/img/radioworks-lockup.svg" width="520" alt="W2WFP RadioWorks">
</p>

# RadioWorks Firmware

**Free firmware that makes a Baofeng DM-32UV work more like a professional radio.** It does DMR, P25, NXDN and FM,
follows P25 trunked systems, talks to Kenwood NXDN radios and repeaters, and comes with its own programming software
for Windows and macOS.

<p align="center">
<a href="https://ko-fi.com/w2wfp"><img src="https://img.shields.io/badge/Support%20RadioWorks-Ko--fi-D4A536?logo=ko-fi&logoColor=white" alt="Support RadioWorks on Ko-fi"></a>
<a href="https://github.com/w2wfp/radioworks/releases/latest"><img src="https://img.shields.io/github/v/release/w2wfp/radioworks?label=Download" alt="Download the latest release"></a>
<img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT license">
</p>

> **MM ComTech build (KE0TSE).** This fork adds D-STAR, YSF, the spectrum scope, the RSSI graph, digital tuning and
> 700/800 MHz receive for the Baofeng DM-32UV, plus a DM-36UV image in bring-up. It is GPL-3.0 because of its D-STAR
> code. Install it from the [MM ComTech web installer](https://ke0tse.github.io/RadioFoundry/).
>
> 📻 **Put a radio on the test bench.** Every radio gifted from my [Throne wishlist](https://throne.com/ke0tse) becomes
> the next one this firmware supports. Yours could be next. ☕ Or [buy me a coffee](https://ko-fi.com/ke0tse).

<p align="center">
<img src="docs/w2wfp/img/modern-dark-rx.png" width="160" alt="Modern style, receiving a P25 call">
<img src="docs/w2wfp/img/modern-light.png" width="160" alt="Modern style, Bright mode">
<img src="docs/w2wfp/img/tactical-day-rx.png" width="160" alt="Tactical style, day, receiving">
<img src="docs/w2wfp/img/tactical-nvg.png" width="160" alt="Tactical style, night vision friendly">
<img src="docs/w2wfp/img/tactical-menu.png" width="160" alt="Tactical style menu">
</p>

## Get started

New here? Read the **[RadioWorks User Guide](docs/guide/README.md)**.


1. **Download** the latest **W2WFP RadioWorks CPS** from [Releases](https://github.com/w2wfp/radioworks/releases/latest).
   On Windows, pick the Setup file to install it or the Portable file to run it without installing. On a Mac, pick the
   `.dmg` for your chip (Apple silicon: `arm64`, Intel: `x64`), drag it to Applications, and right-click → Open the first
   time (the program is not signed with an Apple Developer ID).
2. **Plug in** your DM-32UV with its programming cable.
3. **Install:** open the CPS, choose **Install**, and follow the steps. The program backs up your radio first. The
   firmware comes inside the program, so there is nothing to build or download.
4. **Program:** open the **Codeplug Editor** in the CPS to set up your channels, zones and contacts, then write them
   to the radio.

**Updating later:** download the newest CPS, open it, and choose **Update**. Your channels stay on the radio.

Rather use a browser? The same CPS and installer run in Chrome or Edge at
**[w2wfp.github.io/radioworks](https://w2wfp.github.io/radioworks/)**.

## What it does

| | |
|---|---|
| **DMR** | Tier II talkgroups, private calls, text messages, talker alias, RX group lists, digital monitor |
| **P25** | Conventional voice in and out; trunked systems followed by control channel, receive only for imported talkgroups |
| **P25 trunked scan** | Scan the talkgroups of a zone while the radio stays on the control channel, like a Harris or Kenwood radio. The screen shows which talkgroup is talking |
| **NXDN** | Conventional 4800 and 9600, works through Kenwood NXR repeaters, sends a Kenwood-style alias, and shows when the repeater confirmed your call |
| **FM** | Tones (CTCSS and DCS), 12.5 and 25 kHz |
| **Scan** | Scan lists with two priority channels, look-back, and scan resume after you talk |
| **Screen styles** | Standard, **Tactical** (manpack style, one color, night vision friendly) and **Modern** (clean public safety look), each in Bright or Dark mode. Menus match the style |
| **Simple mode** | A Kenwood-style home screen: zone and channel, who is talking, nothing else |
| **Night mode** | A dim red or green screen for dark places |
| **Imports** | Paste a RadioReference page or an EZ Trunk table to build channels, talkgroups and trunked systems |
| **Programming software** | A Windows and macOS program with the installer, the codeplug editor and the firmware all in one |

## Good to know

- **One radio for now:** the Baofeng DM-32UV. A Retevis RT50 version is planned.
- **DMR voice needs your radio's own codec.** The installer copies it from your radio's original firmware during
  install. RadioWorks never includes it.
- **Amateur radio use.** Modified firmware is not covered by the radio's FCC certification for business or public
  safety (Part 90) use. Imported public safety talkgroups are receive only. Encryption is never allowed on amateur
  channels.
- **No warranty.** It is free software, provided as is. Back up your radio before you install. The installer does this
  for you.

## Help

- **[RadioWorks User Guide](docs/guide/README.md):** how to set up FM, DMR, P25 and NXDN, scanning, screens, audio and
  imports, with examples. Start here.
- **Full manual:** every setting, in [docs/user](docs/user/README.md) and the Help pages in the CPS.
- **Found a problem?** [Open an issue](https://github.com/w2wfp/radioworks/issues/new/choose). Tell us your radio, what you did, and what happened.
  A photo of the screen helps.

## Support the project

RadioWorks is free and always will be. If it helps you, you can
**[buy me a coffee on Ko-fi](https://ko-fi.com/w2wfp)**. Donations go toward new features. The current goals are on
the Ko-fi page, starting with one-step import for DMR trunked systems.

## Credits and license

RadioWorks Firmware is made by **W2WFP RadioWorks**. It is built on
**[RadioFoundry](https://github.com/radiofoundry/radiofoundry)**, free MIT-licensed firmware by The RadioFoundry
Authors. The original project's README is in [README.radiofoundry.md](README.radiofoundry.md).

RadioWorks is released under the same [MIT license](LICENSE). Keep the license and the copyright lines if you reuse
the code ([FORKING.md](FORKING.md) explains how).

Kenwood, Harris, Motorola, Baofeng and Retevis are trademarks of their owners. RadioWorks is not made by or
connected with any of them.
