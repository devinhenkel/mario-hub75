#include <Arduino.h>

#include "../common/panel.h"

namespace {

constexpr uint8_t BUTTON_PIN = 0;
constexpr uint32_t SCENE_DURATION_MS = 8000;
constexpr uint32_t FRAME_DURATION_MS = 80;

constexpr uint16_t COLOR_BLACK = 0x0000;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_SNOW = 0xDEFF;
constexpr uint16_t COLOR_RED = 0xF800;
constexpr uint16_t COLOR_DARK_RED = 0xA000;
constexpr uint16_t COLOR_GREEN = 0x0640;
constexpr uint16_t COLOR_DARK_GREEN = 0x0320;
constexpr uint16_t COLOR_YELLOW = 0xFFE0;
constexpr uint16_t COLOR_BLUE = 0x0019;
constexpr uint16_t COLOR_LIGHT_BLUE = 0x051F;
constexpr uint16_t COLOR_BROWN = 0x6200;
constexpr uint16_t COLOR_ORANGE = 0xFD20;
constexpr uint16_t COLOR_SKIN = 0xFCB2;

MatrixPanel_I2S_DMA *display = nullptr;

void drawCenteredText(int16_t y, const char *text, uint16_t color) {
    const int16_t x = (PANEL_RES_X - static_cast<int16_t>(strlen(text) * 6)) / 2;
    display->setTextSize(1);
    display->setTextColor(color);
    display->setCursor(x, y);
    display->print(text);
}

void drawSnow(uint32_t elapsedMs, uint16_t color) {
    constexpr uint8_t flakes[] = {3, 11, 19, 27, 35, 43, 51, 59};

    for (size_t i = 0; i < sizeof(flakes); ++i) {
        const int16_t drift = ((elapsedMs / 260 + i * 7) & 1) ? 1 : 0;
        const int16_t x = flakes[i] + drift;
        const int16_t y = (elapsedMs / 90 + static_cast<int>(i) * 11) % PANEL_RES_Y;
        display->drawPixel(x, y, color);
        if (i % 3 == 0) {
            display->drawPixel(x + 1, y, color);
            display->drawPixel(x, y + 1, color);
        }
    }
}

void drawGreeting(const char *line1, const char *line2, uint16_t lineColor,
                  uint16_t shadowColor) {
    display->fillRect(1, 2, 62, 20, COLOR_BLACK);
    drawCenteredText(4, line1, shadowColor);
    drawCenteredText(3, line1, lineColor);
    drawCenteredText(14, line2, shadowColor);
    drawCenteredText(13, line2, lineColor);
}

void drawTreeScene(uint32_t elapsedMs) {
    display->fillScreen(COLOR_BLUE);
    drawSnow(elapsedMs, COLOR_SNOW);
    display->fillRect(0, 56, PANEL_RES_X, 8, COLOR_SNOW);

    display->fillRect(29, 47, 6, 11, COLOR_BROWN);
    display->fillTriangle(32, 20, 15, 46, 49, 46, COLOR_DARK_GREEN);
    display->fillTriangle(32, 28, 19, 49, 45, 49, COLOR_GREEN);
    display->fillTriangle(32, 34, 12, 54, 52, 54, COLOR_DARK_GREEN);

    display->drawLine(31, 17, 32, 14, COLOR_YELLOW);
    display->drawLine(32, 14, 33, 17, COLOR_YELLOW);
    display->drawLine(29, 17, 35, 17, COLOR_YELLOW);

    constexpr uint8_t ornamentX[] = {27, 37, 22, 32, 43, 18, 39, 48};
    constexpr uint8_t ornamentY[] = {30, 34, 39, 41, 42, 49, 50, 51};
    constexpr uint16_t ornamentColors[] = {COLOR_RED, COLOR_YELLOW, COLOR_LIGHT_BLUE};
    for (size_t i = 0; i < sizeof(ornamentX); ++i) {
        uint16_t color = ornamentColors[i % 3];
        if ((elapsedMs / 500 + i) % 4 == 0) {
            color = COLOR_WHITE;
        }
        display->fillCircle(ornamentX[i], ornamentY[i], 1, color);
    }

    drawGreeting("MERRY", "CHRISTMAS", COLOR_RED, COLOR_WHITE);
}

void drawSnowmanScene(uint32_t elapsedMs) {
    display->fillScreen(COLOR_LIGHT_BLUE);
    drawSnow(elapsedMs, COLOR_WHITE);
    display->fillRect(0, 57, PANEL_RES_X, 7, COLOR_SNOW);

    display->fillCircle(33, 48, 11, COLOR_WHITE);
    display->fillCircle(33, 34, 9, COLOR_WHITE);
    display->fillCircle(33, 23, 7, COLOR_WHITE);

    display->fillRect(26, 17, 14, 3, COLOR_BLACK);
    display->fillRect(28, 12, 10, 7, COLOR_BLACK);
    display->drawPixel(31, 22, COLOR_BLACK);
    display->drawPixel(36, 22, COLOR_BLACK);
    display->fillTriangle(39, 24, 34, 25, 39, 26, COLOR_ORANGE);

    display->drawPixel(33, 33, COLOR_BLACK);
    display->drawPixel(33, 37, COLOR_BLACK);
    display->drawPixel(33, 46, COLOR_BLACK);
    display->drawPixel(33, 51, COLOR_BLACK);
    display->fillRect(25, 29, 17, 3, COLOR_RED);
    display->fillRect(36, 31, 4, 10, COLOR_RED);

    display->drawLine(25, 36, 16, 31, COLOR_BROWN);
    display->drawLine(41, 36, 49, 29, COLOR_BROWN);
    display->drawFastHLine(16, 31, 3, COLOR_BROWN);
    display->drawFastHLine(47, 29, 3, COLOR_BROWN);

    drawGreeting("LET IT", "SNOW", COLOR_WHITE, COLOR_BLUE);
}

void drawSantaScene(uint32_t elapsedMs) {
    display->fillScreen(COLOR_DARK_RED);

    const int16_t glowY = 26 + ((elapsedMs / 500) % 2);
    display->fillCircle(32, 39, 18, COLOR_RED);
    display->fillCircle(32, 39, 15, COLOR_SKIN);
    display->fillCircle(32, 38, 12, COLOR_SKIN);

    display->fillRect(18, 30, 5, 18, COLOR_WHITE);
    display->fillRect(41, 30, 5, 18, COLOR_WHITE);
    display->fillCircle(22, 48, 5, COLOR_WHITE);
    display->fillCircle(42, 48, 5, COLOR_WHITE);
    display->fillRect(23, 45, 19, 8, COLOR_WHITE);
    display->fillRect(27, 45, 10, 3, COLOR_WHITE);

    display->fillTriangle(18, 27, 31, 7, 47, 28, COLOR_RED);
    display->fillCircle(46, 25, 5, COLOR_WHITE);
    display->fillRect(18, 25, 28, 6, COLOR_WHITE);

    display->drawPixel(28, 35, COLOR_BLACK);
    display->drawPixel(36, 35, COLOR_BLACK);
    display->fillCircle(32, 40, 2, COLOR_SKIN);
    display->drawPixel(29, 44, COLOR_DARK_RED);
    display->drawPixel(30, 45, COLOR_DARK_RED);
    display->drawPixel(31, 45, COLOR_DARK_RED);
    display->drawPixel(32, 45, COLOR_DARK_RED);
    display->drawPixel(33, 45, COLOR_DARK_RED);
    display->drawPixel(34, 45, COLOR_DARK_RED);

    display->drawFastHLine(0, 58, 64, COLOR_WHITE);
    display->drawPixel(6 + (elapsedMs / 180) % 24, glowY, COLOR_YELLOW);
    display->drawPixel(58 - (elapsedMs / 220) % 24, glowY + 2, COLOR_YELLOW);

    drawGreeting("HO HO HO", "MERRY XMAS", COLOR_WHITE, COLOR_GREEN);
}

using SceneRenderer = void (*)(uint32_t);

constexpr SceneRenderer SCENES[] = {
    drawTreeScene,
    drawSnowmanScene,
    drawSantaScene,
};
constexpr size_t SCENE_COUNT = sizeof(SCENES) / sizeof(SCENES[0]);

bool pollButton() {
    static bool lastReading = HIGH;
    static bool stableState = HIGH;
    static uint32_t lastEdgeMs = 0;

    const bool reading = digitalRead(BUTTON_PIN);
    if (reading != lastReading) {
        lastReading = reading;
        lastEdgeMs = millis();
    }
    if (millis() - lastEdgeMs > 35 && reading != stableState) {
        stableState = reading;
        return stableState == LOW;
    }
    return false;
}

void renderScene(size_t scene, uint32_t elapsedMs) {
    SCENES[scene](elapsedMs);
    if (display->getCfg().double_buff) {
        display->flipDMABuffer();
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    display = createDisplay();
    if (display == nullptr) {
        Serial.println("HUB75: initialization failed");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("Christmas greetings ready");
}

void loop() {
    static size_t scene = 0;
    static uint32_t sceneStartedMs = 0;
    static uint32_t nextFrameMs = 0;
    const uint32_t now = millis();

    if (pollButton() ||
        static_cast<uint32_t>(now - sceneStartedMs) >= SCENE_DURATION_MS) {
        scene = (scene + 1) % SCENE_COUNT;
        sceneStartedMs = now;
        nextFrameMs = now;
    }

    if (static_cast<uint32_t>(now - nextFrameMs) < UINT32_C(0x80000000)) {
        renderScene(scene, now - sceneStartedMs);
        nextFrameMs = now + FRAME_DURATION_MS;
    } else {
        delay(1);
    }
}
