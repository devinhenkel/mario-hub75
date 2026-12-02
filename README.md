# mario-hub75

ESP32 + 64x64 HUB75 LED matrix showing an 8-bit Mario run cycle.

![preview](preview.png)

## Hardware

- ESP32 DevKit (classic ESP32 — the DMA library needs the I2S peripheral; S2/S3 need different flags)
- 64x64 HUB75 panel (HUB75-E connector, 1/32 scan)
- 5V power sized for the panel (a 64x64 at full white can pull ~4A; 2A is fine for Mario)
- **Tie GND of the ESP32 and panel together** — the #1 cause of "random garbage on the matrix"

## Wiring (defaults in src/main.cpp)

| Panel | ESP32 | | Panel | ESP32 |
|-------|-------|-|-------|-------|
| R1    | 25    | | A     | 23    |
| G1    | 26    | | B     | 19    |
| B1    | 27    | | C     | 5     |
| R2    | 14    | | D     | 17    |
| G2    | 12    | | E     | 18    |
| B2    | 13    | | LAT   | 4     |
| CLK   | 16    | | OE    | 15    |

E (18) is **required** for 64x64 panels. If your wiring differs, edit the pin
defines at the top of `src/main.cpp` only.

## Build & flash

```bash
cd mario-hub75
pio run -t upload && pio device monitor
```

Requires PlatformIO (`pip install platformio` or the VS Code extension).

## Editing the sprites

The art lives in `tools/render_sprites.py` as ASCII art — the header is generated:

```bash
python3 tools/render_sprites.py   # regenerates include/sprites.h + preview.png
```

`preview.png` shows exactly what the panel will render. Tweak frames there, not
in the generated `.h`.

Tuning knobs in `src/main.cpp`:
- `FRAME_MS` — animation speed (110ms ≈ brisk run)
- `SPRITE_SCALE` — 3 = 48px sprite centered on the 64px panel
- `setBrightness8()` — panel brightness (these get *bright*)
- Ghosting/one-pixel-shift issues: flip `mxconfig.ihs` / `mxconfig.clkphase`

## Roadmap: folder-of-images player

The end goal is pointing the ESP32 at a folder of images and cycling them.
Planned path, in order:

1. **Storage**: mount SD card (SPI, or the ESP32's built-in SD slot on some boards)
   via the standard `SD`/`SPI` library. SD is better than LittleFS for "drop in
   a folder of images."
2. **Decoding**: BMPs (64x64, 24-bit) decode with trivial code and no extra
   library — start there. PNG/JPEG via `PNGdec` / `JPEGDEC` (bitbank2) once BMP works.
3. **Playback**: walk the folder with `Dir`, sort names, load → draw → delay →
   next. Crossfade or wipe between images for style.
4. **Nice-to-haves**: auto-refresh on SD re-insert (re-scan folder), a
   `config.txt` on the card for frame rate, and WebWiFi upload later if it earns it.

The `drawSpriteFrame()` pattern (fill rects from a buffer) generalizes directly
to drawing a decoded 64x64 image — the matrix push code won't need to change.
