#pragma once

// Copy this file to secrets.h, then replace these values. secrets.h is ignored
// by Git and must remain local to the device.
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

#define OPENWEATHERMAP_API_KEY "your-openweathermap-api-key"

// Coordinates are more reliable than a city name and avoid URL encoding.
#define WEATHER_LATITUDE "38.9072"
#define WEATHER_LONGITUDE "-77.0369"
#define WEATHER_UNITS "imperial"  // "imperial" (F) or "metric" (C)
