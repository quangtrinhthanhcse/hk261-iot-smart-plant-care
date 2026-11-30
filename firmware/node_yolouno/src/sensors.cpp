#include "sensors.h"
#include "pins.h"
#include "state.h"
#include <Wire.h>
#include <DHT20.h>

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

static DHT20 dht20;

void sensors_init() {
    pinMode(SOIL_PIN, INPUT);
    pinMode(LIGHT_PIN, INPUT);

    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        dht20.begin();
        xSemaphoreGive(g_i2c_mutex);
    }
}

static bool readDhtAveraged(float &outTemp, float &outHumi) {
    const int kSamples = 3;
    float tSum = 0.0f;
    float hSum = 0.0f;
    int valid = 0;

    for (int i = 0; i < kSamples; i++) {
        if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            int status = dht20.read();
            float t = dht20.getTemperature();
            float h = dht20.getHumidity();
            xSemaphoreGive(g_i2c_mutex);

            if (status == DHT20_OK && !isnan(t) && !isnan(h) && !(t == 0.0f && h == 0.0f)) {
                tSum += t;
                hSum += h;
                valid++;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    if (valid == 0) {
        return false;
    }
    outTemp = tSum / valid;
    outHumi = hSum / valid;
    return true;
}

void task_sensors(void *pvParameters) {
    (void)pvParameters;
    sensors_init();

    while (1) {
        float temp = 0.0f;
        float humi = 0.0f;
        bool dhtOk = readDhtAveraged(temp, humi);

        int rawSoil = analogRead(SOIL_PIN);
        int soilPct = constrain(map(rawSoil, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100), 0, 100);
        int rawLight = constrain(analogRead(LIGHT_PIN), 0, LIGHT_MAX_RAW);

        if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            if (dhtOk) {
                g_state.temperature = temp;
                g_state.humidity = humi;
            }
            g_state.soil_moisture = soilPct;
            g_state.light = rawLight;
            xSemaphoreGive(g_state_mutex);
        }

        Serial.printf("[Sensors] T=%.1fC H=%.1f%% Soil=%d%% (raw=%d) Light=%d\n",
                      temp, humi, soilPct, rawSoil, rawLight);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
