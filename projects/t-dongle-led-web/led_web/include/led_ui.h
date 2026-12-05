// SPDX-License-Identifier: MIT
// The status screen. Hardware independent: the host simulation renders it.
#pragma once

#include "led_logic.h"
#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

#if CONFIG_IDF_TARGET_ESP32S2
// T-Dongle-S2: 1.14" 240x135 ST7789 and no RGB LED, so the screen shows the light.
#define LED_UI_WIDTH 240
#define LED_UI_HEIGHT 135
#define LED_UI_VIRTUAL_LIGHT 1
#else
// T-Dongle-S3 and T-Dongle-C5: 0.96" 160x80 ST7735 next to the APA102 LED.
#define LED_UI_WIDTH 160
#define LED_UI_HEIGHT 80
#define LED_UI_VIRTUAL_LIGHT 0
#endif

typedef struct {
    led_settings_t settings;
    led_rgb_t live; // The color the LED shows now, before the brightness is applied
    char ip[16];    // Empty while Wi-Fi is not connected
} led_ui_status_t;

typedef void (*led_ui_reader_t)(led_ui_status_t *status);

// Builds the screen on the default LVGL display and refreshes it every 40 ms from read.
void led_ui_create(led_ui_reader_t read);

#ifdef __cplusplus
}
#endif
