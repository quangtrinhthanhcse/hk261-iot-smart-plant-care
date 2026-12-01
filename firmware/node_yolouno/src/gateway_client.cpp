#include "gateway_client.h"
#include "state.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

void task_gateway_client(void *pvParameters) {
    (void)pvParameters;
    uint32_t lastSyncedSeq = 0;

    while (1) {
        if (WiFi.status() != WL_CONNECTED) {
            if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                g_state.gateway_connected = false;
                xSemaphoreGive(g_state_mutex);
            }
            vTaskDelay(pdMS_TO_TICKS(TELEMETRY_INTERVAL_MS));
            continue;
        }

        NurseryState snap{};
        if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            snap = g_state;
            xSemaphoreGive(g_state_mutex);
        }

        const uint32_t sentSeq = snap.local_seq;
        const bool hasManualOverride = (sentSeq != lastSyncedSeq);

        JsonDocument reqDoc;
        reqDoc["device"] = DEVICE_NAME;
        reqDoc["temperature"] = roundf(snap.temperature * 10.0f) / 10.0f;
        reqDoc["humidity"] = roundf(snap.humidity * 10.0f) / 10.0f;
        reqDoc["soil_moisture"] = snap.soil_moisture;
        reqDoc["light"] = snap.light;
        reqDoc["pump"] = snap.pump;
        reqDoc["fan"] = snap.fan;
        reqDoc["led"] = snap.led;
        reqDoc["auto_mode"] = snap.auto_mode;
        reqDoc["manual_override"] = hasManualOverride;

        String payload;
        serializeJson(reqDoc, payload);

        HTTPClient http;
        http.setTimeout(2500);
        http.begin(GATEWAY_TELEMETRY_URL);
        http.addHeader("Content-Type", "application/json");

        int httpCode = http.POST(payload);
        if (httpCode > 0 && httpCode < 300) {
            String resp = http.getString();
            JsonDocument respDoc;
            DeserializationError err = deserializeJson(respDoc, resp);

            if (!err && xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                g_state.gateway_connected = true;
                if (respDoc["ai_status"].is<const char *>()) {
                    strlcpy(g_state.ai_status, respDoc["ai_status"].as<const char *>(),
                            sizeof(g_state.ai_status));
                }
                // Only apply Gateway actuator state if no newer T07 click occurred in-flight
                if (g_state.local_seq == sentSeq) {
                    if (respDoc["auto_mode"].is<bool>()) {
                        g_state.auto_mode = respDoc["auto_mode"].as<bool>();
                    }
                    if (respDoc["pump"].is<bool>()) {
                        g_state.pump = respDoc["pump"].as<bool>();
                    }
                    if (respDoc["fan"].is<bool>()) {
                        g_state.fan = respDoc["fan"].as<bool>();
                    }
                    if (respDoc["led"].is<bool>()) {
                        g_state.led = respDoc["led"].as<bool>();
                    }
                }
                xSemaphoreGive(g_state_mutex);
                lastSyncedSeq = sentSeq;
            }
            Serial.printf("[Gateway] HTTP %d -> %s\n", httpCode, resp.c_str());
        } else {
            if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                g_state.gateway_connected = false;
                xSemaphoreGive(g_state_mutex);
            }
            Serial.printf("[Gateway] Error HTTP code=%d (%s)\n",
                          httpCode, http.errorToString(httpCode).c_str());
        }

        http.end();
        vTaskDelay(pdMS_TO_TICKS(TELEMETRY_INTERVAL_MS));
    }
}
