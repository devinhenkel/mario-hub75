#!/usr/bin/env python3
"""
Kirby 5-frame run cycle generator for mario-hub75.

Authors a 32x32 5-frame Kirby run cycle (scaled 2x = 64x64 on the HUB75 panel)
and emits:
  - assets/kirby_run.png    (160x32 native 5-frame RGBA sprite sheet)
  - kirby_preview.png       (upscaled 5-frame strip preview on dark background)
  - include/kirby_sprites.h (RGB565 palette + indexed pixel arrays for ESP32)

Run: python3 tools/render_kirby.py
"""

import os
from PIL import Image

# Classic SNES / Super Star Kirby palette (vivid on HUB75 LED matrices)
PALETTE = {
    ".": None,              # transparent (off / black on matrix)
    "P": (252, 148, 188),   # Kirby bubblegum pink
    "L": (255, 208, 228),   # soft light-pink highlight
    "S": (212, 84, 136),    # deep pink body shade / arm crease
    "C": (248, 72, 112),    # rosy cheek blush
    "W": (255, 255, 255),   # crisp white eye shine
    "K": (12, 12, 20),      # dark eye core
    "B": (32, 104, 244),    # iconic blue lower iris
    "M": (164, 20, 64),     # open mouth interior
    "R": (228, 24, 68),     # plump red-magenta shoes
    "H": (255, 108, 132),   # shoe toe highlight
    "D": (132, 12, 44),     # dark red shoe shade / back shoe
}

PALETTE_KEYS = list(PALETTE.keys())
SIZE = 32

FRAMES = [
    # Frame 0: Wide stride — front shoe forward, back shoe kicked behind; near arm back, far arm ahead
    [
        "................................",  # 00
        "................................",  # 01
        "................................",  # 02
        "................................",  # 03
        "................................",  # 04
        "................................",  # 05
        ".............PPPPPP.............",  # 06
        "..........PPPLLLLPPPPP..........",  # 07
        ".........PPLLPPPPPPPPPP.........",  # 08
        "........PLLPPPPPPPPPPPPP........",  # 09
        ".......PLPPPPPPPPWKPPWKPP.......",  # 10
        ".......PLPPPPPPPPWKPPWKPP.......",  # 11
        ".......PPPPPPPPPPKKPPKKPP.......",  # 12
        ".......PPPPPPPPPPKKPPKKPP.......",  # 13
        ".....LPPPPPPPPPPPBBPPBBPPSS.....",  # 14
        "....LPPPSPPPPPPCCPPPPPPCCPPSS...",  # 15
        "....PPPSPPPPPPPPPPPMMPPPPPPPSS..",  # 16
        ".....SSSPPPPPPPPPPPMCPPPPPPSS...",  # 17
        ".......SPPPPPPPPPPPPPPPPPP......",  # 18
        ".......SSPPPPPPPPPPPPPPPS.......",  # 19
        "........SSSPPPPPPPPPPPSS........",  # 20
        "......DDD.SSSSPPPPPPSSS.........",  # 21
        "....DDRRR...SSSSSSSSSRRH........",  # 22
        "...DDRRRR...........RRRRHH......",  # 23
        "...DRRRR............RRRRRRR.....",  # 24
        "....DDDD............RRRRRRR.....",  # 25
        ".....................DDDDD......",  # 26
        "................................",  # 27
        "................................",  # 28
        "................................",  # 29
        "................................",  # 30
        "................................",  # 31
    ],
    # Frame 1: Passing low / cute squash — front shoe planted under body, back shoe tucked behind
    [
        "................................",  # 00
        "................................",  # 01
        "................................",  # 02
        "................................",  # 03
        "................................",  # 04
        "................................",  # 05
        "................................",  # 06
        "............PPPPPPPP............",  # 07
        ".........PPPLLLLPPPPPP..........",  # 08
        "........PPLLPPPPPPPPPPPP........",  # 09
        ".......PLLPPPPPPPPPPPPPPP.......",  # 10
        "......PLPPPPPPPPPWKPPWKPP.......",  # 11
        "......PLPPPPPPPPPWKPPWKPP.......",  # 12
        "......PPPPPPPPPPPKKPPKKPP.......",  # 13
        "......PPPPPPPPPPPKKPPKKPP.......",  # 14
        "......PPPPPPPPPPPBBPPBBPP.......",  # 15
        "......PPPPPPPPPCCPPPPPPCCP......",  # 16
        "......SPPLPPPPPPPPPMMPPPPP......",  # 17
        ".......SPPPPSPPPPPPMCPPPPP......",  # 18
        ".......SSPPPSPPPPPPPPPPPPS......",  # 19
        "........SSSPPPPPPPPPPPPSS.......",  # 20
        "......DDD.SSSSPPPPPPSSS.........",  # 21
        ".....DRRRR..SSSSSSSSSS..........",  # 22
        ".....DRRRR.....RRRRHH...........",  # 23
        "......DDD.....RRRRRRHH..........",  # 24
        "..............RRRRRRRR..........",  # 25
        "...............DDDDDD...........",  # 26
        "................................",  # 27
        "................................",  # 28
        "................................",  # 29
        "................................",  # 30
        "................................",  # 31
    ],
    # Frame 2: Bouncy airborne hop! — body lifted high, joyful raised arms, feet mid-air
    [
        "................................",  # 00
        "................................",  # 01
        "................................",  # 02
        "................................",  # 03
        "................................",  # 04
        ".............PPPPPP.............",  # 05
        "..........PPPLLLLPPPPP..........",  # 06
        ".........PPLLPPPPPPPPPP.........",  # 07
        "........PLLPPPPPPPPPPPPP........",  # 08
        ".......PLPPPPPPPPWKPPWKPP.......",  # 09
        ".....LPPPSPPPPPPPWKPPWKPPSS.....",  # 10
        "....LPPPSPPPPPPPPKKPPKKPPPSS....",  # 11
        "....PPPPPPPPPPPPPKKPPKKPPPSS....",  # 12
        ".....SSPPPPPPPPPPBBPPBBPPSS.....",  # 13
        ".......PPPPPPPPCCPPPPPPCCPP.....",  # 14
        ".......PPPPPPPPPPPPMMPPPPP......",  # 15
        ".......SPPPPPPPPPPPMCPPPP.......",  # 16
        "........SSPPPPPPPPPPPPPP........",  # 17
        ".........SSSPPPPPPPPPSS.........",  # 18
        "..........SSSSPPPPPPSS..........",  # 19
        ".........DD..SSSSSSSS.RRHH......",  # 20
        ".......DDRRR.........RRRRHH.....",  # 21
        "......DDRRRR.........RRRRRRR....",  # 22
        "......DRRRR...........DDDDD.....",  # 23
        ".......DDD......................",  # 24
        "................................",  # 25
        "................................",  # 26
        "................................",  # 27
        "................................",  # 28
        "................................",  # 29
        "................................",  # 30
        "................................",  # 31
    ],
    # Frame 3: Opposite wide stride — far shoe forward, near shoe kicking back; near arm pumped forward
    [
        "................................",  # 00
        "................................",  # 01
        "................................",  # 02
        "................................",  # 03
        "................................",  # 04
        "................................",  # 05
        ".............PPPPPP.............",  # 06
        "..........PPPLLLLPPPPP..........",  # 07
        ".........PPLLPPPPPPPPPP.........",  # 08
        "........PLLPPPPPPPPPPPPP........",  # 09
        ".......PLPPPPPPPPWKPPWKPP.......",  # 10
        ".......PLPPPPPPPPWKPPWKPP.......",  # 11
        ".....SSPPPPPPPPPPKKPPKKPP.......",  # 12
        "....SSSPPPPPPPPPPKKPPKKPP.......",  # 13
        "....SSPPPPPPPPPPPBBPPBBPP.......",  # 14
        "......PPPPPPPPPCCPPPPPPCCPP.....",  # 15
        ".......PPPPPPPPPPPPMMPPPPLLP....",  # 16
        ".......PPPPPPPPPPPPMCPPPSPPP....",  # 17
        ".......SPPPPPPPPPPPPPPPPSPP.....",  # 18
        "........SSPPPPPPPPPPPPPPSS......",  # 19
        ".........SSSPPPPPPPPPPPSS.......",  # 20
        "......RRH..SSSSPPPPPPSSS........",  # 21
        "....RRRRHH...SSSSSSSSSDDD.......",  # 22
        "...RRRRRRR...........DDRRR......",  # 23
        "...RRRRRRR...........DDRRRR.....",  # 24
        "....DDDDD.............DRRR......",  # 25
        ".......................DDD......",  # 26
        "................................",  # 27
        "................................",  # 28
        "................................",  # 29
        "................................",  # 30
        "................................",  # 31
    ],
    # Frame 4: Fast gather / mid-air transition — rear shoe sweeping forward into Frame 0
    [
        "................................",  # 00
        "................................",  # 01
        "................................",  # 02
        "................................",  # 03
        "................................",  # 04
        "................................",  # 05
        ".............PPPPPP.............",  # 06
        "..........PPPLLLLPPPPP..........",  # 07
        ".........PPLLPPPPPPPPPP.........",  # 08
        "........PLLPPPPPPPPPPPPP........",  # 09
        ".......PLPPPPPPPPWKPPWKPP.......",  # 10
        ".......PLPPPPPPPPWKPPWKPP.......",  # 11
        ".......PPPPPPPPPPKKPPKKPP.......",  # 12
        ".......PPPPPPPPPPKKPPKKPP.......",  # 13
        ".......PPPPPPPPPPBBPPBBPP.......",  # 14
        ".....LPPPPPPPPPCCPPPPPPCC.......",  # 15
        "....LPPPSPPPPPPPPPPMMPPPPP......",  # 16
        "....PPPSPPPPPPPPPPPMCPPPP.......",  # 17
        ".....SSSPPPPPPPPPPPPPPPP........",  # 18
        "........SSPPPPPPPPPPPPPS........",  # 19
        ".........SSSPPPPPPPPPSS.........",  # 20
        "..........SSSSPPPPPPSS..........",  # 21
        ".........RRHH.SSSSSS.DDD........",  # 22
        "........RRRRHH......DDRRR.......",  # 23
        "........RRRRRR......DDRRRR......",  # 24
        ".........DDDD........DDDD.......",  # 25
        "................................",  # 26
        "................................",  # 27
        "................................",  # 28
        "................................",  # 29
        "................................",  # 30
        "................................",  # 31
    ],
]


def validate():
    for i, frame in enumerate(FRAMES):
        assert len(frame) == SIZE, f"frame {i}: {len(frame)} rows (expected {SIZE})"
        for r, row in enumerate(frame):
            assert len(row) == SIZE, f"frame {i} row {r}: {len(row)} cols (expected {SIZE})"
            bad = [c for c in row if c not in PALETTE]
            assert not bad, f"frame {i} row {r}: invalid chars {bad}"


def emit_spritesheet(path):
    """Write a native 160x32 RGBA PNG sprite sheet (5 frames of 32x32)."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img = Image.new("RGBA", (SIZE * len(FRAMES), SIZE), (0, 0, 0, 0))
    for i, frame in enumerate(FRAMES):
        for y, row in enumerate(frame):
            for x, ch in enumerate(row):
                rgb = PALETTE[ch]
                if rgb is not None:
                    img.putpixel((i * SIZE + x, y), (*rgb, 255))
    img.save(path)
    print(f"wrote {path} ({img.width}x{img.height})")


def emit_preview(path, scale=8):
    """Write an upscaled horizontal 5-frame preview strip."""
    gap = 2
    w = (SIZE * len(FRAMES) + gap * (len(FRAMES) - 1)) * scale
    h = SIZE * scale
    img = Image.new("RGBA", (w, h), (24, 24, 28, 255))
    for i, frame in enumerate(FRAMES):
        x_off = i * (SIZE + gap) * scale
        for y, row in enumerate(frame):
            for x, ch in enumerate(row):
                rgb = PALETTE[ch]
                rgba = (0, 0, 0, 255) if rgb is None else (*rgb, 255)
                for dy in range(scale):
                    for dx in range(scale):
                        img.putpixel((x_off + x * scale + dx, y * scale + dy), rgba)
    img.save(path)
    print(f"wrote {path} ({img.width}x{img.height})")


def emit_header(path):
    """Emit RGB565 palette and palette-indexed frame arrays for ESP32."""
    lines = [
        "#pragma once",
        "// AUTO-GENERATED by tools/render_kirby.py -- edit that file, not this.",
        "#include <stdint.h>",
        "",
        f"#define KIRBY_W {SIZE}",
        f"#define KIRBY_H {SIZE}",
        f"#define KIRBY_FRAMES {len(FRAMES)}",
        "",
        "// RGB565 palette; index 0 = transparent (rendered as black/off)",
        "static const uint16_t KIRBY_PALETTE[] = {",
    ]
    for name in PALETTE_KEYS:
        c = PALETTE[name]
        if c is None:
            lines.append(f"    0x0000,  // '{name}' transparent")
        else:
            r, g, b = c
            v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            lines.append(f"    0x{v:04X},  // '{name}'")
    lines.append("};")
    lines.append("")
    lines.append(f"// {SIZE}x{SIZE} frames, one palette index per pixel")
    lines.append("static const uint8_t KIRBY_DATA[KIRBY_FRAMES][KIRBY_H][KIRBY_W] = {")
    for frame in FRAMES:
        lines.append("    {")
        for row in frame:
            indices = ", ".join(str(PALETTE_KEYS.index(c)) for c in row)
            lines.append("        {" + indices + "},")
        lines.append("    },")
    lines.append("};")
    with open(path, "w") as fh:
        fh.write("\n".join(lines) + "\n")
    print(f"wrote {path}")


if __name__ == "__main__":
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    validate()
    emit_spritesheet(os.path.join(root, "assets", "kirby_run.png"))
    emit_preview(os.path.join(root, "kirby_preview.png"))
    emit_header(os.path.join(root, "include", "kirby_sprites.h"))
