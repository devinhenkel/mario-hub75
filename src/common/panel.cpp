#include "panel.h"

#if defined(WAVESHARE_ESP32_S3_RGB_MATRIX)
#define R1_PIN 4
#define G1_PIN 5
#define B1_PIN 6
#define R2_PIN 7
#define G2_PIN 15
#define B2_PIN 16
#define A_PIN 18
#define B_PIN 8
#define C_PIN 3
#define D_PIN 42
#define E_PIN 9
#define LAT_PIN 40
#define OE_PIN 2
#define CLK_PIN 41
#else
#define R1_PIN 25
#define G1_PIN 26
#define B1_PIN 27
#define R2_PIN 14
#define G2_PIN 12
#define B2_PIN 13
#define A_PIN 23
#define B_PIN 19
#define C_PIN 5
#define D_PIN 17
#define E_PIN 18
#define LAT_PIN 4
#define OE_PIN 15
#define CLK_PIN 16
#endif

MatrixPanel_I2S_DMA *createDisplay() {
    HUB75_I2S_CFG::i2s_pins panelPins = {
        R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
        A_PIN, B_PIN, C_PIN, D_PIN, E_PIN, LAT_PIN, OE_PIN, CLK_PIN
    };
    HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, panelPins);
    mxconfig.clkphase = false;
#if defined(WAVESHARE_ESP32_S3_RGB_MATRIX)
    mxconfig.double_buff = true;
#endif

    MatrixPanel_I2S_DMA *display = new MatrixPanel_I2S_DMA(mxconfig);
    if (!display->begin()) {
        return nullptr;
    }

    display->setBrightness8(96);
    display->fillScreenRGB888(0, 0, 0);
    if (display->getCfg().double_buff) {
        display->flipDMABuffer();
        display->fillScreenRGB888(0, 0, 0);
    }
    return display;
}
