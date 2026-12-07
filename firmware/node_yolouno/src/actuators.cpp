#include "actuators.h"
#include "pins.h"
#include "state.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

#ifndef PUMP_AUTO_MAX_ON_MS
#define PUMP_AUTO_MAX_ON_MS 2500
#endif
#ifndef PUMP_AUTO_COOLDOWN_MS
#define PUMP_AUTO_COOLDOWN_MS 8000
#endif
#ifndef PUMP_MANUAL_MAX_ON_MS
#define PUMP_MANUAL_MAX_ON_MS 5000
#endif

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, 16, 2);
static Adafruit_NeoPixel onboardNeo(1, NEO_PIN, NEO_GRB + NEO_KHZ800);
static Adafruit_NeoPixel extRgb(EXT_RGB_COUNT, EXT_RGB_PIN, NEO_GRB + NEO_KHZ800);

void actuators_init() {
    pinMode(PUMP_USB_PIN, OUTPUT);
    pinMode(FAN_PIN, OUTPUT);
    pinMode(ONBOARD_LED_PIN, OUTPUT);
    digitalWrite(PUMP_USB_PIN, LOW);
    digitalWrite(FAN_PIN, LOW);
    digitalWrite(ONBOARD_LED_PIN, LOW);

    onboardNeo.begin();
    onboardNeo.clear();
    onboardNeo.show();

    extRgb.begin();
    extRgb.clear();
    extRgb.show();

    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        lcd.begin();
        lcd.backlight();
        lcd.setCursor(0, 0);
        lcd.print("Smart Plant Care");
        lcd.setCursor(0, 1);
        lcd.print("Initializing...");
        xSemaphoreGive(g_i2c_mutex);
    }
}

static void updateRgbOutputs(const NurseryState &snap) {
    // External 4-LED RGB acts as grow light when led == true
    uint32_t growColor = snap.led ? extRgb.Color(180, 40, 255) : extRgb.Color(0, 0, 0);
    for (int i = 0; i < EXT_RGB_COUNT; i++) {
        extRgb.setPixelColor(i, growColor);
    }
    extRgb.show();

    // Onboard NeoPixel shows quick hardware status:
    // Blue = Pump ON, Red = Heat/Dry alert, Green = Normal/Gateway OK, Yellow = Offline
    uint32_t statusColor = onboardNeo.Color(0, 120, 0);
    if (snap.pump) {
        statusColor = onboardNeo.Color(0, 80, 255);
    } else if (strcmp(snap.ai_status, "HEAT_STRESS") == 0 || strcmp(snap.ai_status, "NEED_WATER") == 0) {
        statusColor = onboardNeo.Color(255, 40, 0);
    } else if (!snap.gateway_connected) {
        statusColor = onboardNeo.Color(200, 150, 0);
    }
    onboardNeo.setPixelColor(0, statusColor);
    onboardNeo.show();
}

static void updateLcdDisplay(const NurseryState &snap) {
    if (xSemaphoreTake(g_i2c_mutex, pdMS_TO_TICKS(200)) != pdTRUE) {
        return;
    }

    int t = constrain((int)roundf(snap.temperature), -9, 99);
    int h = constrain((int)roundf(snap.humidity), 0, 99);
    int s = constrain(snap.soil_moisture, 0, 100);

    char line1[24];
    char line2[24];
    snprintf(line1, sizeof(line1), "T%02dC H%02d%% S:%3d%%", t, h, s);
    snprintf(line2, sizeof(line2), "P%d F%d L%d %-5.5s",
             snap.pump ? 1 : 0, snap.fan ? 1 : 0, snap.led ? 1 : 0,
             snap.gateway_connected ? "GW:OK" : "LOCAL");

    lcd.setCursor(0, 0);
    lcd.print("                ");
    lcd.setCursor(0, 0);
    lcd.print(line1);

    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
    lcd.print(line2);

    xSemaphoreGive(g_i2c_mutex);
}

void task_actuators(void *pvParameters) {
    (void)pvParameters;
    actuators_init();

    unsigned long lastLcdMs = 0;
    unsigned long pumpOnStartMs = 0;
    unsigned long pumpCooldownStartMs = 0;
    bool pumpInCooldown = false;
    bool prevAutoMode = false;
    bool prevPhysicalPump = false;
    bool firstRun = true;
    NurseryState prev{};

    while (1) {
        NurseryState snap{};
        if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            snap = g_state;
            xSemaphoreGive(g_state_mutex);
        }

        const unsigned long now = millis();
        bool physicalPump = false;

        if (!firstRun && snap.auto_mode != prevAutoMode) {
            pumpOnStartMs = 0;
            pumpInCooldown = false;
        }
        prevAutoMode = snap.auto_mode;

        if (!snap.pump) {
            pumpOnStartMs = 0;
            pumpInCooldown = false;
        } else if (snap.auto_mode) {
            // Auto pulse irrigation: run max 2.5s then wait 8s so water can soak in
            if (pumpInCooldown) {
                if ((now - pumpCooldownStartMs) >= PUMP_AUTO_COOLDOWN_MS) {
                    pumpInCooldown = false;
                    pumpOnStartMs = now;
                    physicalPump = true;
                    Serial.println("[Safety] Auto pump pulse resumed");
                }
            } else {
                if (pumpOnStartMs == 0) {
                    pumpOnStartMs = now;
                }
                if ((now - pumpOnStartMs) >= PUMP_AUTO_MAX_ON_MS) {
                    pumpInCooldown = true;
                    pumpCooldownStartMs = now;
                    Serial.printf("[Safety] Auto pump cooldown %ds\n", PUMP_AUTO_COOLDOWN_MS / 1000);
                } else {
                    physicalPump = true;
                }
            }
        } else {
            // Manual safety cutoff: stop pump after 5s and sync OFF back to Web/Gateway
            pumpInCooldown = false;
            if (pumpOnStartMs == 0) {
                pumpOnStartMs = now;
            }
            if ((now - pumpOnStartMs) >= PUMP_MANUAL_MAX_ON_MS) {
                pumpOnStartMs = 0;
                if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                    if (g_state.pump && !g_state.auto_mode) {
                        g_state.pump = false;
                        g_state.local_seq++;
                    }
                    xSemaphoreGive(g_state_mutex);
                }
                snap.pump = false;
                Serial.printf("[Safety] Manual pump auto-cutoff (%ds limit)\n", PUMP_MANUAL_MAX_ON_MS / 1000);
            } else {
                physicalPump = true;
            }
        }

        digitalWrite(PUMP_USB_PIN, physicalPump ? HIGH : LOW);
        digitalWrite(FAN_PIN, snap.fan ? HIGH : LOW);
        digitalWrite(ONBOARD_LED_PIN, snap.gateway_connected ? HIGH : LOW);

        NurseryState displaySnap = snap;
        displaySnap.pump = physicalPump;

        const bool rgbChanged = firstRun ||
                                displaySnap.led != prev.led ||
                                physicalPump != prevPhysicalPump ||
                                displaySnap.gateway_connected != prev.gateway_connected ||
                                strcmp(displaySnap.ai_status, prev.ai_status) != 0;
        if (rgbChanged) {
            updateRgbOutputs(displaySnap);
        }

        if (firstRun || (now - lastLcdMs) >= 1000UL) {
            updateLcdDisplay(displaySnap);
            lastLcdMs = now;
        }

        prev = displaySnap;
        prevPhysicalPump = physicalPump;
        firstRun = false;
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
