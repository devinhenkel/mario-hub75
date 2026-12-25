# HUB75 firmware collection

This repository contains multiple firmware projects for the same 64x64 HUB75
hardware:

- `sprites` — Sonic, Mario, and Kirby animations (the default)
- `weather` — indoor SHTC3 readings and OpenWeatherMap current conditions
- `christmas` — animated tree, snowman, and Santa holiday greetings

Each project has its own source folder under `src/`, while shared display setup
lives in `src/common/`. Select a project with its PlatformIO environment.

## mario-hub75

ESP32 / ESP32-S3 + 64x64 HUB75 LED matrix showing a 5-frame Sonic the Hedgehog run cycle (default), an 8-bit Mario run cycle, and a 5-frame Kirby run cycle. Press the onboard **BOOT** button (`GPIO 0`) to cycle between them.

![sonic preview](sonic_preview.png)

![mario preview](preview.png)

![kirby preview](kirby_preview.png)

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

## Classic ESP32 wiring (defaults in src/common/panel.cpp)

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
defines in the classic ESP32 branch at the top of `src/common/panel.cpp`.

## Build & flash the sprite project

```bash
cd mario-hub75
pio run -e esp32dev -t upload && pio device monitor
```

Requires PlatformIO (`pip install platformio` or the VS Code extension).

## Christmas greetings

The `christmas` environment provides three animated holiday greeting screens:
a twinkling Christmas tree, a snowman in falling snow, and Santa with festive
sparkles. Each scene displays greeting text over the artwork. Scenes advance
automatically every eight seconds, and the onboard **BOOT** button advances to
the next greeting immediately.

Build and upload it to the Waveshare board with:

```bash
pio run -e christmas -t upload
pio device monitor
```

## Weather station

The `weather` environment targets the Waveshare ESP32-S3-RGB-Matrix board. It
reads indoor temperature and humidity from the onboard SHTC3 sensor over I2C
(SDA 47, SCL 48), fetches outdoor conditions by coordinates from OpenWeatherMap
every 10 minutes, and draws a sun, cloud, rain, snow, or unknown-condition icon.
The bottom row shows network-synchronized Central Time (`MM/DD/YY HH:MM`),
including daylight saving time. It shows dashes until the clock synchronizes;
a red dot indicates Wi-Fi is disconnected. The clock continues running when
Wi-Fi is temporarily unavailable.

1. Copy `include/secrets.example.h` to `include/secrets.h`.
2. Enter the Wi-Fi credentials, OpenWeatherMap key, latitude, longitude, and
   desired units. `secrets.h` is ignored by Git.
3. Build and upload:

```bash
pio run -e weather -t upload
pio device monitor
```

For serial diagnostics, use `pio device monitor -p /dev/ttyACM0 -b 115200`
(replace the port with the one shown by `pio device list`). Press the board's
RESET button after opening the monitor to see startup messages. Exit with
Ctrl+C. The log reports Wi-Fi connection and retry status, sensor initialization
errors, and OpenWeatherMap HTTP errors. The board requires 2.4 GHz Wi-Fi.

The firmware keeps showing the latest valid outdoor reading after a network
failure and retries the API after one minute. Treat the OpenWeatherMap key as a
secret: rotate it if it is ever committed or shared publicly.

## Editing the sprites

The art lives in Python generator scripts — the headers and preview images are generated:

```bash
python3 tools/render_sonic.py     # regenerates assets/sonic_run.png, sonic_preview.png, include/sonic_sprites.h
python3 tools/render_sprites.py   # regenerates preview.png, include/sprites.h
python3 tools/render_kirby.py     # regenerates assets/kirby_run.png, kirby_preview.png, include/kirby_sprites.h
```

`sonic_preview.png`, `preview.png`, and `kirby_preview.png` show what the panel will render (`assets/sonic_run.png` and `assets/kirby_run.png` are native 160x32 5-frame RGBA sprite sheets). Tweak frames in the scripts, not in the generated `.h` files.

Tuning knobs in `src/sprites/main.cpp`:
- `ANIMS[]` — per-animation `frameMs` (80ms for Sonic, 110ms for Mario, 95ms for Kirby), `scale`, and vertical bob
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
