#pragma once

// Verified YoloUNO (ESP32-S3) I2C & onboard pins from Lab 3
#define I2C_SDA_PIN     11
#define I2C_SCL_PIN     12
#define LCD_I2C_ADDR    33  // 0x21 (OhStem LCD 16x2 I2C)
#define NEO_PIN         45  // Onboard NeoPixel LED
#define ONBOARD_LED_PIN 48  // Onboard status LED

// Grove Analog & Digital placeholders — verify silkscreen labels on YoloUNO when wiring:
// Analog ports on YoloUNO: A0-A1, A1-A2, A2-A3, A3-A6
#define SOIL_PIN        1   // Analog Grove (e.g. A0)
#define LIGHT_PIN       2   // Analog Grove (e.g. A1)

// Digital ports on YoloUNO: D3-D4, D5-D6, D7-D8, D9-D10
#define PUMP_USB_PIN    6   // Digital Grove -> Cong tac USB (Channel 1: Pump)
#define FAN_PIN         7   // Digital Grove -> Mini Fan (or Cong tac USB Channel 2)
#define EXT_RGB_PIN     8   // Digital Grove -> External 4-LED RGB bar
#define EXT_RGB_COUNT   4
