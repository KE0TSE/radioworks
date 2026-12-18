// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// PA select pins are specified; calibration and safe RF output remain unverified.
static const band_t bands[] = {
	{ 136000000, 174000000, true },
	{ 400000000, 480000000, true },
#if CONFIG_AM_RX
	{ 108000000, 136000000, false },
#endif
#if CONFIG_BCAST_FM
	{ 65000000, 108000000, false },
#endif
#if CONFIG_RX_EXT
	{ 16000000, 65000000, false },
	{ 174000000, 400000000, false },
	// Receive only past the rated bands, while the user turns it on (hardware-dm36.md 8). Keep these last.
	// KE0TSE: 700 / 800 MHz receive (the shared radio code runs full gain from 740 MHz). No DM-36 has been
	// measured, so each range is the part where the FD6818 locks on both of its RF sections (rf-fd6818.md): to 584 MHz
	// (set-up B locks to 585) and from 761 MHz (set-up A locks from 759-760.3). The US cellular bands stay out
	// (824-849 and 869-894 MHz, 47 CFR 15.121)
	{ 480000000, 584000000, false },
	{ 761000000, 823999999, false },
	{ 849000001, 868999999, false },
#endif
};
#define DM36_RX_EXT_COUNT	5	// the entries under CONFIG_RX_EXT (board_t.rx_ext_count)
