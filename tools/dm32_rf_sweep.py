#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""dm32_rf_sweep: can the DM-32UV's FD6818 receive 700 / 800 MHz? A bench probe over the debug link.

    py tools/dm32_rf_sweep.py --port COM12 lock [--from 600] [--to 1000] [--step 1]
    py tools/dm32_rf_sweep.py --port COM12 rssi 851.0125 851.5125 769.40625 [--seconds 10] [--gain 037E --gain 03FF]
    py tools/dm32_rf_sweep.py --port COM12 scan --from 851 --to 869 [--step 0.0125]

Writes the FD6818's registers straight (the debug link's CHIP_REG, hardware-dm32.md 8.1-8.4), past the firmware's
band table, and puts them back when it ends:
  lock  tunes each frequency and reads the synthesizer's lock bit (0x0C bit 9) three times: where it locks, the chip
        can tune there at all. Locked frequencies are printed as ranges.
  rssi  sits on each frequency in turn and prints the RSSI (0x67: dBm = value / 2 - 160) and the noise (0x65: larger is
        more noise), averaged. Give a known control channel near you (RadioReference) and an empty frequency next to it:
        the control channel never stops, so a few dB over the empty one means the front end hears it.
  scan  the RSSI across a range, strongest first: where the control channels are.

Before: VFO on a UHF frequency in DMR, so the UHF LNA is on and the firmware doesn't retune or sleep the receiver
(`radio vfo on`, `radio freq 446.0`, `radio mode dmr`); dual watch and scan off. The radio's own receive is off
frequency while this runs. Receive only: nothing here transmits.
"""
import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rfoundry_debug import DebugLink, DebugLinkError  # noqa: E402

FD = 0		# the FD6818 is chip 0 on the DM-32UV (dm32_chip_reg)
R_STATE, R_BAND1A, R_BAND40, R_F_LO, R_F_HI, R_BW = 0x30, 0x1A, 0x40, 0x38, 0x39, 0x43
R_STATUS, R_RSSI, R_NOISE, R_ID = 0x0C, 0x67, 0x65, 0x3D
R_GAIN = 0x13	# the receive gain word: 0x037E in FM and DMR, 0x03BE at init, AM's full gain (fd6818.c)
LOCK_BIT = 1 << 9
RX_ON = 0xBFF1
# Set-up A's band words (hardware-dm32.md 8.3): f in 10 Hz units, the first row at or under f
BANDS_A = [(73999999, 0x1F80, 0x3AF0), (36999999, 0x2F50, 0x39F0), (26000000, 0x9F30, 0x385C),
	(18499999, 0x3F48, 0x38F0), (12399999, 0xAF28, 0x375C), (9299999, 0x4F44, 0x37F0), (6199999, 0xBF24, 0x365C),
	(4699999, 0x5F42, 0x36F0), (3099999, 0xCF22, 0x355C), (2399999, 0x6F41, 0x35F0), (1599999, 0xDF21, 0x345C)]


def mhz(s):
	return round(float(s) * 1e6)


class Fd:
	def __init__(self, dl, setup):
		self.dl = dl
		self.setup = setup

	def rd(self, reg):
		return self.dl.chip_reg(FD, reg)

	def wr(self, reg, val):
		self.dl.chip_reg(FD, reg, val)

	def tune(self, hz):
		f = hz // 10
		self.wr(R_STATE, 0)
		if self.setup == "A":
			row = next((r for r in BANDS_A if f >= r[0]), None)
			if row:
				self.wr(R_BAND1A, row[1])
				self.wr(R_BAND40, row[2])
		else:
			self.wr(R_BAND40, 0x34F0)	# set-up B: 0x1A not written (8.10)
		self.wr(R_F_LO, f & 0xFFFF)
		self.wr(R_F_HI, f >> 16)
		if self.setup == "B":
			self.wr(R_STATE, 0x0200)
		self.wr(R_STATE, RX_ON)

	def locked(self, wait_s=0.02):
		time.sleep(wait_s)
		return all(self.rd(R_STATUS) & LOCK_BIT for _ in range(3))

	def rssi(self):
		return (self.rd(R_RSSI) & 0x1FF) / 2 - 160

	def noise(self):
		return self.rd(R_NOISE) & 0xFF


def detect_setup(dl):
	return "A" if dl.chip_reg(FD, R_ID) == 0x2AAB else "B"	# 0x3D: 0x2AAB on set-up A, 0 on B (8.10)


def frange(a, b, step):
	n = int(round((b - a) / step))
	return [round((a + i * step) * 1e6) for i in range(n + 1)]


def sample(fd, hz, seconds, settle=0.05):
	fd.tune(hz)
	ok = fd.locked()
	time.sleep(settle)
	rs, ns, end = [], [], time.time() + seconds
	while True:
		rs.append(fd.rssi())
		ns.append(fd.noise())
		if time.time() >= end:
			break
		time.sleep(0.05)
	return ok, sum(rs) / len(rs), max(rs), sum(ns) / len(ns)


def main():
	ap = argparse.ArgumentParser(description=__doc__.splitlines()[0], formatter_class=argparse.RawDescriptionHelpFormatter,
				     epilog=__doc__.split("\n", 2)[2])
	ap.add_argument("--port")
	ap.add_argument("--setup", choices=["A", "B"], help="the FD6818 set-up (default: read from the chip)")
	ap.add_argument("--out", help="also write the results to this CSV file")
	ap.add_argument("--gain", action="append", default=[],
			help="the receive gain word (0x13) to measure with, hex; give it more than once to compare (rssi)")
	sub = ap.add_subparsers(dest="cmd", required=True)
	p = sub.add_parser("lock")
	p.add_argument("--from", dest="lo", type=float, default=600.0)
	p.add_argument("--to", dest="hi", type=float, default=1000.0)
	p.add_argument("--step", type=float, default=1.0, help="MHz")
	p = sub.add_parser("rssi")
	p.add_argument("freqs", nargs="+", help="MHz")
	p.add_argument("--seconds", type=float, default=5.0, help="on each frequency")
	p.add_argument("--rounds", type=int, default=2, help="times round the list")
	p = sub.add_parser("scan")
	p.add_argument("--from", dest="lo", type=float, required=True)
	p.add_argument("--to", dest="hi", type=float, required=True)
	p.add_argument("--step", type=float, default=0.0125, help="MHz")
	p.add_argument("--seconds", type=float, default=0.3, help="on each frequency")
	p.add_argument("--top", type=int, default=20)
	a = ap.parse_args()
	out = open(a.out, "w") if a.out else None

	def emit(line):
		print(line)
		if out:
			out.write(line.replace("  ", ",").replace(" ", "") + "\n")

	with DebugLink(a.port) as dl:
		fd = Fd(dl, a.setup or detect_setup(dl))
		saved = {r: fd.rd(r) for r in (R_BAND1A, R_BAND40, R_F_LO, R_F_HI, R_BW, R_STATE, R_GAIN)}
		gains = [int(g, 16) for g in a.gain] or [None]
		if a.gain:
			print(f"gain word (0x13) was 0x{saved[R_GAIN]:04X}")
		print(f"FD6818 set-up {fd.setup}; was on {((saved[R_F_HI] << 16) | saved[R_F_LO]) * 10 / 1e6:.5f} MHz")
		try:
			if a.cmd == "lock":
				runs, start, prev = [], None, None
				for hz in frange(a.lo, a.hi, a.step):
					fd.tune(hz)
					ok = fd.locked()
					emit(f"{hz / 1e6:.4f}  {'lock' if ok else '-'}  {fd.rssi():.1f}")
					if ok and start is None:
						start = hz
					if not ok and start is not None:
						runs.append((start, prev))
						start = None
					prev = hz
				if start is not None:
					runs.append((start, prev))
				print("locks: " + (", ".join(f"{s / 1e6:g}-{e / 1e6:g} MHz" for s, e in runs) or "nowhere"))
			elif a.cmd == "rssi":
				for r in range(a.rounds):
					for g in gains:
						if g is not None:
							fd.wr(R_GAIN, g)
						for f in a.freqs:
							ok, avg, peak, nz = sample(fd, mhz(f), a.seconds)
							tag = "" if g is None else f"gain {g:04X}  "
							emit(f"{tag}{float(f):.5f}  {'lock' if ok else 'NO LOCK'}  rssi {avg:.1f} dBm  peak {peak:.1f}  noise {nz:.0f}")
			else:
				rows = []
				for hz in frange(a.lo, a.hi, a.step):
					ok, avg, peak, nz = sample(fd, hz, a.seconds, settle=0.03)
					rows.append((peak, avg, nz, ok, hz))
					sys.stdout.write(f"\r{hz / 1e6:.4f} MHz {peak:.1f} dBm   ")
					sys.stdout.flush()
				print()
				floor = sorted(r[1] for r in rows)[len(rows) // 2]
				print(f"median {floor:.1f} dBm; strongest:")
				for peak, avg, nz, ok, hz in sorted(rows, reverse=True)[:a.top]:
					emit(f"{hz / 1e6:.5f}  peak {peak:.1f}  avg {avg:.1f}  +{avg - floor:.1f} dB  noise {nz:.0f}{'' if ok else '  NO LOCK'}")
		except KeyboardInterrupt:
			print()
		finally:
			# back where the radio was, in its order: idle, band words, frequency, bandwidth, state
			fd.wr(R_STATE, 0)
			if fd.setup == "A":
				fd.wr(R_BAND1A, saved[R_BAND1A])
			fd.wr(R_BAND40, saved[R_BAND40])
			fd.wr(R_F_LO, saved[R_F_LO])
			fd.wr(R_F_HI, saved[R_F_HI])
			fd.wr(R_BW, saved[R_BW])
			fd.wr(R_GAIN, saved[R_GAIN])
			if fd.setup == "B" and saved[R_STATE] == RX_ON:
				fd.wr(R_STATE, 0x0200)
			fd.wr(R_STATE, saved[R_STATE])
			print("FD6818 put back; change channel once to be sure the radio retunes")
	if out:
		out.close()


if __name__ == "__main__":
	try:
		main()
	except DebugLinkError as e:
		sys.exit(f"dm32_rf_sweep: {e}")
