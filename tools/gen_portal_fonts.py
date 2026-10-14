#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Шрифты панели для предпросмотра на портале.

Конструктор экранов рисует экран в браузере так же, как прошивка: теми же
пиксельными шрифтами. Скрипт переводит шрифты GFX (lib/pixel-fonts/src/*.h)
в модуль TypeScript.

    python3 tools/gen_portal_fonts.py <путь к fonts.g.ts>
"""
import re
import sys
from pathlib import Path

FONTS = ["BusyTiny", "BusyRegular5", "BusyCondensed7", "BusyRegular7", "BusyRegular9", "BusyBold7", "BusyBold10", "BusySuperscript7"]
SRC = Path(__file__).resolve().parent.parent / "lib" / "pixel-fonts" / "src"


def parse(name: str) -> str:
    text = (SRC / f"{name}.h").read_text()
    bitmaps = re.search(rf"{name}Bitmaps\[\] PROGMEM = \{{(.*?)\}};", text, re.S).group(1)
    data = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", bitmaps)]
    glyphs_src = re.search(rf"{name}Glyphs\[\] PROGMEM = \{{(.*?)\n\}};", text, re.S).group(1)
    glyphs = [[int(v) for v in g.split(",")] for g in re.findall(r"\{([^{}]*)\}", glyphs_src)]
    first, last, advance = re.search(
        rf"GFXfont {name} PROGMEM = \{{.*?,\s*(\d+),\s*(\d+),\s*(\d+)\s*\}};", text, re.S
    ).groups()
    rows = ",".join("[" + ",".join(map(str, g)) + "]" for g in glyphs)
    return (
        f"export const {name}: PixelFont = {{\n"
        f"  first: {first}, last: {last}, yAdvance: {advance},\n"
        f"  bitmap: [{','.join(map(str, data))}],\n"
        f"  // [bitmapOffset, width, height, xAdvance, xOffset, yOffset]\n"
        f"  glyphs: [{rows}],\n"
        f"}};\n"
    )


def main() -> None:
    out = Path(sys.argv[1])
    parts = [
        "// Сгенерировано idryer-pixel/tools/gen_portal_fonts.py — не править руками.\n"
        "// Пиксельные шрифты панели iDryer Pixel для предпросмотра экранов.\n"
        "// Шрифты BUSY © Flipper FZCO, лицензия SIL OFL 1.1; основаны на Ark Pixel Font (TakWolf).\n\n"
        "export interface PixelFont {\n"
        "  first: number;\n  last: number;\n  yAdvance: number;\n"
        "  bitmap: number[];\n  glyphs: number[][];\n}\n"
    ]
    parts += [parse(name) for name in FONTS]
    out.write_text("\n".join(parts))
    print(f"{out}: {len(FONTS)} fonts")


if __name__ == "__main__":
    main()
