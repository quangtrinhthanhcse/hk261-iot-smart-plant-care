#pragma once

// Verified YoloUNO (ESP32-S3) I2C & onboard pins from Lab 3
#define I2C_SDA_PIN     11
#define I2C_SCL_PIN     12
#define LCD_I2C_ADDR    33  // 0x21 (OhStem LCD 16x2 I2C)
#define NEO_PIN         45  // Onboard NeoPixel LED
#define ONBOARD_LED_PIN 48  // Onboard status LED

// Verified YoloUNO (ESP32-S3) Grove wiring for Smart Plant Care:
// I2C2 (DHT20) & I2C4 (LCD 16x2 0x21) share SDA=11, SCL=12
// Analog Grove ports on YoloUNO:
#define LIGHT_PIN       1   // A1-A0 -> A0 (GPIO1, ADC1_CH0)
#define SOIL_PIN        3   // A3-A2 -> A2 (GPIO3, ADC1_CH2)

// Digital Grove ports on YoloUNO:
#define PUMP_USB_PIN    6   // D4-D3 -> D3 (GPIO6, Cong tac USB channel 1; channel 2 is D4/GPIO7)
#define FAN_PIN         8   // D6-D5 -> D5 (GPIO8, Mini Fan)
#define EXT_RGB_PIN     10  // D8-D7 -> D7 (GPIO10, External 4-LED RGB)
#define EXT_RGB_COUNT   4
