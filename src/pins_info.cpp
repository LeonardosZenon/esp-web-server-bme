#include "pins_info.h"
#include "config.h"
#include <stdint.h>

// ── Row format ────────────────────────────────────────────────────────────
// capabilities: IOMUX / peripheral roles separated by " | " (nullptr = plain GPIO)
// onboard:      label of a physical component wired to this pin on the PCB
// reserved:     purpose this firmware claims at runtime (from config.h assignments)
//
// Only IOMUX defaults and Arduino-variant roles are listed; any pin can route
// any signal through the GPIO matrix, so "capabilities" is not exhaustive.

struct PinRow {
    uint8_t     pin;
    const char* capabilities;
    const char* onboard;
    const char* reserved;
};

// ── ESP32-S3-Zero (Waveshare) ─────────────────────────────────────────────
// ADC1: GPIO 1-10 (CH0-CH9) | ADC2: GPIO 11-20 (CH0-CH9)
// Touch: GPIO 1-14 (T1-T14) | SPI2(FSPI): MOSI=11, MISO=13, SCK=12, CS0=10
// I2C0: SDA=8, SCL=9 | UART0: TX=43, RX=44 | UART1: TX=17, RX=18
// GPIO 26-37: internal flash (26-32) / PSRAM (33-37) — not on header
// GPIO 39-42: JTAG (TCK/TDO/TDI/TMS)
#if defined(TARGET_ESP32S3ZERO)

static const PinRow ROWS[] = {
    { 0,  "RTC | Strapping",                       "BOOT button (active low)",  nullptr                  },
    { 1,  "ADC1_CH0 | Touch T1",                   nullptr,                     nullptr                  },
    { 2,  "ADC1_CH1 | Touch T2",                   nullptr,                     nullptr                  },
    { 3,  "ADC1_CH2 | Touch T3",                   nullptr,                     nullptr                  },
    { 4,  "ADC1_CH3 | Touch T4",                   nullptr,                     nullptr                  },
    { 5,  "ADC1_CH4 | Touch T5",                   nullptr,                     nullptr                  },
    { 6,  "ADC1_CH5 | Touch T6",                   nullptr,                     nullptr                  },
    { 7,  "ADC1_CH6 | Touch T7",                   nullptr,                     nullptr                  },
    { 8,  "ADC1_CH7 | Touch T8 | I2C0 SDA",        nullptr,                     "I2C0 SDA (BME680)"      },
    { 9,  "ADC1_CH8 | Touch T9 | I2C0 SCL",        nullptr,                     "I2C0 SCL (BME680)"      },
    {10,  "ADC1_CH9 | SPI2 CS0",                   nullptr,                     nullptr                  },
    {11,  "ADC2_CH0 | SPI2 MOSI",                  nullptr,                     nullptr                  },
    {12,  "ADC2_CH1 | SPI2 SCK",                   nullptr,                     nullptr                  },
    {13,  "ADC2_CH2 | SPI2 MISO",                  nullptr,                     nullptr                  },
    {14,  "ADC2_CH3 | Touch T14",                  nullptr,                     nullptr                  },
    {15,  "ADC2_CH4",                               nullptr,                     nullptr                  },
    {16,  "ADC2_CH5",                               nullptr,                     nullptr                  },
    {17,  "ADC2_CH6 | UART1 TX",                   nullptr,                     nullptr                  },
    {18,  "ADC2_CH7 | UART1 RX",                   nullptr,                     nullptr                  },
    {19,  "ADC2_CH8 | USB D-",                     "USB D- (native USB)",       nullptr                  },
    {20,  "ADC2_CH9 | USB D+",                     "USB D+ (native USB)",       nullptr                  },
    {21,  nullptr,                                  "WS2812B RGB LED data",      nullptr                  },
    // 22-25: invalid silicon-reserved strapping pins (filtered by GPIO_IS_VALID_GPIO)
    {26,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {27,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {28,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {29,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {30,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {31,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {32,  "Internal: SPI flash",                   nullptr,                     nullptr                  },
    {33,  "Internal: PSRAM",                        nullptr,                     nullptr                  },
    {34,  "Internal: PSRAM",                        nullptr,                     nullptr                  },
    {35,  "Internal: PSRAM",                        nullptr,                     nullptr                  },
    {36,  "Internal: PSRAM",                        nullptr,                     nullptr                  },
    {37,  "Internal: PSRAM",                        nullptr,                     nullptr                  },
    {38,  nullptr,                                  nullptr,                     nullptr                  },
    {39,  "JTAG TCK",                               nullptr,                     nullptr                  },
    {40,  "JTAG TDO",                               nullptr,                     nullptr                  },
    {41,  "JTAG TDI",                               nullptr,                     nullptr                  },
    {42,  "JTAG TMS",                               nullptr,                     nullptr                  },
    {43,  "UART0 TX",                               nullptr,                     nullptr                  },
    {44,  "UART0 RX",                               nullptr,                     nullptr                  },
    {45,  "Strapping (VDD_SPI level)",              nullptr,                     nullptr                  },
    {46,  "Strapping (ROM log)",                    nullptr,                     nullptr                  },
    {47,  nullptr,                                  nullptr,                     nullptr                  },
    {48,  nullptr,                                  nullptr,                     nullptr                  },
};

// ── ESP32-C3 Super Mini ───────────────────────────────────────────────────
// ADC1: GPIO 0-4 (CH0-CH4) | ADC2: GPIO 5 (CH0)
// SPI2: MOSI=6, MISO=5, SCK=4, CS0=7
// I2C0 defaults: SDA=8, SCL=9  |  UART0: TX=21, RX=20
// GPIO 11-17: internal SPI flash — not exposed on header
#elif defined(TARGET_ESP32C3SUPERMINI)

static const PinRow ROWS[] = {
    { 0,  "ADC1_CH0 | Strapping",                  nullptr,                     nullptr                  },
    { 1,  "ADC1_CH1",                               nullptr,                     nullptr                  },
    { 2,  "ADC1_CH2 | Strapping",                  nullptr,                     nullptr                  },
    { 3,  "ADC1_CH3",                               nullptr,                     nullptr                  },
    { 4,  "ADC1_CH4 | SPI2 SCK",                   nullptr,                     "I2C0 SDA (BME680)"      },
    { 5,  "ADC2_CH0 | SPI2 MISO",                  nullptr,                     "I2C0 SCL (BME680)"      },
    { 6,  "SPI2 MOSI",                              nullptr,                     nullptr                  },
    { 7,  "SPI2 CS0",                               nullptr,                     nullptr                  },
    { 8,  "I2C0 SDA",                               nullptr,                     nullptr                  },
    { 9,  "I2C0 SCL | Strapping",                  "BOOT button (active low)",  nullptr                  },
    {10,  nullptr,                                  nullptr,                     nullptr                  },
    {11,  "Internal: SPI flash CS",                 nullptr,                     nullptr                  },
    {12,  "Internal: SPI flash CLK",                nullptr,                     nullptr                  },
    {13,  "Internal: SPI flash D",                  nullptr,                     nullptr                  },
    {14,  "Internal: SPI flash Q",                  nullptr,                     nullptr                  },
    {15,  "Internal: SPI flash WP",                 nullptr,                     nullptr                  },
    {16,  "Internal: SPI flash HD",                 nullptr,                     nullptr                  },
    {17,  "Internal: SPI flash",                    nullptr,                     nullptr                  },
    {18,  "USB D-",                                 "USB D- (native USB)",       nullptr                  },
    {19,  "USB D+",                                 "USB D+ (native USB)",       nullptr                  },
    {20,  "UART0 RX",                               nullptr,                     nullptr                  },
    {21,  "UART0 TX",                               nullptr,                     nullptr                  },
};

#else
static const PinRow ROWS[] = {};
#endif

// ── Lookup ─────────────────────────────────────────────────────────────────

PinInfo pin_get_info(int pin)
{
    for (const auto& r : ROWS)
        if (r.pin == (uint8_t)pin)
            return {r.capabilities, r.onboard, r.reserved};
    return {nullptr, nullptr, nullptr};
}
