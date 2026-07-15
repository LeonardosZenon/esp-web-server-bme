#include "web_server.h"
#include "pins_info.h"
#include "config.h"
#include "led.h"
#include "bme680.h"
#include <WebServer.h>
#include <LittleFS.h>
#include <driver/gpio.h>
#include <soc/soc_caps.h>
#include <soc/gpio_reg.h>

static WebServer server(80);

// ── API documentation ─────────────────────────────────────────────────────
// Add one entry here whenever you register a new server.on() route.
// params: comma-separated list of "name:placeholder" for query parameters.
// Empty string means no parameters. The browser UI generates inputs from this.
struct EndpointDoc
{
    const char *method;
    const char *path;
    const char *description;
    const char *params;
};
static const EndpointDoc ENDPOINTS[] = {
    {"GET", "/", "Main HTML page", ""},
    {"GET", "/style.css", "CSS stylesheet", ""},
    {"GET", "/script.js", "JavaScript file", ""},
    {"GET", "/api", "Redirects to /api/help", ""},
    {"GET", "/api/board", "Board name as plain text", ""},
    {"GET", "/api/pins", "All valid GPIO pins with function and onboard status", ""},
    {"GET", "/api/temp", "CPU temperature in Celsius and Fahrenheit", ""},
    {"GET", "/api/user-led", "LED pin info (pin, label, function)", ""},
    {"GET", "/api/user-led/rainbow", "Start rainbow cycling effect", ""},
    {"GET", "/api/user-led/red", "Set LED to red", ""},
    {"GET", "/api/user-led/green", "Set LED to green", ""},
    {"GET", "/api/user-led/blue", "Set LED to blue", ""},
    {"GET", "/api/user-led/yellow", "Set LED to yellow", ""},
    {"GET", "/api/user-led/purple", "Set LED to purple", ""},
    {"GET", "/api/user-led/white", "Set LED to white", ""},
    {"GET", "/api/user-led/off", "Turn LED off", ""},
    {"GET", "/api/user-led/custom", "Set custom RGB color (0-255 each)", "r:0-255,g:0-255,b:0-255"},
    {"GET", "/api/user-led/brightness", "Set LED brightness (0-255)", "value:0-255"},
    {"GET", "/api/user-led/blink", "Enable 250ms on / 250ms off blink over current effect", ""},
    {"GET", "/api/user-led/blink-off",  "Disable blink, resume solid effect",                          ""},
    {"GET", "/api/monitoring",          "CPU freq, heap, PSRAM, flash and filesystem usage",           ""},
    {"GET", "/api/bme680/monitor",      "BME680 environment: temperature, humidity, pressure, gas, altitude", ""},
    {"GET", "/api/help",                "All API endpoints with method and description",               ""},
};

// ── Helpers ───────────────────────────────────────────────────────────────
static void serve_file(const char *path, const char *mime)
{
    File f = LittleFS.open(path, "r");
    if (!f) { server.send(404, "text/plain", "Not found"); return; }
    server.streamFile(f, mime);
    f.close();
}

static String mime_for(const String& path)
{
    if (path.endsWith(".html"))              return "text/html";
    if (path.endsWith(".css"))               return "text/css";
    if (path.endsWith(".js"))                return "application/javascript";
    if (path.endsWith(".png"))               return "image/png";
    if (path.endsWith(".jpg")
     || path.endsWith(".jpeg"))              return "image/jpeg";
    if (path.endsWith(".svg"))               return "image/svg+xml";
    if (path.endsWith(".ico"))               return "image/x-icon";
    if (path.endsWith(".json"))              return "application/json";
    return "application/octet-stream";
}

static void send_color_response(const char *name, uint8_t r, uint8_t g, uint8_t b)
{
    led_set_color(r, g, b);
    String json = "{\"color\":\"";
    json += name;
    json += "\",\"r\":";
    json += r;
    json += ",\"g\":";
    json += g;
    json += ",\"b\":";
    json += b;
    json += '}';
    server.send(200, "application/json", json);
}

// ── Route registration ────────────────────────────────────────────────────
void web_server_init()
{
    if (!LittleFS.begin())
    {
        Serial.println("[Web] LittleFS mount failed — upload filesystem first");
        return;
    }

    server.on("/", []()
              { serve_file("/index.html", "text/html"); });
    server.on("/style.css", []()
              { serve_file("/style.css", "text/css"); });
    server.on("/script.js", []()
              { serve_file("/script.js", "application/javascript"); });

    server.on("/api", []()
              { server.sendHeader("Location", "/api/help"); server.send(301); });

    server.on("/api/board", []()
              { server.send(200, "text/plain", BOARD_NAME); });

    server.on("/api/temp", []()
              {
        float c = temperatureRead();
        String json = "{\"celsius\":";
        json += String(c, 1);
        json += ",\"fahrenheit\":";
        json += String(c * 1.8f + 32.0f, 1);
        json += '}';
        server.send(200, "application/json", json); });

    server.on("/api/pins", []()
              {
        String json = "[";
        bool first = true;
        for (int i = 0; i < SOC_GPIO_PIN_COUNT; i++) {
            if (!GPIO_IS_VALID_GPIO(i)) continue;
            PinInfo info = pin_get_info(i);

            // Read the GPIO output-enable bit from hardware registers.
            bool outEn = (i < 32)
                ? ((REG_READ(GPIO_ENABLE_REG)        >> i)        & 1)
                : ((REG_READ(GPIO_ENABLE1_REG)       >> (i - 32)) & 1);

            if (!first) json += ',';
            first = false;
            char label[8];
            snprintf(label, sizeof(label), "GPIO%d", i);
            json += "{\"pin\":";            json += i;
            json += ",\"label\":\"";        json += label; json += '"';
            json += ",\"capabilities\":";
            if (info.capabilities) { json += '"'; json += info.capabilities; json += '"'; }
            else json += "null";
            json += ",\"onboard\":";
            if (info.onboard)  { json += '"'; json += info.onboard;  json += '"'; }
            else json += "null";
            json += ",\"reserved\":";
            if (info.reserved) { json += '"'; json += info.reserved; json += '"'; }
            else json += "null";
            json += ",\"output\":"; json += outEn ? "true" : "false";
            json += '}';
        }
        json += ']';
        server.send(200, "application/json", json); });

    server.on("/api/user-led", []()
              {
        PinInfo info = pin_get_info(PIN_RGB_LED);
        char label[8];
        snprintf(label, sizeof(label), "GPIO%d", PIN_RGB_LED);
        String json = "{\"pin\":";        json += PIN_RGB_LED;
        json += ",\"label\":\"";    json += label; json += '"';
        json += ",\"function\":\""; json += (info.onboard ? info.onboard : "RGB LED"); json += '"';
        json += ",\"onboard\":true}";
        server.send(200, "application/json", json); });

    server.on("/api/user-led/rainbow", []()
              {
        led_set_rainbow();
        server.send(200, "application/json", "{\"rainbow\":true}"); });

    server.on("/api/user-led/brightness", []()
              {
        int value = constrain(server.arg("value").toInt(), 0, 255);
        led_set_brightness((uint8_t)value);
        String json = "{\"brightness\":"; json += led_get_brightness(); json += '}';
        server.send(200, "application/json", json); });

    server.on("/api/user-led/blink", []()
              {
        led_set_blink(true);
        server.send(200, "application/json", "{\"blink\":true}"); });

    server.on("/api/user-led/blink-off", []()
              {
        led_set_blink(false);
        server.send(200, "application/json", "{\"blink\":false}"); });

    server.on("/api/user-led/red", []()
              { send_color_response("red", 255, 0, 0); });
    server.on("/api/user-led/green", []()
              { send_color_response("green", 0, 255, 0); });
    server.on("/api/user-led/blue", []()
              { send_color_response("blue", 0, 0, 255); });
    server.on("/api/user-led/yellow", []()
              { send_color_response("yellow", 255, 255, 0); });
    server.on("/api/user-led/purple", []()
              { send_color_response("purple", 128, 0, 255); });
    server.on("/api/user-led/white", []()
              { send_color_response("white", 255, 255, 255); });
    server.on("/api/user-led/off", []()
              { send_color_response("off", 0, 0, 0); });

    server.on("/api/user-led/custom", []()
              {
        int r = constrain(server.arg("r").toInt(), 0, 255);
        int g = constrain(server.arg("g").toInt(), 0, 255);
        int b = constrain(server.arg("b").toInt(), 0, 255);
        send_color_response("custom", r, g, b); });

    server.on("/api/monitoring", []() {
        // Helper lambda: append one resource object to a String
        auto append = [](String& j, const char* name,
                         size_t total, size_t used, size_t avail) {
            int usedPct  = total ? (int)(100UL * used  / total) : 0;
            int availPct = total ? (int)(100UL * avail / total) : 0;
            j += "{\"resource\":\""; j += name;     j += '"';
            j += ",\"total\":";      j += total;
            j += ",\"used\":";       j += used;
            j += ",\"used_pct\":";   j += usedPct;
            j += ",\"free\":";       j += avail;
            j += ",\"free_pct\":";   j += availPct;
            j += '}';
        };

        size_t heapTotal   = ESP.getHeapSize();
        size_t heapFree    = ESP.getFreeHeap();
        size_t psramTotal  = ESP.getPsramSize();
        size_t psramFree   = ESP.getFreePsram();
        size_t flashTotal  = ESP.getFlashChipSize();
        size_t sketchUsed  = ESP.getSketchSize();
        size_t sketchFree  = ESP.getFreeSketchSpace();
        size_t fsTotal     = LittleFS.totalBytes();
        size_t fsUsed      = LittleFS.usedBytes();

        String json = "[";
        append(json, "Heap (RAM)",  heapTotal,  heapTotal - heapFree,  heapFree);
        if (psramTotal > 0) {
            json += ',';
            append(json, "PSRAM", psramTotal, psramTotal - psramFree, psramFree);
        }
        json += ',';
        append(json, "Flash (firmware)", flashTotal, sketchUsed, sketchFree);
        json += ',';
        append(json, "LittleFS", fsTotal, fsUsed, fsTotal - fsUsed);
        json += ']';
        server.send(200, "application/json", json);
    });

    server.on("/api/bme680/monitor", []() {
        const Bme680Reading& r = bme680_get();
        String json;
        if (!r.ok) {
            json = "{\"ok\":false}";
        } else {
            json  = "{\"ok\":true";
            json += ",\"temperature\":"; json += String(r.temperature, 1);
            json += ",\"humidity\":";    json += String(r.humidity, 1);
            json += ",\"pressure\":";    json += String(r.pressure, 1);
            json += ",\"gas_kohm\":";    json += String(r.gas_kohm, 1);
            json += ",\"altitude\":";    json += String(r.altitude, 1);
            json += '}';
        }
        server.send(200, "application/json", json);
    });

    server.on("/api/help", []()
              {
        String json = "[";
        for (int i = 0; i < (int)(sizeof(ENDPOINTS) / sizeof(ENDPOINTS[0])); i++) {
            if (i > 0) json += ',';
            json += "{\"method\":\"";      json += ENDPOINTS[i].method;      json += '"';
            json += ",\"path\":\"";        json += ENDPOINTS[i].path;        json += '"';
            json += ",\"description\":\""; json += ENDPOINTS[i].description; json += '"';
            json += ",\"params\":\"";      json += ENDPOINTS[i].params;      json += '"';
            json += '}';
        }
        json += ']';
        server.send(200, "application/json", json); });

    // Serve any file that exists in LittleFS; return 404 only if truly missing.
    // New static files (images, fonts, etc.) work without any code changes.
    server.onNotFound([]() {
        String path = server.uri();
        if (LittleFS.exists(path)) {
            serve_file(path.c_str(), mime_for(path).c_str());
        } else {
            server.send(404, "text/plain", "Not found: " + path);
        }
    });

    server.begin();
    Serial.println("[Web] Server started on port 80");
}

void web_server_handle()
{
    server.handleClient();
}
