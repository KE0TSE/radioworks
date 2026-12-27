# Notices

## MM ComTech

**The MM ComTech firmware** is the work of Joseph Bay (KE0TSE), Mountain Man ComTech. The original is at
<https://github.com/KE0TSE/radioworks>, and everything else MM ComTech publishes is at <https://github.com/KE0TSE>.

Copyright (c) 2026 Joseph Bay (KE0TSE), Mountain Man ComTech, for the MM ComTech changes and additions. These include the
tactical themes, the caller card, Modern Pro dual watch, the Command Center, the spectrum scope, the APRS map and the MM
ComTech web flasher. The git history records who wrote each part.

These parts are under the MIT License (`LICENSE`), except files whose first lines say GPL-3.0-or-later, so you may use, change and share them. The license requires every copy,
and every substantial part of one, to **keep the copyright and license notices**:

- Keep `LICENSE`, `AUTHORS` and this file.
- Keep the copyright and `Original:` lines at the top of each file. Add your own below them.
- With a firmware image, include the `LICENSE` text, and keep the credits on the radio's About page.

Please also:

- Give your version its own name, and don't use the Mountain Man ComTech name or logo as your own.
- Say in your README that it is based on MM ComTech, with a link: `Based on [MM ComTech](https://github.com/KE0TSE/radioworks) by KE0TSE`.

The MM ComTech firmware is based on RadioFoundry (<https://github.com/radiofoundry/radiofoundry>) and RadioWorks by W2WFP
(<https://github.com/w2wfp/radioworks>). Their parts remain their authors', under their own notices.

## W2WFP RadioWorks — firmware and CPS for the Baofeng DM-32UV

**W2WFP RadioWorks** is a modified edition of **RadioFoundry** (https://radiofoundry.org,
https://github.com/radiofoundry/radiofoundry), open firmware and a Codeplug Editor for DMR radios. It changes the
radio and its programming software to work the way a Kenwood KPG-D1/D3 personality-mode fleet does.

It is not affiliated with or endorsed by the RadioFoundry project, Baofeng or JVCKENWOOD. "KPG" and "Kenwood" are used
only to describe the workflow it follows.

### Licenses

- **RadioFoundry:** Copyright (c) 2026 The RadioFoundry Authors. MIT License: see `LICENSE`. Its authors are listed in
  `AUTHORS` and `CONTRIBUTORS`; third-party code it includes (FreeRTOS, TinyUSB, ST's and Arm's drivers) is listed in
  `LICENSES/` and `platform/*/THIRD_PARTY` with each license.
- **ISC-licensed parts of the firmware:** the Motorola Basic Privacy key table (`core/dmr/dmrPrivacy.c`), Copyright
  (C) 2010 DSD Author, as carried by DSD-FME (https://github.com/lwvmobile/dsd-fme); and the P25 voice decoder's
  dequantizer and tables (`core/mbe/imbe_dec.c`, `imbe_tab.c`), from mbelib 1.3.0, Copyright (C) 2010 mbelib Author.
  Both under the ISC License (`LICENSES/ISC.txt`):

  > Permission to use, copy, modify, and/or distribute this software for any purpose with or without fee is hereby
  > granted, provided that the above copyright notice and this permission notice appear in all copies.
  >
  > THE SOFTWARE IS PROVIDED "AS IS" AND ISC DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
  > WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL ISC BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR
  > CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF
  > CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
  > SOFTWARE.
- **D-STAR (GPL-3.0-or-later):** D-STAR digital voice comes from DM32-nxdn-p25
  (https://github.com/donttellmeimcute/DM32-nxdn-p25), Copyright (c) 2026 lyra XE1POC, with D-STAR transmit audio
  adapted from Jeff Gustafson (jeffgus) and RF-B transmit validation with help from 9V1BF. It is licensed under the
  GNU General Public License, version 3 or later (`LICENSES/GPL-3.0-or-later.txt`). It covers:
  - `core/dstar/` (except the two files below) and `core/radio/mic_gain_pcm.h`;
  - its changes to `core/air/`, `core/mbe/mbe_est.c`, `drivers/modem/hrc7000/hrc7000_air.c`,
    `platform/hrc7000/vocoder.c` and `boards/dm32/radio_dm32.c`.

  `core/dstar/ambe2400.c` and `ambe2400_tables.h` are ISC-licensed (the mbelib tables, Copyright (C) 2010 mbelib
  Author). **A firmware image built with `CONFIG_DSTAR=y` (the DM-32UV's default here) is a combined work distributed
  under the GPL-3.0-or-later**: whoever passes it on must offer its complete source under that license. The
  MIT-licensed files keep their MIT terms when taken on their own. See `docs/spec/dstar.md`.
- **The W2WFP RadioWorks changes:** Copyright (c) 2026 W2WFP RadioWorks. Released under the same MIT License.
  They are described in `docs/spec/w2wfp.md`.
- **W2WFP RadioWorks CPS** (the Windows program) is built with Electron (MIT License), which includes Chromium and its
  licenses (see the program's `LICENSES.chromium.html`).

### Voice codec

The radio's AMBE voice codec is not part of this software and is never distributed with it. The flasher takes it
from the radio's own stock firmware file, on your computer, as RadioFoundry's does.

### Regulatory

Firmware changes are your responsibility to operate within your license. Scramblers and encryption are not permitted
on amateur frequencies. Equipment authorization for business or public-safety services may not cover modified firmware:
check before using it there.
