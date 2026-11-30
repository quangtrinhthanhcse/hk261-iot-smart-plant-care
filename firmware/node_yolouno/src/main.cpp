#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>

#include "pins.h"
#include "state.h"
#include "sensors.h"
#include "actuators.h"
#include "gateway_client.h"
#include "local_webserver.h"

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

NurseryState g_state = {
    0.0f, 0.0f, 0, 0,
    false, false, false, true,
    "INIT", false
};

SemaphoreHandle_t g_state_mutex = nullptr;
SemaphoreHandle_t g_i2c_mutex = nullptr;

static void connectWifiWithApFallback() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);

    const unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 10000UL) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WiFi] Connected! IP address: ");
        Serial.println(WiFi.localIP());
    } else {
        // Fallback to AP+STA so local WebServer (T07) remains reachable without router
        WiFi.mode(WIFI_AP_STA);
        WiFi.softAP(AP_SSID, AP_PASS);
        Serial.print("[WiFi] Router unreachable. Started AP IP: ");
        Serial.println(WiFi.softAPIP());
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);

    g_state_mutex = xSemaphoreCreateMutex();
    g_i2c_mutex = xSemaphoreCreateMutex();

    // Initialize shared I2C bus once before starting sensor and LCD tasks
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    connectWifiWithApFallback();

    xTaskCreate(task_sensors, "SensorsTask", 4096, nullptr, 2, nullptr);
    xTaskCreate(task_actuators, "ActuatorsTask", 4096, nullptr, 2, nullptr);
    xTaskCreate(task_gateway_client, "GatewayClientTask", 6144, nullptr, 1, nullptr);
    xTaskCreate(task_webserver, "WebServerTask", 4096, nullptr, 1, nullptr);
}

void loop() {
    // FreeRTOS tasks handle all runtime work
    vTaskDelay(pdMS_TO_TICKS(1000));
}
