# mario-hub75

ESP32 / ESP32-S3 + 64x64 HUB75 LED matrix showing an 8-bit Mario run cycle.

![preview](preview.png)

## Hardware

- Waveshare ESP32-S3-RGB-Matrix driver board, or a classic ESP32 DevKit
- 64x64 HUB75 panel (HUB75-E connector, 1/32 scan)
- 5V power sized for the panel (a 64x64 at full white can pull ~4A; 2A is fine for Mario)
- On a classic ESP32, **tie GND of the ESP32 and panel together** — the #1 cause
  of "random garbage on the matrix"

## Waveshare ESP32-S3-RGB-Matrix

Connect the panel to the board's integrated 16-pin HUB75 connector and use a
stable 5V external panel supply. PlatformIO's Waveshare environment configures
the board's 32MB octal flash and 16MB octal PSRAM with the required `opi_opi`
memory mode.

Build and flash it explicitly with:

```bash
pio run -e waveshare_esp32_s3_rgb_matrix -t upload
pio device monitor
```

It is also the default PlatformIO environment. If the USB port is not
recognized, hold **BOOT** while pressing and releasing **RESET**, then release
**BOOT** and retry the upload.

## Classic ESP32 wiring (defaults in src/main.cpp)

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
defines in the classic ESP32 branch at the top of `src/main.cpp`.

## Build & flash

```bash
cd mario-hub75
pio run -e esp32dev -t upload && pio device monitor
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
- Ghosting/one-pixel-shift issues: flip `mxconfig.clkphase`

## Roadmap: folder-of-images player

The end goal is pointing the ESP32 at a folder of images and cycling them.
Planned path, in order:

1. **Storage**: mount the Waveshare board's TF card with `SD_MMC` in 1-bit mode
   (CLK 1, CMD 44, D0 17), or use `SD`/`SPI` on custom hardware. SD is better
   than LittleFS for "drop in a folder of images."
2. **Decoding**: BMPs (64x64, 24-bit) decode with trivial code and no extra
   library — start there. PNG/JPEG via `PNGdec` / `JPEGDEC` (bitbank2) once BMP works.
3. **Playback**: walk the folder with `Dir`, sort names, load → draw → delay →
   next. Crossfade or wipe between images for style.
4. **Nice-to-haves**: auto-refresh on SD re-insert (re-scan folder), a
   `config.txt` on the card for frame rate, and WebWiFi upload later if it earns it.

The `drawSpriteFrame()` pattern (fill rects from a buffer) generalizes directly
to drawing a decoded 64x64 image — the matrix push code won't need to change.
