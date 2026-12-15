<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# 6. NXDN

[Guide home](README.md) · Back: [P25](05-p25.md) · Next: [Scanning](07-scanning.md)

RadioWorks talks NXDN conventional with Kenwood NXDN radios and other NXDN radios and repeaters. This page uses the NXDN field names
(RAN, Group ID, Very Narrow) so it matches KPG.

## The fields

| Field | What it means | CPS name |
|---|---|---|
| **Channel Spacing** | **Very Narrow 6.25 kHz (4800)** or **Narrow 12.5 kHz (9600)**. Must match the other radios | Channel Spacing |
| **RX RAN** | The RAN you listen for, 0 to 63. RAN 0 hears every RAN | RAN (receive) |
| **TX RAN** | The RAN you send. Blank uses the RX RAN. Some repeaters use a different RAN in and out | RAN (transmit) |
| **Squelch** | **RAN**: every call on the RAN. **Selective**: group calls and calls to this radio | Optional Signaling |
| **TX contact** | The group PTT calls. Make a contact with mode **NXDN** | Selcall on PTT |
| **NXDN unit ID** | Your radio's ID, 1 to 65519. Blank uses the system's **NXDN Radio ID**, then the Radio tab's **Identity**, NXDN | Radio ID |
| **Call group 0 (Kenwood with no Group ID)** | PTT calls group 0 whatever the TX contact. Needed for Kenwoods with Optional Signaling on and no Group ID ([below](#talking-to-kenwood-radios)) | No Group ID set |
| **Transmit frame type** | **Direct (RDCH)** or **Repeater (RTCH)**. See below | |

On the system (Mode/Channel → an NXDN system → General):

- **NXDN Radio ID** gives every channel of the system the same unit ID.
- **Use Group IDs** turns group calls on or off for every channel of the system at once. Off is how many NXDN
  fleets run: no Group ID, the RAN does the work.

## Listening to an NXDN system

To hear everything on an NXDN system (public safety, business, a club repeater):

| Setting | Value |
|---|---|
| **Squelch** | **RAN**: every group on the RAN |
| **RX RAN** | The system's RAN. Don't know it? Use 0 (every RAN); the diagnosis line shows the RAN heard |
| **Channel Spacing** | The system's: try **Narrow (9600)**, then **Very Narrow (4800)** |

You see each caller's unit ID, the group called, and the caller's name when the system sends one. Encrypted calls
show but don't play. None of this transmits, and Call group 0 only matters when you key up.

## Talking to Kenwood radios

Kenwood radios check different things depending on how KPG set them up. Match the Kenwood:

| The Kenwood's KPG | On RadioWorks |
|---|---|
| Optional Signaling **on**, no Group ID | Turn on **Call group 0 (Kenwood with no Group ID)**. Without it the Kenwood plays you but shows no ID |
| Optional Signaling **on**, a Group ID | Make a contact with that group and pick it as the **TX contact** |
| Optional Signaling **off** | Anything works. The Kenwood shows your ID and the group you called |
| RAN **decode** and **encode** differ | **TX RAN** = the Kenwood's decode RAN. **RX RAN** = its encode RAN |

Checked against Kenwood NXDN portables at 9600.

## Example: an NXDN repeater (NXR-810)

Repeater 451.150 receive / 456.150 transmit (example numbers), NXDN 4800, radios receive on RAN 10 and transmit on
RAN 20, no group calls.

1. **Mode/Channel**: system "Club NXDN", protocol **NXDN Conventional**. Set **NXDN Radio ID** to your unit ID. Turn
   **Use Group IDs** off.
2. Add a channel: RX `451.150`, TX `456.150`, Channel Spacing **Very Narrow 6.25 kHz (4800)**, RX RAN `10`, TX RAN `20`.
3. **Transmit frame type**: **Direct (RDCH)**. This is the one that works through the NXR-810.
4. Put it in a zone and write.

> Remember: NXDN on business frequencies is Part 90. RadioWorks is for amateur use, and Part 90 needs a certified
> radio and a license.

## NXDN features RadioWorks matches

### Your name on their screen (NXDN alias)

On the **Radio** tab, **Identity**, **NXDN**, type up to 14 characters in **NXDN talk alias** (like `W2ABC MOBILE`).
**Global** uses it everywhere; **Per zone** gives each zone its own. The radio sends it with every clear NXDN call, in
the same format Kenwood radios use, so they show your name instead of just your ID. It is not sent on encrypted calls.

When another radio sends its alias, RadioWorks shows it as the caller's name, unless you have a contact for that ID:
your contact's name comes first.

A Kenwood sends its name only when KPG has **Over-the-Air Alias** on (Transceiver Settings → Personal → System
Information → NXDN Conventional → Unit ID (Own)) and **Unit ID Name (Own)** set. Otherwise you see its unit ID only.

Checked both ways against Kenwood NXDN portables.

### Talk confirmation

When an NXR repeater takes your call, it sends your unit ID back when you let go of PTT. RadioWorks watches for it:

- The **green LED flashes** green, off, green, like the other radio's confirmation light. No tone.
- On the standard screen it also shows **"Repeater confirmed: TX RAN 20, RX RAN 10"**. In simple mode, the LED only.
- On simplex nothing shows, because there is no repeater to confirm.

Turn it on or off on the Radio tab: **NXDN talk confirmation**.

### Why can't I hear? (the diagnosis line)

In simple mode on an NXDN channel, if the radio hears NXDN it throws away, a line tells you why for a few seconds:

| Line | Meaning | Fix |
|---|---|---|
| **Heard RAN 12, RX RAN is 10** | Someone is talking on a different RAN | Fix the channel's RX RAN |
| **Skipped RTCH out ...** | A frame type the channel doesn't take | Usually fine; tell us if it keeps happening |
| **Heard RTCH ...** | You are hearing a repeater's output | Normal |

### Joining a call late

Through a repeater you often miss the start of a call. With group calls off, RadioWorks plays the voice right away and
fills in the caller's ID a moment later, instead of waiting up to half a second.

## NXDN limits

- Conventional only. NXDN trunking is on the future list.
- 9600 full-rate voice is not supported (9600 with the normal half-rate voice works). A full-rate call shows
  **Full rate: not played** so you know why it's silent.
- The RX group list isn't used on NXDN. Use **RAN** squelch to hear every group on the RAN.
