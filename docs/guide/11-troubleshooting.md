<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# 11. Troubleshooting

[Guide home](README.md) · Back: [Importing](10-importing.md) · Next: [Quick reference](quick-reference.md)

Find your problem in the left column. Try the fixes in order.

## The radio won't start

| Problem | Check |
|---|---|
| **It restarts again and again** (after tuning a channel or frequency) | Turn it off. Hold **SK2** (the side key below SK1) and turn it on: a **safe start** opens the VFO on a plain frequency and saves it, so the next start is normal too. Then send the **Crash log** (Settings) to W2WFP: it says what crashed |
| **It was on an FM broadcast station (88-108 MHz)** | Update to 1.9.12 or later: stations play from Menu > Tools > FM radio, and a start is never on one. Send the Crash log |

## I can't hear...

| Problem | Check |
|---|---|
| **Any DMR, P25 or NXDN voice** (FM works) | The voice codec is missing. Run **Install** again with your backup or Baofeng's firmware file ([Getting started](01-getting-started.md)) |
| **A DMR talkgroup** | Is it the channel's TX contact or in its RX group list? ([Who you hear](04-dmr.md#who-you-hear)). Right timeslot? Right color code? Try **Digital monitor** |
| **Other talkgroups on the same DMR frequency** | Tick **Group ID scan** on the channel, or put them in its **RX group list** ([example](04-dmr.md#example-five-talkgroups-on-one-frequency)) |
| **A DMR repeater at all** | Frequency, offset, color code. Screen says "Other TG: not played"? Then it hears it but the talkgroup isn't yours |
| **A P25 conventional channel** | NAC matches? Squelch **Selective** plays only your talkgroup; set **Normal** to hear every talkgroup |
| **A P25 trunked system** | Control channel right? Phase II talkgroups are heard, not talked on. Encrypted ones can't be heard. 700/800 MHz is out of range |
| **NXDN** | Look at the diagnosis line in simple mode. "Heard RAN x" means fix the RX RAN. Spacing (4800/9600) must match |
| **Weak stations** | **Receive sensitivity** set too high? Set it to **Normal**. Squelch too high? |
| **Anything, with the other radio right next to me** | Desense: a radio transmitting on a repeater's input next to your radio can block your receiver. Move the radios a room apart and try again |

## They can't hear me

| Problem | Check |
|---|---|
| **The DMR repeater doesn't key** | DMR ID set (Radio tab)? Color code and timeslot right? Some repeaters need a wake-up; give it a second |
| **An NXR repeater ignores my NXDN** | Set **Transmit frame type** to **Direct (RDCH)**. Check the TX RAN |
| **The channel won't transmit** | It may be receive only. Imported public safety channels always are. Ham channels: turn transmit on in the channel |
| **They say I'm too loud / quiet / muffled** | [Audio](09-audio.md): Mic sensitivity, Mic gain, Mic EQ |
| **Another NXDN radio shows my ID, not my name** | NXDN talk alias set on **Radio → Identity → NXDN**? Channel clear (not scrambled)? |
| **A Kenwood plays my NXDN but shows no ID** | It has Optional Signaling on and no Group ID: turn on **Call group 0 (Kenwood with no Group ID)** on the channel ([NXDN](06-nxdn.md#talking-to-kenwood-radios)) |
| **A Kenwood doesn't hear my NXDN at all** | Set **TX RAN** to the Kenwood's decode RAN. Spacing (4800/9600) must match |
| **A Kenwood shows on my radio by ID only, no name** | Turn on **Over-the-Air Alias** in the Kenwood's KPG and set **Unit ID Name (Own)** |
| **PTT does nothing** | Keys locked and **PTT when locked** off? Hold **\*** to unlock. A **PTT delay** makes it wait before transmitting |

## Scanning

| Problem | Check |
|---|---|
| **"Scanning ..." shows but nothing scans** | Every channel in the scan list must be in a zone. Check **Problems**. Older firmware stopped the scan at such a channel |
| **The scan sits on noise** | Raise the squelch, or set **Receive sensitivity** to Medium. During the scan, **#** **1** skips that channel |
| **A trunked scan shows the wrong name** | Update to the latest firmware: the title now shows the channel of the talkgroup that's talking |
| **Scan stops after I talk** | **Resume after transmit** on the Scan tab: set it to the seconds you want (0 means PTT ends the scan) |

## The software

| Problem | Check |
|---|---|
| **Windows says the program isn't safe** | It is not signed yet. Click **More info**, **Run anyway** |
| **The Mac says it can't check the program, or that it is damaged** | Can't check: **System Settings > Privacy & Security**, **Open Anyway**. Damaged: the Mac copy isn't signed. Right-click **Install RadioWorks CPS** in the zip, choose **Open**, then **Open** again: it copies the CPS to Applications and signs it for that Mac |
| **A page isn't heard, or alerts on the wrong channel in scan** | Update to 1.9.10 or later: pages up to 2 % off their programmed tones are heard, and a channel without a pager no longer alerts with another channel's |
| **A page over P25 or DMR isn't heard, or opens on another talk group** | Update to firmware 1.9.14 and CPS 2.0.7. The radio's voice decoder makes a tone wobble a few percent, and 1.9.14 rides through that. On a trunked channel a page now opens only on the talk group whose channel has the pager. Give the pager to a digital or trunked channel in its channel form, under **Paging** |
| **"Port in use"** | Another program (or another CPS window) has the cable. Close it, or unplug the cable and plug it back in |
| **The install can't start** | Turn the radio off. Hold **PTT** and **SK1** and turn it on (green LED). Run Install again |
| **My radio changes got undone** | Some settings come from the codeplug each time it loads ([the rules](02-codeplug-basics.md#settings-on-the-radio-vs-in-the-cps)). Set them to **Not set** in the CPS to control them from the radio |

## Still stuck?

[Open an issue](https://github.com/w2wfp/radioworks/issues/new/choose) with:

1. What you did, step by step.
2. What you expected.
3. What happened instead.
4. A photo of the screen, and your codeplug file if you can share it.
