#include <Arduino.h>
#include <LittleFS.h>

#include "config.h"
#include "wifi_manager.h"
#include "led.h"
#include "web_server.h"
#include "bme680.h"

static unsigned long lastWifiCheck = 0;

void setup()
{
    Serial.begin(BAUD_RATE);
    delay(1000);
    led_init();
    bme680_init();
    wifi_init();
    web_server_init();
}

void loop()
{
    if (millis() - lastWifiCheck >= WIFI_CHECK_INTERVAL_MS)
    {
        lastWifiCheck = millis();
        wifi_check();
    }

    led_update();
    bme680_update();
    web_server_handle();

    // your code here
}