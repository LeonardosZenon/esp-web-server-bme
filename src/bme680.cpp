#include "bme680.h"
#include "config.h"
#include <Wire.h>
#include <Adafruit_BME680.h>

#define BME680_I2C_ADDR   0x76        // SDO tied to GND
#define SEA_LEVEL_HPA     1013.25f
#define SAMPLE_INTERVAL_MS 5000UL

static Adafruit_BME680 bme;
static Bme680Reading   last = {};
static unsigned long   last_sample = 0;
static bool            initialized = false;

void bme680_init()
{
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    if (!bme.begin(BME680_I2C_ADDR)) {
        Serial.println("[BME680] Sensor not found at 0x76 — check wiring");
        return;
    }
    bme.setTemperatureOversampling(BME680_OS_8X);
    bme.setHumidityOversampling(BME680_OS_2X);
    bme.setPressureOversampling(BME680_OS_4X);
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
    bme.setGasHeater(320, 150);   // 320 °C for 150 ms
    initialized = true;
    Serial.println("[BME680] Sensor ready");
}

void bme680_update()
{
    if (!initialized) return;
    if (millis() - last_sample < SAMPLE_INTERVAL_MS) return;
    last_sample = millis();

    if (!bme.performReading()) {
        last.ok = false;
        return;
    }
    last.temperature = bme.temperature;
    last.humidity    = bme.humidity;
    last.pressure    = bme.pressure / 100.0f;
    last.gas_kohm    = bme.gas_resistance / 1000.0f;
    last.altitude    = bme.readAltitude(SEA_LEVEL_HPA);
    last.ok          = true;
}

const Bme680Reading& bme680_get()
{
    return last;
}
