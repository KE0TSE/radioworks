<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# 9. Audio

[Guide home](README.md) · Back: [Screens and keys](08-screens-and-keys.md) · Next: [Importing](10-importing.md)

On the radio: **Settings > Audio** (near the bottom, above Advanced). In the CPS: the **Radio** tab, **Audio**.

## Mic sensitivity and Mic gain

Two settings work together:

- **Mic sensitivity**: the big step. **Low**, **Medium** or **High** (6 dB less, normal, 6 dB more).
- **Mic gain**: the fine step, 0 to 10. 5 is normal. Each step is 2 dB.

| People tell you... | Do this |
|---|---|
| "You're loud" or "you're distorted" | Mic sensitivity **Low** |
| "You're quiet" or "you're far away" | Mic sensitivity **High** |
| "A little too loud / quiet" | Move **Mic gain** one or two steps |

Start at Medium and 5. Change one thing at a time, and ask for a signal report after each change.

**Mic AGC** evens out your level on DMR (a soft voice comes up, a loud one goes down). While it is on, Mic gain stays
at 5. **Mic noise reduction** cuts steady background noise like fans and engines on DMR.

## EQ styles

EQ changes the **tone** of the sound: more bass, more treble, or less of either. Radio brands do it with styles, and so
does RadioWorks. There are two separate settings:

- **Speaker EQ**: what you hear.
- **Mic EQ**: how you sound to others.

| Style | What it does | Try it for |
|---|---|---|
| **Flat** | No change | Normal use |
| **Clear voice** | Less boom, more crispness | A noisy truck, a fire scene, a loud room |
| **Bright** | More treble | A muffled speaker or a speaker mic, or if you are hard of hearing |
| **Bass boost** | More bass | A fuller sound in a quiet room |
| **Warm** | A little more bass, a little less treble | Harsh or hissy audio |
| **Low cut** | Much less bass | Mic EQ: wind, engine rumble, or road noise |

EQ works on **DMR, P25 and NXDN**. It does not change **FM** yet.

## Receive sensitivity

Receive sensitivity sets **how strong a signal must be** before the speaker opens. Use it to keep weak, far-away or
noisy stations quiet.

| Setting | Opens on | About |
|---|---|---|
| **Normal** | Everything the squelch lets through | the radio's full range |
| **Medium** | Signals stronger than -115 dBm | S2 |
| **Low** | Signals stronger than -107 dBm | S4 |
| **Local** | Signals stronger than -97 dBm | S7: nearby stations only |

- **FM:** it works with the squelch. A weak carrier won't open the squelch, but once a call opens it, a fade won't cut
  it off. It does nothing with squelch at 0.
- **DMR, P25, NXDN:** the radio checks the call's signal when it starts. A weak call still shows on the screen, but it
  plays silent. On DMR, the first part of a second (up to 0.4 s) of each call can be quiet while the radio measures
  the signal.
- It is **not** an attenuator. It does not stop a strong nearby transmitter from overloading the radio.

## Example: a radio for a noisy fire truck

1. Speaker EQ: **Clear voice**.
2. Mic EQ: **Low cut** (cuts the engine rumble).
3. Mic sensitivity: **Low**, because you will be talking loudly.
4. Receive sensitivity: **Normal**, so you don't miss weak units on scene.

## How the CPS and the radio share these settings

Change them on the radio any time; your change stays. The radio takes a value from the CPS only when you write a
value **different** from the one you wrote last time. **Not set** in the CPS leaves the radio's own setting alone.

## Zone start tone (finding your place by ear)

**Settings → Sound → Zone start tone** (off by default). When it's on, the radio plays a short low-high tone
whenever the channel knob or the arrow keys land on the zone's first channel. Turning the knob, you hear where the zone
starts without looking at the screen. Count clicks from there to reach a channel.

It doesn't play while scanning, when you change zones, or in a zone with only one channel.

## Voice prompts (the radio says where you are)

**Settings → Sound → Voice prompts** (off by default). When it's on, the radio speaks when you change channel or zone:

- Turning the channel knob or pressing the arrows: "channel 5, DMR" (the channel's place in the zone, then its mode).
- Changing zone: "zone 2, channel 1, FM".
- In VFO: "VFO, FM".

Prompts play at the **Tone volume** (Settings → Sound). Turn the knob quickly and the radio says only the channel you
stop on.

With voice prompts on, the zone start tone isn't played; "channel 1" tells you the same thing.

