# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""Check the actual indexed Home image across all eight tactical palettes."""
from pathlib import Path
import subprocess
import tempfile
import zlib


def pixel_reader(png):
    # sim/ui_png.c emits one unfiltered RGB scanline per row at scale 1.
    width = int.from_bytes(png[16:20], "big")
    offset = 8
    data = bytearray()
    while offset < len(png):
        size = int.from_bytes(png[offset:offset + 4], "big")
        if png[offset + 4:offset + 8] == b"IDAT":
            data.extend(png[offset + 8:offset + 8 + size])
        offset += size + 12
    rows = zlib.decompress(data)
    pitch = width * 3 + 1
    assert not any(rows[::pitch])

    def pixel(x, y):
        start = y * pitch + 1 + 3 * x
        return rows[start:start + 3]

    return pixel


def check(geometry, theme, output):
    script = f"theme:dark style:modern dualstyle:pro2 field:{theme} dualkey wait:3000"
    subprocess.run(["./uiSimMm", "--geom", geometry, "--scale", "1", "--script", script,
                    "--out", str(output)], check=True, stdout=subprocess.DEVNULL)
    pixel = pixel_reader(output.read_bytes())
    tall = "x320" in geometry
    x, y = (0, 23) if tall else (2, 13)
    edge = pixel(x, y + 6)
    assert edge == pixel(x + 12, y), (geometry, theme, "corner")
    assert edge != pixel(x + 1, y + 6), (geometry, theme, "border width")
    if tall:	# the boxes reach both edges of the visible screen, on every row between their corners
        right = (220 if "i" in geometry else 240) - 1
        assert all(pixel(i, y + 40) == edge for i in (0, right)), (geometry, theme, "full width")
    # The entire header rule stays one color even on camouflage themes.
    rule = y + (24 if tall else 15)
    assert all(pixel(i, rule) == pixel(16, rule) for i in range(16, 138)), (geometry, theme, "rule")
    assert pixel(18, rule) != pixel(18, rule + 1), (geometry, theme, "rule contrast")


def check_card(geometry, theme, output, dual, tx):
    width, height = (220, 310) if "i" in geometry else (240, 320)
    action = "pttdown" if tx else "rx:9991236,91,g wait:1600"
    watch = "dualkey wait:3000 tune:a" if dual else "wait:3000"
    script = f"theme:dark style:modern dualstyle:pro2 field:{theme} {watch} {action}"
    subprocess.run(["./uiSimMm", "--geom", geometry, "--scale", "1", "--script", script,
                    "--out", str(output)], check=True, stdout=subprocess.DEVNULL)
    pixel = pixel_reader(output.read_bytes())
    case = geometry, theme, dual, tx
    edge, panel = pixel(0, 0), pixel(1, 40)
    assert edge != panel, case
    assert all(pixel(x, y) == edge for x in (0, width - 1) for y in range(height)), case
    assert all(pixel(x, height - 1) == edge for x in range(width)), case
    rule = 146 if tx else height - 89
    assert pixel(8, rule) != panel, case
    assert all(pixel(x, rule) == pixel(8, rule) for x in range(8, width - 8)), case
    if not tx:
        # The sample caller has a two-line directory suffix.
        mid = (156 + rule) // 2
        for top, bottom in ((156, mid), (mid, rule)):
            assert any(pixel(x, y) != panel for y in range(top, bottom)
                       for x in range(8, width - 8)), case


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        for geometry in ('240x320i10x5', '240x320'):
            for theme in range(1, 9):
                check(geometry, theme, Path(tmp) / "screen.png")
            for theme in range(9):
                for dual in (False, True):
                    for tx in (False, True):
                        check_card(geometry, theme, Path(tmp) / "screen.png", dual, tx)
            print(geometry, "8 tactical Home and 36 full-screen caller cases passed")
