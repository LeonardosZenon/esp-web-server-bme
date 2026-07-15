#pragma once

// ESP32-S3-Zero (Waveshare)
// Board: "ESP32S3 Dev Module" in Arduino IDE
// USB Mode: "USB CDC and JTAG"
// Flash: 4MB, PSRAM: 2MB

#define PIN_RGB_LED   21   // onboard WS2812B
#define PIN_BOOT       0   // BOOT button (active low)

// I2C — BME680 (SDO→GND → address 0x76, CS→3.3V → I2C mode)
#if defined(TARGET_ESP32S3ZERO)
  #define PIN_I2C_SDA  8
  #define PIN_I2C_SCL  9
#elif defined(TARGET_ESP32C3SUPERMINI)
  #define PIN_I2C_SDA  4
  #define PIN_I2C_SCL  5
#else
  #define PIN_I2C_SDA  8
  #define PIN_I2C_SCL  9
#endif

#define BAUD_RATE 115200

// RGB LED
#define LED_COUNT       1
#define LED_BRIGHTNESS  20    // 0–255, keep low to limit current draw
#define LED_HUE_STEP    5     // hue increment per tick (1=slow ~5s, 5=fast ~1.5s, 10=very fast ~0.8s)
#define LED_UPDATE_MS   30    // ms between color updates

// Static IP — device always reachable at this address
#define WIFI_STATIC_IP  192, 168,   1, 200
#define WIFI_GATEWAY    192, 168,   1,   1
#define WIFI_SUBNET     255, 255, 255,   0

// WiFi credentials live in a separate git-ignored file.
// Copy src/templates/secret.configs.h.template to src/secret.configs.h and fill in your values.
#include "secret.configs.h"

#define WIFI_CONNECT_TIMEOUT_MS   10000UL   // per-network connection attempt timeout
#define WIFI_CHECK_INTERVAL_MS    30000UL   // how often to check connection in loop()
#define WIFI_RECONNECT_TIMEOUT_MS 15000UL   // how long to wait before restarting
