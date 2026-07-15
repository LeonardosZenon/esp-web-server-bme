#include "wifi_manager.h"
#include "config.h"
#include "led.h"
#include <WiFi.h>

static bool try_connect(const char* ssid, const char* password) {
    Serial.printf("[WiFi] Trying \"%s\"...\n", ssid);
    WiFi.begin(ssid, password);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_CONNECT_TIMEOUT_MS) {
            WiFi.disconnect(true);
            return false;
        }
        led_blink_connecting();
        delay(50);
    }
    Serial.println();
    return true;
}

void wifi_init() {
    WiFi.mode(WIFI_STA);

    IPAddress ip(WIFI_STATIC_IP);
    IPAddress gw(WIFI_GATEWAY);
    IPAddress sn(WIFI_SUBNET);
    WiFi.config(ip, gw, sn);

    if (try_connect(WIFI_SSID_1, WIFI_PASSWORD_1) ||
        try_connect(WIFI_SSID_2, WIFI_PASSWORD_2)) {
        Serial.print("[WiFi] Connected, IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("[WiFi] Both networks failed, restarting...");
        ESP.restart();
    }
}

void wifi_check() {
    if (WiFi.status() == WL_CONNECTED) return;

    Serial.println("[WiFi] Lost connection, reconnecting...");
    WiFi.reconnect();

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_RECONNECT_TIMEOUT_MS) {
            Serial.println("[WiFi] Reconnect timed out, restarting...");
            ESP.restart();
        }
        delay(500);
        Serial.print(".");
    }

    Serial.print("\n[WiFi] Reconnected, IP: ");
    Serial.println(WiFi.localIP());
}

bool wifi_connected() {
    return WiFi.status() == WL_CONNECTED;
}
