#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <Adafruit_SHTC3.h>
#include <time.h>

#include "secrets.h"
#include "../common/panel.h"

namespace {

constexpr uint8_t SENSOR_SDA_PIN = 47;
constexpr uint8_t SENSOR_SCL_PIN = 48;
constexpr uint32_t SENSOR_READ_INTERVAL_MS = 2000;
constexpr uint32_t WEATHER_READ_INTERVAL_MS = 10UL * 60UL * 1000UL;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 20000;
constexpr char TIME_ZONE[] = "CST6CDT,M3.2.0/2,M11.1.0/2";

constexpr uint16_t COLOR_BLACK = 0x0000;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_CYAN = 0x07FF;
constexpr uint16_t COLOR_YELLOW = 0xFFE0;
constexpr uint16_t COLOR_BLUE = 0x001F;
constexpr uint16_t COLOR_GREY = 0x8410;
constexpr uint16_t COLOR_RED = 0xF800;
constexpr uint16_t COLOR_GREEN = 0x07E0;

MatrixPanel_I2S_DMA *display = nullptr;
Adafruit_SHTC3 sensor;

float indoorTemperature = NAN;
float indoorHumidity = NAN;
float outdoorTemperature = NAN;
float outdoorHumidity = NAN;
char condition[16] = "none";
bool outdoorAvailable = false;
bool sensorAvailable = false;

void printText(int16_t x, int16_t y, const char *text, uint16_t color) {
    display->setTextSize(1);
    display->setTextColor(color);
    display->setCursor(x, y);
    display->print(text);
}

void drawSun(int16_t x, int16_t y) {
    display->fillCircle(x + 11, y + 11, 6, COLOR_YELLOW);
    display->drawFastHLine(x + 11, y, 1, COLOR_YELLOW);
    display->drawFastHLine(x + 11, y + 22, 1, COLOR_YELLOW);
    display->drawFastVLine(x, y + 11, 1, COLOR_YELLOW);
    display->drawFastVLine(x + 22, y + 11, 1, COLOR_YELLOW);
    display->drawLine(x + 3, y + 3, x + 5, y + 5, COLOR_YELLOW);
    display->drawLine(x + 18, y + 3, x + 16, y + 5, COLOR_YELLOW);
    display->drawLine(x + 3, y + 20, x + 5, y + 18, COLOR_YELLOW);
    display->drawLine(x + 18, y + 20, x + 16, y + 18, COLOR_YELLOW);
}

void drawCloud(int16_t x, int16_t y) {
    display->fillCircle(x + 6, y + 12, 5, COLOR_GREY);
    display->fillCircle(x + 12, y + 8, 7, COLOR_GREY);
    display->fillCircle(x + 18, y + 12, 5, COLOR_GREY);
    display->fillRect(x + 5, y + 12, 14, 6, COLOR_GREY);
}

void drawWeatherIcon() {
    constexpr int16_t x = 2;
    constexpr int16_t y = 2;

    if (strcmp(condition, "Clear") == 0) {
        drawSun(x, y);
    } else if (strcmp(condition, "Clouds") == 0) {
        drawCloud(x, y);
    } else if (strcmp(condition, "Rain") == 0 ||
               strcmp(condition, "Drizzle") == 0 ||
               strcmp(condition, "Thunderstorm") == 0) {
        drawCloud(x, y - 2);
        display->fillRect(x + 6, y + 18, 2, 4, COLOR_BLUE);
        display->fillRect(x + 13, y + 18, 2, 4, COLOR_BLUE);
        display->fillRect(x + 20, y + 18, 2, 4, COLOR_BLUE);
    } else if (strcmp(condition, "Snow") == 0) {
        drawCloud(x, y - 2);
        display->drawPixel(x + 6, y + 20, COLOR_CYAN);
        display->drawPixel(x + 12, y + 21, COLOR_CYAN);
        display->drawPixel(x + 19, y + 20, COLOR_CYAN);
    } else {
        display->drawCircle(x + 11, y + 11, 10, COLOR_GREY);
        display->drawLine(x + 4, y + 4, x + 18, y + 18, COLOR_GREY);
    }
}

void drawMeasurement(int16_t x, int16_t y, float value, const char *suffix,
                     uint16_t color) {
    if (isnan(value)) {
        printText(x, y, "--", COLOR_GREY);
        return;
    }

    char text[12];
    snprintf(text, sizeof(text), "%.1f%s", value, suffix);
    printText(x, y, text, color);
}

void drawDateTime() {
    char text[15] = "--/--/-- --:--";
    const time_t now = time(nullptr);
    struct tm localTime;
    if (now >= 1577836800 && localtime_r(&now, &localTime) != nullptr) {
        strftime(text, sizeof(text), "%m/%d/%y %H:%M", &localTime);
        static bool clockReported = false;
        if (!clockReported) {
            Serial.printf("Clock synchronized: %s\n", text);
            clockReported = true;
        }
    }

    constexpr uint8_t digits[10][5] = {
        {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7},
        {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7},
        {7, 4, 7, 5, 7}, {7, 1, 1, 1, 1}, {7, 5, 7, 5, 7},
        {7, 5, 7, 1, 7}
    };

    for (size_t i = 0; text[i] != '\0'; ++i) {
        for (int row = 0; row < 5; ++row) {
            uint8_t pixels = 0;
            if (text[i] >= '0' && text[i] <= '9') {
                pixels = digits[text[i] - '0'][row];
            } else if (text[i] == '/') {
                pixels = 1 << (row < 2 ? 0 : row < 4 ? 1 : 2);
            } else if (text[i] == ':' && (row == 1 || row == 3)) {
                pixels = 2;
            } else if (text[i] == '-' && row == 2) {
                pixels = 7;
            }
            for (int column = 0; column < 3; ++column) {
                if (pixels & (1 << (2 - column))) {
                    display->drawPixel(4 + i * 4 + column, 57 + row, COLOR_GREY);
                }
            }
        }
    }
    if (!WiFi.isConnected()) {
        display->drawPixel(62, 59, COLOR_RED);
    }
}

void render() {
    display->fillScreen(COLOR_BLACK);

    drawWeatherIcon();
    printText(29, 2, "OUT", COLOR_CYAN);
    drawMeasurement(29, 12, outdoorTemperature,
                    strcmp(WEATHER_UNITS, "metric") == 0 ? "C" : "F",
                    COLOR_WHITE);
    if (outdoorAvailable) {
        char humidity[8];
        snprintf(humidity, sizeof(humidity), "%.0f%%", outdoorHumidity);
        printText(29, 22, humidity, COLOR_BLUE);
    } else {
        printText(29, 22, "WAIT", COLOR_GREY);
    }

    display->drawFastHLine(2, 31, 60, COLOR_GREY);
    printText(2, 34, "IN", COLOR_GREEN);
    drawMeasurement(16, 34, indoorTemperature,
                    strcmp(WEATHER_UNITS, "metric") == 0 ? "C" : "F",
                    COLOR_WHITE);
    if (!isnan(indoorHumidity)) {
        char humidity[8];
        snprintf(humidity, sizeof(humidity), "%.0f%%", indoorHumidity);
        printText(16, 44, humidity, COLOR_BLUE);
    } else {
        printText(16, 44, "--", COLOR_GREY);
    }

    drawDateTime();

    if (display->getCfg().double_buff) {
        display->flipDMABuffer();
    }
}

void readIndoorSensor() {
    sensors_event_t humidity;
    sensors_event_t temperature;
    if (!sensor.getEvent(&humidity, &temperature)) {
        Serial.println("SHTC3: read failed");
        return;
    }

    indoorTemperature = temperature.temperature;
    indoorHumidity = humidity.relative_humidity;
    if (strcmp(WEATHER_UNITS, "imperial") == 0) {
        indoorTemperature = indoorTemperature * 1.8F + 32.0F;
    }
}

bool fetchOutdoorWeather() {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    char url[256];
    snprintf(url, sizeof(url),
             "https://api.openweathermap.org/data/2.5/weather?lat=%s&lon=%s"
             "&units=%s&appid=%s",
             WEATHER_LATITUDE, WEATHER_LONGITUDE, WEATHER_UNITS,
             OPENWEATHERMAP_API_KEY);

    if (!http.begin(client, url)) {
        Serial.println("OpenWeatherMap: could not start request");
        return false;
    }

    const int status = http.GET();
    if (status != HTTP_CODE_OK) {
        Serial.printf("OpenWeatherMap: HTTP %d\n", status);
        http.end();
        return false;
    }

    JsonDocument document;
    const DeserializationError error = deserializeJson(document, http.getStream());
    http.end();
    if (error) {
        Serial.printf("OpenWeatherMap: invalid JSON: %s\n", error.c_str());
        return false;
    }

    const float temperature = document["main"]["temp"] | NAN;
    const float humidity = document["main"]["humidity"] | NAN;
    const char *weatherCondition = document["weather"][0]["main"] | "none";
    if (isnan(temperature) || isnan(humidity)) {
        Serial.println("OpenWeatherMap: response missing readings");
        return false;
    }

    outdoorTemperature = temperature;
    outdoorHumidity = humidity;
    strlcpy(condition, weatherCondition, sizeof(condition));
    return true;
}

}  // namespace

void setup() {
    Serial.begin(115200);

    display = createDisplay();
    if (display == nullptr) {
        Serial.println("HUB75: initialization failed");
        while (true) {
            delay(1000);
        }
    }

    Wire.begin(SENSOR_SDA_PIN, SENSOR_SCL_PIN);
    Wire.setClock(400000);
    sensorAvailable = sensor.begin();
    if (!sensorAvailable) {
        Serial.println("SHTC3: initialization failed");
    }

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("Connecting to %s\n", WIFI_SSID);
    render();
}

void loop() {
    static uint32_t nextSensorRead = 0;
    static uint32_t nextWeatherRead = 0;
    static uint32_t nextWifiAttempt = millis() + WIFI_RETRY_INTERVAL_MS;
    static uint32_t nextRender = 0;
    static bool wifiConnected = false;
    const uint32_t now = millis();
    const bool connected = WiFi.isConnected();

    if (connected != wifiConnected) {
        wifiConnected = connected;
        if (connected) {
            Serial.print("WiFi connected, IP: ");
            Serial.println(WiFi.localIP());
            configTzTime(TIME_ZONE, "pool.ntp.org", "time.nist.gov");
        } else {
            Serial.printf("WiFi disconnected, status: %d\n", WiFi.status());
            nextWifiAttempt = now + WIFI_RETRY_INTERVAL_MS;
        }
    }

    if (!connected &&
        static_cast<int32_t>(now - nextWifiAttempt) >= 0) {
        Serial.printf("WiFi retrying, status: %d\n", WiFi.status());
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        nextWifiAttempt = now + WIFI_RETRY_INTERVAL_MS;
    }

    if (sensorAvailable && static_cast<int32_t>(now - nextSensorRead) >= 0) {
        readIndoorSensor();
        nextSensorRead = now + SENSOR_READ_INTERVAL_MS;
    }

    if (WiFi.isConnected() &&
        static_cast<int32_t>(now - nextWeatherRead) >= 0) {
        if (fetchOutdoorWeather()) {
            outdoorAvailable = true;
            nextWeatherRead = now + WEATHER_READ_INTERVAL_MS;
        } else {
            nextWeatherRead = now + 60000;
        }
    }

    if (static_cast<int32_t>(now - nextRender) >= 0) {
        render();
        nextRender = now + 1000;
    }

    delay(10);
}
