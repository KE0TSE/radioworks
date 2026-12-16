#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Copy portable DM-32UV operating preferences over its normal programming cable.

    python tools/clone_settings.py export prefs.json --port COM4
    python tools/clone_settings.py import prefs.json --port COM5

Install pyserial. If build/current is absent, use --client-dir to point at the
directory containing rfoundry_debug.py from the RadioFoundry programming kit.
The CPS handles channels, contacts and zones separately. The display theme is not
copied: this firmware has no wire setting for it (SETTING id 39 is the handset speaker).

From DM32-nxdn-p25 (lyra XE1POC), GPL-3.0-or-later.
"""
import argparse
import json
from pathlib import Path
import sys

FORMAT = "dm32-operating-settings/1"
# Values use the published RADIO SETTING wire IDs/ranges and VIEW features fields.
LIMITS = {
    "tot_s": 65535, "tot_warn_s": 255, "bcl": 2, "roger_beep": 2, "tx_inhibit": 1,
    "scan_resume": 2, "scan_hold_s": 255, "scan_delay_ms": 65535, "scan_dwell_ms": 65535,
    "scan_priority": 1, "beep_level": 100, "key_beep": 1, "dual_delay_ms": 10000,
    "vox": 2, "vox_level": 10, "vox_tail_ms": 65535, "rx_save": 3,
    "rx_save_idle_s": 65535, "battery_off_s": 65535, "reply_s": 255,
}
ENUMS = {"bcl": ("off", "carrier", "wrong_tone"), "scan_resume": ("time", "carrier", "stop"),
         "vox": ("off", "channel", "all")}


def validate(values):
    if not isinstance(values, dict):
        raise ValueError("Incomplete or unknown settings in profile")
    values = {k: v for k, v in values.items() if k != "theme"}   # profiles from DM32-nxdn-p25 may carry one
    if values.keys() != LIMITS.keys():
        raise ValueError("Incomplete or unknown settings in profile")
    for key, limit in LIMITS.items():
        value = values[key]
        if type(value) is not int or not 0 <= value <= limit or (key == "reply_s" and 30 < value < 255):
            raise ValueError(f"Invalid {key}: {value!r}")
    return values


def read_preferences(link):
    board = link.version().get("board", "").lower()
    if board not in ("dm32", "dm-32uv", "baofeng dm-32uv"):
        raise ValueError(f"Expected DM-32UV, found {board!r}")
    view = link.view(["features", "storage"])
    values = {}
    for name in LIMITS:
        value = view["set." + name]
        if name in ENUMS:
            values[name] = ENUMS[name].index(value)
        else:
            values[name] = 255 if name == "reply_s" and value == "codeplug" else int(value)
    return validate(values)


def restore(link, values):
    before = read_preferences(link)
    # Apply VOX enable after sensitivity and delay. A profile can be reapplied after a cable disconnect.
    values = validate(values)
    order = [k for k in values if k != "vox"] + ["vox"]
    for name in order:
        if before.get(name) != values[name]:
            # The stock programming-kit client also accepts numeric wire IDs.
            link.setting(name, values[name])
    actual = read_preferences(link)
    mismatch = [k for k in values if actual.get(k) != values[k]]
    if mismatch:
        raise ValueError("Radio did not retain: " + ", ".join(mismatch))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("action", choices=["export", "import"])
    parser.add_argument("file", type=Path)
    parser.add_argument("--port", required=True)
    local = Path(__file__).resolve().parent
    client = local if (local / "rfoundry_debug.py").is_file() else local.parent / "build/current/tools"
    parser.add_argument("--client-dir", type=Path, default=client)
    args = parser.parse_args()
    if args.action == "import":
        doc = json.loads(args.file.read_text(encoding="utf-8"))
        if doc.get("format") != FORMAT:
            parser.error("Unsupported DM32 settings profile")
        values = validate(doc.get("settings"))
    sys.path.insert(0, str(args.client_dir))
    from rfoundry_debug import DebugLink
    with DebugLink(port=args.port) as link:
        if args.action == "export":
            profile = {"format": FORMAT, "settings": read_preferences(link)}
            with args.file.open("x", encoding="utf-8") as output:
                json.dump(profile, output, indent=2)
                output.write("\n")
        else:
            restore(link, values)
    print("Preferences exported" if args.action == "export" else "Preferences applied and verified")


if __name__ == "__main__":
    main()
