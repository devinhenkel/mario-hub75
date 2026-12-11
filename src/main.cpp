/**
 * mario-hub75 — 8-bit Mario run cycle on a 64x64 HUB75 LED matrix (ESP32).
 *
 * Hardware: classic ESP32 DevKit or Waveshare ESP32-S3-RGB-Matrix
 *           + HUB75-E 64x64 panel (1/32 scan).
 * Library:  https://github.com/mrfaptastic/ESP32-HUB75-MatrixPanel-I2S-DMA
 *
 * Sprite data lives in include/sprites.h, generated from tools/render_sprites.py.
 * Edit the ASCII art there, re-run `python3 tools/render_sprites.py`, and the
 * header + preview.png regenerate. preview.png is what the panel will show.
 */

#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include "sprites.h"

// ---------------- Panel config ----------------
#define PANEL_RES_X 64
#define PANEL_RES_Y 64
#define PANEL_CHAIN 1

#if defined(WAVESHARE_ESP32_S3_RGB_MATRIX)
#define R1_PIN 4
#define G1_PIN 5
#define B1_PIN 6
#define R2_PIN 7
#define G2_PIN 15
#define B2_PIN 16
#define A_PIN  18
#define B_PIN  8
#define C_PIN  3
#define D_PIN  42
#define E_PIN  9
#define LAT_PIN 40
#define OE_PIN  2
#define CLK_PIN 41
#else
// Classic ESP32 default wiring. E is required for 64x64 panels.
#define R1_PIN 25
#define G1_PIN 26
#define B1_PIN 27
#define R2_PIN 14
#define G2_PIN 12
#define B2_PIN 13
#define A_PIN  23
#define B_PIN  19
#define C_PIN  5
#define D_PIN  17
#define E_PIN  18
#define LAT_PIN 4
#define OE_PIN  15
#define CLK_PIN 16
#endif

HUB75_I2S_CFG::i2s_pins panelPins = {
    R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
    A_PIN, B_PIN, C_PIN, D_PIN, E_PIN, LAT_PIN, OE_PIN, CLK_PIN
};

// ---------------- Animation config ----------------
static const int   FRAME_MS     = 110;  // per-frame time; ~9 fps reads as a brisk run
static const int   SPRITE_SCALE = 3;    // 16px art * 3 = 48px on the 64px panel
static const int8_t BOB_BY_FRAME[SPRITE_FRAMES] = {0, -1, 0};  // 1px hop on the passing frame

MatrixPanel_I2S_DMA *display = nullptr;

static void drawSpriteFrame(int frame, int x0, int y0) {
    const int px = SPRITE_SCALE;
    for (int y = 0; y < SPRITE_H; y++) {
        for (int x = 0; x < SPRITE_W; x++) {
            uint8_t idx = SPRITE_DATA[frame][y][x];
            if (idx == 0) continue;  // transparent
            display->fillRect(x0 + x * px, y0 + y * px, px, px, SPRITE_PALETTE[idx]);
        }
    }
}

void setup() {
    Serial.begin(115200);

    HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, panelPins);
    mxconfig.gpio.e = E_PIN;      // force-enable E line for 64x64 panels
    mxconfig.clkphase = false;    // flip to true if pixels look shifted by one

    display = new MatrixPanel_I2S_DMA(mxconfig);
    if (!display->begin()) {
        Serial.println("****** !KABOOM! HUB75 DMA init failed ******");
        while (true) delay(1000);
    }
    display->setBrightness8(96);  // 0-255; these panels get BRIGHT, be kind at night
    display->fillScreenRGB888(0, 0, 0);
}

void loop() {
    static uint8_t  frame      = 0;
    static uint32_t nextChange = 0;

    if (static_cast<uint32_t>(millis() - nextChange) < UINT32_C(0x80000000)) {
        nextChange = millis() + FRAME_MS;

        display->fillScreenRGB888(0, 0, 0);
        // center the 48x48 sprite in the 64x64 panel, plus per-frame bob
        int x0 = (PANEL_RES_X - SPRITE_W * SPRITE_SCALE) / 2;
        int y0 = (PANEL_RES_Y - SPRITE_H * SPRITE_SCALE) / 2 + BOB_BY_FRAME[frame];
        drawSpriteFrame(frame, x0, y0);

        frame = (frame + 1) % SPRITE_FRAMES;
    }
}
