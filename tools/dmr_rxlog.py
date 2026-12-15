#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""dmr_rxlog: record every non-voice DMR burst the radio hears (docs/spec/debuglink.md 3.32).

    python tools/dmr_rxlog.py --port COM5 [--seconds 600] [--out site.jsonl] [--all]

Tune the radio to a DMR channel on the frequency to record (a control channel, say), then run this. It turns the
radio's receive log on, reads it every 100 ms, and writes one JSON line per burst: the time in ms, the slot, the color
code, the sync, the burst kind, whether its CRC passed, and its octets in hex. Bursts of every color code and both
slots are logged, before the radio filters them. On the console it prints one line per CSBK it has not seen before
(the opcode, the FID, the octets) unless --all, and every 10 s a count by kind, opcode and FID. Ctrl+C ends it; the
log goes off as it ends. Reads only: it sends no keys and the radio transmits nothing.

The JSON lines are observations of the air: share the file as it is. It holds no decoding.
"""
import argparse
import collections
import json
import os
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rfoundry_debug import DMRLOG as CMD_DMRLOG, DebugLink, DebugLinkError  # noqa: E402

START, STOP, STATUS, READ = 1, 2, 3, 4
REC = 32
KINDS = {0: "PI", 1: "VLC", 2: "TLC", 3: "CSBK", 4: "MBC_H", 5: "MBC_C", 6: "DATA_H", 7: "R12", 8: "R34",
	9: "IDLE", 10: "R1", 11: "USBD"}
SYNCS = {0: "none", 1: "MS", 2: "BS", 3: "TS1", 4: "TS2"}


def records(data):
	"""(on, seen, dropped, [record dicts]) from a READ reply's data (after the status byte)."""
	on, seen, dropped = data[0], *struct.unpack_from("<II", data, 1)
	n = data[9] if len(data) > 9 else 0
	out = []
	for i in range(n):
		r = data[10 + i * REC:10 + (i + 1) * REC]
		if len(r) < REC:
			break
		t, kind, tscc, sync, flags, ln, rssi = struct.unpack_from("<IBBBBBb", r, 0)
		out.append({"t_ms": t, "ts": tscc >> 4, "cc": tscc & 15, "sync": SYNCS.get(sync, sync),
			"kind": KINDS.get(kind, kind), "crc_ok": bool(flags & 1), "len": ln, "rssi": rssi,
			"hex": r[12:12 + min(ln, 20)].hex()})
	return on, seen, dropped, out


def main():
	ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	ap.add_argument("--port")
	ap.add_argument("--seconds", type=float, default=600)
	ap.add_argument("--out", default=time.strftime("dmr_rxlog-%Y%m%d-%H%M%S.jsonl"))
	ap.add_argument("--all", action="store_true", help="print every burst, not only new CSBKs")
	a = ap.parse_args()
	count = collections.Counter()
	shown = set()
	total = 0
	t0 = time.time()
	last_sum = t0
	with DebugLink(a.port) as dl, open(a.out, "w") as f:
		st, _ = dl.request(CMD_DMRLOG, bytes([START]))
		print(f"recording to {a.out}; Ctrl+C ends", file=sys.stderr)
		try:
			while time.time() - t0 < a.seconds:
				_, data = dl.request(CMD_DMRLOG, bytes([READ]))
				on, seen, dropped, recs = records(data)
				for r in recs:
					total += 1
					r["host_time"] = round(time.time(), 3)
					f.write(json.dumps(r) + "\n")
					b = bytes.fromhex(r["hex"])
					key = (r["kind"],)
					if r["kind"] in ("CSBK", "MBC_H", "DATA_H") and len(b) >= 2:
						key = (r["kind"], b[0] & 0x3F, b[1])	# opcode (with LB, PF off), FID
					count[key] += 1
					if a.all or (key not in shown and len(key) == 3):
						shown.add(key)
						extra = f" op={key[1]:02X} fid={key[2]:02X}" if len(key) == 3 else ""
						print(f"{r['t_ms']:>10} ts{r['ts']} cc{r['cc']:>2} {r['sync']:>4} {r['kind']:<6}"
							f"{' ' if r['crc_ok'] else '!'}{extra} {r['hex']}")
				f.flush()
				if time.time() - last_sum >= 10:
					last_sum = time.time()
					top = ", ".join(f"{'/'.join(str(x) if isinstance(x, str) else f'{x:02X}' for x in k)}:{n}"
						for k, n in count.most_common(8))
					print(f"-- {total} bursts, {seen} seen, {dropped} dropped by the radio; {top}", file=sys.stderr)
				time.sleep(0.1)
		except KeyboardInterrupt:
			pass
		finally:
			try:
				dl.request(CMD_DMRLOG, bytes([STOP]))
			except DebugLinkError:
				pass
	print(f"{total} bursts in {a.out}", file=sys.stderr)


if __name__ == "__main__":
	main()
