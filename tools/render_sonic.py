#!/usr/bin/env python3
"""
Sonic the Hedgehog 5-frame run cycle generator for mario-hub75.

Authors a 32x32 5-frame Sonic run cycle (scaled 2x = 64x64 on the HUB75 panel)
and emits:
  - assets/sonic_run.png    (160x32 native 5-frame RGBA sprite sheet)
  - sonic_preview.png       (upscaled 5-frame strip preview on dark background)
  - include/sonic_sprites.h (RGB565 palette + indexed pixel arrays for ESP32)

Run: python3 tools/render_sonic.py
"""

import os
from PIL import Image

# Classic 16-bit Genesis Sonic palette (vivid on HUB75 LED matrices)
PALETTE = {
    ".": None,              # transparent (off / black on matrix)
    "B": (24, 96, 240),     # Sonic royal blue
    "D": (12, 44, 152),     # deep blue shade
    "L": (84, 172, 255),    # light blue highlight
    "S": (252, 192, 136),   # warm peach skin (muzzle, belly, ear, arms)
    "T": (208, 132, 76),    # peach shadow / smile accent
    "W": (255, 255, 255),   # white (eyes, gloves, socks, shoe stripe)
    "G": (176, 188, 208),   # light gray (glove / eye / sock / nose highlight)
    "K": (8, 8, 12),        # near-black (eye pupils)
    "N": (52, 60, 80),      # dark slate (pointy nose, visible on black LEDs)
    "R": (236, 24, 24),     # iconic red sneakers
    "M": (148, 12, 16),     # dark red shoe shade / sole
    "Y": (252, 212, 32),    # gold sneaker buckle
}

PALETTE_KEYS = list(PALETTE.keys())
SIZE = 32

# Head variants:
# HEAD_A = standard swept quills
# HEAD_B = quills lifted 1px on airborne frames for lively secondary motion
HEAD_A = [
    "................................",  # 00
    ".............BB...BB............",  # 01
    "............BSBB.BBLB...........",  # 02
    ".........LLLBSBBBBBBBB..........",  # 03
    "......LLLBBBBBBBBLLBBBB.........",  # 04
    "....LLBBBBBBBBBBBBBBBBBB........",  # 05
    "..LLBBBBBBBBBBBBBBWWBBWW........",  # 06
    ".LBBBBBBBBBBBBBBBWWWGWWWG.......",  # 07
    "..DDDDDBBBBBBBBBBWWKWWKWW.......",  # 08
    "......LBBBBBBBBBBWWKWWKWW.......",  # 09
    "...LLLBBBBBBBBBBBWWKWWKWW.......",  # 10
    "..LBBBBBBBBBBBBBBWWWWWWWSGNN....",  # 11
    "...DDDDDBBBBBBBBSSSWWSSSSNNN....",  # 12
    ".......LBBBBBBBSSSSSSSSSTS......",  # 13
    ".....LLBBBBBBBBSSSSSSTTS........",  # 14
    ".....DBBBBBBBBBBSSSSSSSS........",  # 15
    ".......DDDDDBBBBBBBTTTT.........",  # 16
]

HEAD_B = [
    "................................",  # 00
    ".............BB...BB............",  # 01
    ".........LLLBSBB.BBLB...........",  # 02
    "......LLLBBBBSBBBBBBBB..........",  # 03
    "....LLBBBBBBBBBBBLLBBBB.........",  # 04
    "..LLBBBBBBBBBBBBBBBBBBBB........",  # 05
    ".LBBBBBBBBBBBBBBBBWWBBWW........",  # 06
    "..DDDDDBBBBBBBBBBWWWGWWWG.......",  # 07
    ".....LLBBBBBBBBBBWWKWWKWW.......",  # 08
    "..LLLBBBBBBBBBBBBWWKWWKWW.......",  # 09
    ".LBBBBBBBBBBBBBBBWWKWWKWW.......",  # 10
    "..DDDDDBBBBBBBBBBWWWWWWWSGNN....",  # 11
    "......LBBBBBBBBBSSSWWSSSSNNN....",  # 12
    "....LLBBBBBBBBBSSSSSSSSSTS......",  # 13
    "....DBBBBBBBBBBSSSSSSTTS........",  # 14
    "......DDDDDBBBBBSSSSSSSS........",  # 15
    "..........DDBBBBBBBTTTT.........",  # 16
]

FRAMES = [
    # Frame 0: Wide stride — near leg forward, far leg pushing back; near arm back, far arm forward
    [
        *HEAD_A,
        ".........DDBBBBBBBSSS...........",  # 17
        "........DBBBBBBBBSSSSS..........",  # 18
        ".......DBBSBBBBBBSSSSSTTTW......",  # 19
        "......DBBSSBBBBBBSSSSS.GWW......",  # 20
        ".....WGWSSBBBBBBBSSST..GWW......",  # 21
        ".....WWG..DDBBBBBBB.............",  # 22
        ".........DDDBBB..BBBB...........",  # 23
        ".......DDDBB......BBBB..........",  # 24
        "......WGG..........BWW..........",  # 25
        "....MMWW............WWG.........",  # 26
        "...MMWRRR..........RRWWR........",  # 27
        "...MRWRRR..........RRWWRR.......",  # 28
        "....MMMM...........RRYRRR.......",  # 29
        "...................MMMMMM.......",  # 30
        "................................",  # 31
    ],
    # Frame 1: Passing low — front leg planted directly under torso, back leg tucked/lifting
    [
        *HEAD_A,
        ".........DDBBBBBBBSSS...........",  # 17
        "........DBBBBBBBBSSSSS..........",  # 18
        ".........DBBBBBBBSSSSS..........",  # 19
        "..........DBSSBBBSSSSS..........",  # 20
        "...........DBSSBBSSST...........",  # 21
        "...........DBBWWGGBB............",  # 22
        "..........DDBBWWGBB.............",  # 23
        "........DDDB...BBB..............",  # 24
        ".......WWG.....BBB..............",  # 25
        ".....MMWRR.....WWG..............",  # 26
        ".....MRWRR....RRWWR.............",  # 27
        "......MMM.....RRWWRR............",  # 28
        "..............RRYRRR............",  # 29
        "..............MMMMMM............",  # 30
        "................................",  # 31
    ],
    # Frame 2: Airborne scissor push-off — knee driving high forward, rear leg pushing back
    [
        *HEAD_B,
        ".........DDBBBBBBBSSS...........",  # 17
        "........DBBBBBBBBSSSSS..........",  # 18
        ".......DBBBBBBBBBSSSSSS.........",  # 19
        "......GWWBBBBBBBBSSSTSSWW.......",  # 20
        "......GWW.DDBBBBBBBB..WWG.......",  # 21
        "..........DBBB...BBBB.GG........",  # 22
        ".........DBBB.....BBBB..........",  # 23
        "........DBBB......WWGRR.........",  # 24
        ".......DBB.......RRWWRR.........",  # 25
        ".......WWG.......RRYRRR.........",  # 26
        "......MMWRR.......MMMM..........",  # 27
        ".....MMWRRR.....................",  # 28
        ".....MRMRR......................",  # 29
        "......MMM.......................",  # 30
        "................................",  # 31
    ],
    # Frame 3: Opposite wide stride — far leg reaching forward, near leg driving back; near arm forward
    [
        *HEAD_A,
        ".........DDBBBBBBBSSS...........",  # 17
        "........DBBBBBBBBSSSSS..........",  # 18
        ".......DBBBBBBBBBSSSSSS.........",  # 19
        "......TTTDBBBBBBBSSSSSSWW.......",  # 20
        ".....GWW..DDBBBBBSSST..WW.......",  # 21
        ".....GG....DDBBBBBBB...GG.......",  # 22
        ".........BBB....DDDD............",  # 23
        ".......BBBB......DDDD...........",  # 24
        "......BWW..........DDW..........",  # 25
        ".....WWG............WWG.........",  # 26
        "....RRWWR..........MRWMR........",  # 27
        "....RRWWRR.........MRWMRR.......",  # 28
        ".....RRYRRR........MRMRRR.......",  # 29
        "......MMMM..........MMMM........",  # 30
        "................................",  # 31
    ],
    # Frame 4: High-speed gather — rear leg sweeping forward beneath torso into Frame 0
    [
        *HEAD_B,
        ".........DDBBBBBBBSSS...........",  # 17
        "........DBBBBBBBBSSSSS..........",  # 18
        ".........DBBBBBBBSSSSS..........",  # 19
        "........DBBSBBBBBSSSSS..........",  # 20
        ".........DBBSSBBBSSST...........",  # 21
        "..........DDBBWGGBBB............",  # 22
        "...........DBBWWBBBB............",  # 23
        "..........BBB...BBBB............",  # 24
        "........WWGR.....BWW............",  # 25
        ".......RRWWRR....WWG............",  # 26
        ".......RRYRRR...MRWMR...........",  # 27
        "........MMMM....MRWMRR..........",  # 28
        "................MRMRRR..........",  # 29
        ".................MMMM...........",  # 30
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
        "// AUTO-GENERATED by tools/render_sonic.py -- edit that file, not this.",
        "#include <stdint.h>",
        "",
        f"#define SONIC_W {SIZE}",
        f"#define SONIC_H {SIZE}",
        f"#define SONIC_FRAMES {len(FRAMES)}",
        "",
        "// RGB565 palette; index 0 = transparent (rendered as black/off)",
        "static const uint16_t SONIC_PALETTE[] = {",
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
    lines.append("static const uint8_t SONIC_DATA[SONIC_FRAMES][SONIC_H][SONIC_W] = {")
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
    emit_spritesheet(os.path.join(root, "assets", "sonic_run.png"))
    emit_preview(os.path.join(root, "sonic_preview.png"))
    emit_header(os.path.join(root, "include", "sonic_sprites.h"))
