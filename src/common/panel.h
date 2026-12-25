#pragma once

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

constexpr uint8_t PANEL_RES_X = 64;
constexpr uint8_t PANEL_RES_Y = 64;
constexpr uint8_t PANEL_CHAIN = 1;

MatrixPanel_I2S_DMA *createDisplay();
