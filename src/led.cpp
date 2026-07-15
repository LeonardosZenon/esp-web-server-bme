#include "led.h"
#include "config.h"
#include <FastLED.h>

static CRGB     leds[LED_COUNT];
static CRGB     static_color      = CRGB::Black;
static uint8_t  hue               = 0;
static uint8_t  current_brightness = LED_BRIGHTNESS;
static unsigned long lastUpdate   = 0;
static bool     rainbow_mode      = true;
static bool     blink_mode        = false;

// Restores brightness to the default if it was zeroed (e.g. after a mistaken
// brightness=0 call), so setting a colour always produces visible output.
static void restore_brightness_if_zero() {
    if (current_brightness == 0) {
        current_brightness = LED_BRIGHTNESS;
        FastLED.setBrightness(current_brightness);
    }
}

void led_init() {
    FastLED.addLeds<WS2812B, PIN_RGB_LED, RGB>(leds, LED_COUNT);
    FastLED.setBrightness(current_brightness);
    FastLED.show();
}

void led_update() {
    if (!rainbow_mode && !blink_mode) return;

    unsigned long now = millis();
    if (now - lastUpdate < LED_UPDATE_MS) return;
    lastUpdate = now;

    CRGB color = rainbow_mode ? CRGB(CHSV(hue, 255, 255)) : static_color;
    if (rainbow_mode) hue += LED_HUE_STEP;

    leds[0] = (blink_mode && (now % 500) >= 250) ? CRGB::Black : color;
    FastLED.show();
}

void led_blink_connecting() {
    leds[0] = (millis() % 1000) < 100 ? CRGB::Red : CRGB::Black;
    FastLED.show();
}

void led_set_color(uint8_t r, uint8_t g, uint8_t b) {
    rainbow_mode = false;
    // Turning the LED off intentionally keeps whatever brightness is set.
    // Turning it on while brightness was zeroed out restores the default so
    // the colour is actually visible.
    if (r != 0 || g != 0 || b != 0) restore_brightness_if_zero();
    static_color = CRGB(r, g, b);
    leds[0] = static_color;
    FastLED.show();
}

void led_set_rainbow() {
    restore_brightness_if_zero();
    rainbow_mode = true;
}

bool led_is_rainbow() {
    return rainbow_mode;
}

void led_set_brightness(uint8_t brightness) {
    current_brightness = brightness;
    FastLED.setBrightness(current_brightness);
    FastLED.show();
}

uint8_t led_get_brightness() {
    return current_brightness;
}

void led_set_blink(bool on) {
    if (on) restore_brightness_if_zero();
    blink_mode = on;
}

bool led_is_blinking() {
    return blink_mode;
}
