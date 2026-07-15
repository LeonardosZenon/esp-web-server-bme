#pragma once
#include <stdint.h>

void led_init();
void led_update();
void led_blink_connecting();

void led_set_color(uint8_t r, uint8_t g, uint8_t b);
void led_set_rainbow();
bool led_is_rainbow();
void led_set_brightness(uint8_t brightness);
uint8_t led_get_brightness();
void led_set_blink(bool on);
bool led_is_blinking();
