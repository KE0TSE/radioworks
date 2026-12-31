# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# USRP's 8 kHz 16-bit PCM (128 kbit/s plus headers) doesn't fit the 115200 baud host port, the radio's only IP link
# (PPP, ppp.md 6): on the bench 81 of 180 frames of a call got out
CONFIG_NET_USRP ?= n
# KE0TSE: main RAM. The DM-36 keeps the cold state (RFOUNDRY_COLD_RAM: the 4 KB storage sector buffer and the 2 KB CPS
# request, 6,144 B) in main RAM until its modem SRAM is checked (memory.ld), where the shared board config expects it in
# modem SRAM. Its smaller RTOS heap gives back 3,456 B (freertos_board.h), so with the shared features on it needs about
# 2.5 KB more main RAM, and the shared config has little to spare. Two TCP connections (about 1.5 KB) and no satellite tracking (about
# 1.3 KB: no GPS here for its passes) make that room. If the link still runs out of RAM, the next to go is SNMP
CONFIG_SATELLITE_TLE ?= n
TCP_CONNS ?= 2
# KE0TSE: the RF chip's noise reaches the speaker amplifier in digital receive (hardware-dm36.md 9.7)
CONFIG_HISS_MUTE ?= $(CONFIG_DMR)
FULL_CALLER := 0
include boards/dm32/config.mk
# No GPS leaves room for French, which the shared settings leave out
MAXIMAL_SKIP := $(filter-out LANG_FR LANG_DEFAULT_FR,$(MAXIMAL_SKIP))
CONFIG_VIBRATE ?= n
BOARD_NOT_WRITTEN += VIBRATE # the motor is held off at boot
CONFIG_GPS ?= n
BOARD_UNSUPPORTED += GPS # no GPS module in the photos or manual
BOARD_UNSUPPORTED += GPS_SKY # no GPS receiver
CONFIG_DMR_CONTROL_STATION ?= n
BOARD_UNSUPPORTED += DMR_CONTROL_STATION # control station mode is the USB network adapter's; no USB data port
BOARD_NOT_WRITTEN += NET_USRP # USRP needs 155 kbit/s (mu-law 91); the 115200 baud PPP link carried 72 kbit/s
BOARD_UNSUPPORTED += NAND_STORAGE # 16 MiB SPI NOR data flash
BOARD_UNSUPPORTED += SPEAKER_SELECT	# one speaker, in the radio
BOARD_NOT_WRITTEN += VOX # the board has no microphone level hook
BOARD_NOT_WRITTEN += AUDIO_PROBE # the board has no audio tap hook
