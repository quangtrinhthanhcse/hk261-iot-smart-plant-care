#pragma once

// Copy this file to "config.h" and replace with your actual local settings.
// Do NOT commit "config.h" to Git.

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// SoftAP fallback credentials when Wi-Fi STA is unavailable (keeps T07 Webserver accessible)
#define AP_SSID "SmartPlant_AP"
#define AP_PASS "12345678"

// IPv4 address and port of the PC running gateway/app.py on the same Wi-Fi LAN
#define GATEWAY_TELEMETRY_URL "http://192.168.1.100:5000/api/telemetry"
#define DEVICE_NAME "Nursery_Zone_01"

// Telemetry push interval (ms)
#define TELEMETRY_INTERVAL_MS 1000

// Analog sensor calibration from physical YoloUNO measurements (Week 1 Day 2)
#define SOIL_DRY_RAW 0
#define SOIL_WET_RAW 2400
#define LIGHT_MAX_RAW 4095

// Anti-overflow pump protection (~45.5 ml/s measured flow rate)
#define PUMP_AUTO_MAX_ON_MS 2500
#define PUMP_AUTO_COOLDOWN_MS 8000
#define PUMP_MANUAL_MAX_ON_MS 5000
