# ESP32 Control Board

A WiFi-connected ESP32 firmware that hosts a web-based control panel directly on the device. The panel exposes system monitoring, GPIO information, RGB LED control, and environmental sensing via a REST API and a responsive browser UI.

---

## Table of Contents

- [Introduction](#introduction)
- [Concept](#concept)
- [Tools](#tools)
- [Usage](#usage)
- [Technical Document](#technical-document)
- [Build & Upload Instructions](#build--upload-instructions)
- [Specifications](#specifications)
- [API Reference](#api-reference)
- [Sources](#sources)

---

## Introduction

This project turns a compact ESP32 module into a self-contained IoT node with no cloud dependency. Once flashed and connected to your WiFi network it is reachable at a fixed local IP address. All interaction happens through a browser — no app, no driver, no serial monitor required after the initial flash.

The firmware is dual-board: the same codebase compiles for both the **Waveshare ESP32-S3-Zero** and the **ESP32-C3 Super Mini** by selecting a build environment in PlatformIO. Board-specific pin assignments and capabilities are resolved at compile time via build flags.

---

## Concept

The device acts as a tiny web server embedded in a microcontroller. The general approach is:

1. **Static assets** (HTML, CSS, JS, images) are stored in a LittleFS flash partition and served on demand.
2. **A REST API** exposes device state and accepts commands. Every feature — LED control, sensor readings, GPIO inspection, memory stats — is a plain HTTP GET endpoint.
3. **The browser UI** is a single HTML page that polls the API periodically and renders the results in live tables. No page reload is needed.
4. **WiFi** connects at boot with a static IP so the device is always at the same address.
5. **Sensors** are read on a fixed interval in the main loop and the last reading is served on demand; the web server is never blocked waiting for a measurement.

This architecture keeps the firmware simple (no RTOS, no async framework) while still feeling responsive in the browser.

---

## Tools

| Tool | Role |
|---|---|
| **Visual Studio Code** | Editor and terminal host |
| **PlatformIO** (VSCode extension) | Build system, library manager, uploader, serial monitor |
| **Waveshare ESP32-S3-Zero** | Primary target board — ESP32-S3, 4 MB flash, 2 MB OPI PSRAM |
| **ESP32-C3 Super Mini** | Alternative target board — ESP32-C3, 4 MB flash, no PSRAM |
| **Breadboard** | Prototype wiring for sensor breakout modules |
| **BME680** | Environmental sensor breakout (temperature, humidity, pressure, gas) |

---

## Usage

### First time setup

1. **Create your credentials file** — `src/secret.configs.h` is git-ignored and must be created manually. It is never committed to the repository.

   Create the file `src/secret.configs.h` with the following content, replacing the placeholder values with your actual WiFi credentials:

   ```c
   #pragma once

   #define WIFI_SSID_1     "YourNetwork"
   #define WIFI_PASSWORD_1 "YourPassword"

   #define WIFI_SSID_2     "FallbackNetwork"
   #define WIFI_PASSWORD_2 "FallbackPassword"
   ```

   The firmware tries `WIFI_SSID_1` first and falls back to `WIFI_SSID_2`. If only one network is needed, set both to the same values.

2. Optionally change `WIFI_STATIC_IP` in `src/config.h` to a free address on your network.
3. Select the correct environment in `platformio.ini` (`default_envs`).
4. Build and upload firmware, then upload the filesystem (see [Build & Upload Instructions](#build--upload-instructions)).
5. Open `http://192.168.1.200` (or your configured IP) in a browser.

### Web UI panels

| Panel | Default state | Description |
|---|---|---|
| System Monitoring | Open | Live heap, PSRAM, flash and filesystem usage — refreshes every 5 s |
| Environment Monitoring (BME680) | Open | Temperature, humidity, pressure, gas resistance, altitude — refreshes every 5 s |
| GPIO Pins | Collapsed | All valid GPIO pins with peripheral capabilities and live status badges |
| API Endpoints | Collapsed | Every endpoint listed with a Send button and inline response preview |

### RGB LED quick reference

Navigate to the API Endpoints panel and use the Send buttons, or call the URLs directly:

| Action | URL |
|---|---|
| Rainbow cycle | `/api/user-led/rainbow` |
| Solid colour | `/api/user-led/red` (or green / blue / yellow / purple / white) |
| Custom colour | `/api/user-led/custom?r=0&g=128&b=255` |
| Brightness | `/api/user-led/brightness?value=80` |
| Blink overlay | `/api/user-led/blink` / `/api/user-led/blink-off` |
| Turn off | `/api/user-led/off` |

---

## Technical Document

### Project structure

```
ESP/
├── platformio.ini                  Main config — select active board here
├── boards/
│   ├── platformio.esp32s3zero.ini  S3-Zero board settings
│   └── platformio.esp32c3supermini.ini
└── src/
    ├── main.cpp                    setup() / loop() entry point
    ├── config.h                    Pin assignments, WiFi, LED tunables
    ├── led.h / led.cpp             WS2812B driver (FastLED)
    ├── wifi_manager.h / .cpp       Dual-SSID WiFi with static IP
    ├── web_server.h / .cpp         HTTP server, all REST routes
    ├── bme680.h / bme680.cpp       BME680 I2C sensor driver
    ├── pins_info.h / pins_info.cpp Per-board GPIO capability tables
    └── data/
        ├── index.html              Single-page control panel
        ├── style.css               Responsive layout and badge styles
        ├── script.js               Polling, table rendering, API calls
        └── image.*                 Footer branding assets
```

### Module responsibilities

**`led.cpp`** — Drives the single WS2812B via FastLED. Maintains three independent state variables (`static_color`, `rainbow_mode`, `blink_mode`) that are composed in `led_update()` on every loop tick. Brightness is stored internally; if brightness is ever zeroed out and a colour command arrives, it auto-restores to `LED_BRIGHTNESS` so the LED is always visibly responsive.

**`wifi_manager.cpp`** — Tries `WIFI_SSID_1` then `WIFI_SSID_2` at boot; restarts the device if both fail. Assigns a static IP. Checks connectivity every `WIFI_CHECK_INTERVAL_MS` in the loop and attempts reconnect before restarting.

**`web_server.cpp`** — Registers all HTTP routes at boot. Serves LittleFS files for static assets and handles any unknown path via the `onNotFound` handler (new images or files appear automatically). JSON is built as plain `String` concatenation — no heap-heavy JSON library needed.

**`bme680.cpp`** — Initialises the sensor over I2C at boot. `bme680_update()` is called every loop tick but only samples when `SAMPLE_INTERVAL_MS` (5 s) has elapsed, caching the result. The web server returns the cached reading instantly without ever blocking.

**`pins_info.cpp`** — Compile-time tables mapping every valid GPIO to its IOMUX peripheral roles (ADC channel, UART, SPI, I2C, Touch, JTAG, internal flash/PSRAM). Also records onboard hardware (`WS2812B`, `USB D+/D-`, `BOOT button`) and firmware-reserved pins (I2C for BME680). The web server reads the GPIO output-enable register live to add an "Output active" status to pins that are currently driven.

### BME680 wiring (I2C mode)

| BME680 pin | ESP32-S3-Zero | ESP32-C3 Super Mini | Note |
|---|---|---|---|
| VCC | 3.3 V | 3.3 V | |
| GND | GND | GND | |
| SCL | GPIO 9 | GPIO 5 | I2C clock |
| SDA | GPIO 8 | GPIO 4 | I2C data |
| SDO | GND | GND | Sets I2C address 0x76 |
| CS | 3.3 V | 3.3 V | Pulls high → I2C mode (not SPI) |

### WiFi and IP

The device always connects as a station (STA mode). Static IP is configured in `config.h`:

```c
#define WIFI_STATIC_IP  192, 168,   1, 200
#define WIFI_GATEWAY    192, 168,   1,   1
#define WIFI_SUBNET     255, 255, 255,   0
```

### LED state machine

```
led_set_rainbow()  ──►  rainbow_mode = true
                         blink_mode unchanged

led_set_color(r,g,b) ──► rainbow_mode = false
                          static_color = (r,g,b)

led_set_blink(true) ──►  blink_mode = true
                          overlays 250 ms on/off onto current effect

led_set_brightness(n) ──► FastLED global scale set to n
                           current_brightness stored internally
```

`led_update()` runs every 30 ms (configurable via `LED_UPDATE_MS`) and composes the active state into `leds[0]` before calling `FastLED.show()`.

### Security note

The web server runs plain HTTP on port 80. There is no authentication. This is intentional for a local LAN device — adding TLS to an embedded device requires a self-signed certificate (which browsers still warn about) and imposes significant memory and CPU overhead. Keep the device on a trusted network.

---

## Build & Upload Instructions

### Prerequisites

- Visual Studio Code with the PlatformIO IDE extension installed
- USB cable connecting the ESP32 to your computer

### Select target board

In `platformio.ini`, set `default_envs` to one of:

```ini
default_envs = esp32s3zero_waveshare    ; Waveshare ESP32-S3-Zero
; default_envs = esp32c3supermini       ; ESP32-C3 Super Mini
```

### Build and flash firmware

```bash
# Via PlatformIO CLI:
pio run --target upload

# Or use the PlatformIO toolbar in VSCode: Build → Upload
```

### Upload filesystem (web assets)

The HTML/CSS/JS files must be uploaded to the LittleFS partition separately:

```bash
pio run --target uploadfs
```

> Both steps are required on first flash. After that, re-upload only what changed.

### Serial monitor

```bash
pio device monitor
```

Baud rate: `115200`. The exception decoder filter is active — crash backtraces are automatically decoded to source lines.

### Partition layout

The default `default.csv` partition table is used:
- `nvs` — 20 KB
- `otadata` — 8 KB  
- `app0` — 1 MB (firmware)
- `app1` — 1 MB (OTA slot)
- `spiffs` — 1.5 MB (LittleFS web assets)

---

## Specifications

### ESP32-S3-Zero (Waveshare)

| Parameter | Value |
|---|---|
| MCU | ESP32-S3FH4R2 |
| CPU | Xtensa LX7 dual-core, 240 MHz |
| Flash | 4 MB (QIO) |
| PSRAM | 2 MB OPI |
| GPIO count | 49 valid (0–21, 26–48) |
| ADC | ADC1: GPIO 1–10 (CH0–CH9) · ADC2: GPIO 11–20 (CH0–CH9) |
| Touch | GPIO 1–14 (T1–T14) |
| SPI2 (FSPI) | MOSI=11, MISO=13, SCK=12, CS0=10 |
| I2C0 | SDA=8, SCL=9 |
| UART0 | TX=43, RX=44 |
| USB | Native USB CDC/JTAG (GPIO 19/20) |
| LED | WS2812B on GPIO 21 |
| BOOT button | GPIO 0 (active low) |

### ESP32-C3 Super Mini

| Parameter | Value |
|---|---|
| MCU | ESP32-C3 |
| CPU | RISC-V single-core, 160 MHz |
| Flash | 4 MB (QIO) |
| PSRAM | None |
| GPIO count | 22 (0–21) |
| ADC | ADC1: GPIO 0–4 (CH0–CH4) · ADC2: GPIO 5 (CH0) |
| Touch | None |
| SPI2 | MOSI=6, MISO=5, SCK=4, CS0=7 |
| I2C0 | SDA=8, SCL=9 (default) |
| UART0 | TX=21, RX=20 |
| USB | Native USB CDC (GPIO 18/19) |
| BOOT button | GPIO 9 (active low) |

### BME680 Sensor

| Parameter | Value |
|---|---|
| Interface | I2C (this project) or SPI |
| I2C address | 0x76 (SDO→GND) or 0x77 (SDO→VCC) |
| Temperature range | −40 °C to +85 °C, ±1.0 °C |
| Humidity range | 0–100 % RH, ±3 % |
| Pressure range | 300–1100 hPa, ±1 hPa |
| Gas sensor | VOC / IAQ indicator (raw resistance in kΩ) |
| Supply voltage | 1.7–3.6 V |

### Firmware dependencies

| Library | Version | Purpose |
|---|---|---|
| FastLED | ^3.7.0 | WS2812B LED driver |
| Adafruit BME680 Library | ^2.0.4 | BME680 sensor driver |
| Arduino ESP32 (espressif32) | platform | Framework, WiFi, WebServer, LittleFS, Wire |

---

## API Reference

All endpoints are `GET`. Base URL: `http://<device-ip>/`

### System

| Endpoint | Response | Description |
|---|---|---|
| `/` | HTML | Main control panel page |
| `/api/board` | Plain text | Board name string |
| `/api/temp` | JSON | `{"celsius":45.2,"fahrenheit":113.4}` |
| `/api/monitoring` | JSON array | Heap, PSRAM, flash, and LittleFS usage with used/free bytes and percentages |
| `/api/pins` | JSON array | All valid GPIO pins with capabilities, onboard/reserved status, and live output-enable state |
| `/api/help` | JSON array | All registered endpoints with method, path, description, and parameter hints |

### BME680 Environmental Sensor

| Endpoint | Response | Description |
|---|---|---|
| `/api/bme680/monitor` | JSON | `{"ok":true,"temperature":23.5,"humidity":45.1,"pressure":1013.2,"gas_kohm":120.4,"altitude":15.0}` — or `{"ok":false}` if sensor is not connected |

### RGB LED

| Endpoint | Parameters | Description |
|---|---|---|
| `/api/user-led` | — | LED pin info |
| `/api/user-led/rainbow` | — | Start HSV rainbow cycle |
| `/api/user-led/red` | — | Set solid red |
| `/api/user-led/green` | — | Set solid green |
| `/api/user-led/blue` | — | Set solid blue |
| `/api/user-led/yellow` | — | Set solid yellow |
| `/api/user-led/purple` | — | Set solid purple |
| `/api/user-led/white` | — | Set solid white |
| `/api/user-led/off` | — | Turn LED off (colour → black) |
| `/api/user-led/custom` | `r`, `g`, `b` (0–255) | Set arbitrary RGB colour |
| `/api/user-led/brightness` | `value` (0–255) | Set global brightness scale |
| `/api/user-led/blink` | — | Enable 250 ms on / 250 ms off blink overlay |
| `/api/user-led/blink-off` | — | Disable blink, resume solid effect |

---

## Sources

### Board documentation

- [Waveshare ESP32-S3-Zero Wiki](https://www.waveshare.com/wiki/ESP32-S3-Zero)
- [Seeed XIAO ESP32-C3 Getting Started](https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/)

### Espressif technical references

- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)
- [ESP32-C3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-c3_technical_reference_manual_en.pdf)
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- [ESP32-C3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf)

### Sensor

- [Bosch BME680 Datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme680-ds001.pdf)

### Libraries and frameworks

- [Arduino ESP32 (arduino-esp32)](https://github.com/espressif/arduino-esp32)
- [PlatformIO Documentation](https://docs.platformio.org/)
- [FastLED Library](https://github.com/FastLED/FastLED)
- [Adafruit BME680 Library](https://github.com/adafruit/Adafruit_BME680)

### Arduino variant pin references (used for GPIO capability tables)

- `framework-arduinoespressif32/variants/esp32s3/pins_arduino.h`
- `framework-arduinoespressif32/variants/esp32c3/pins_arduino.h`
- `framework-arduinoespressif32/tools/sdk/esp32s3/include/soc/esp32s3/include/soc/`
- `framework-arduinoespressif32/tools/sdk/esp32c3/include/soc/esp32c3/include/soc/`
