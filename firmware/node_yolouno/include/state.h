#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

struct NurseryState {
    float temperature;
    float humidity;
    int soil_moisture;     // 0 - 100 %
    int light;             // 0 - 4095 raw or mapped
    bool pump;
    bool fan;
    bool led;
    bool auto_mode;
    char ai_status[24];
    bool gateway_connected;
};

extern NurseryState g_state;
extern SemaphoreHandle_t g_state_mutex;
extern SemaphoreHandle_t g_i2c_mutex;
