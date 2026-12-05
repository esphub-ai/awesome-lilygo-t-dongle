// SPDX-License-Identifier: MIT
// The 160x80 status screen. Hardware independent: the host simulation renders it.
#pragma once

#include "led_logic.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LED_UI_WIDTH 160
#define LED_UI_HEIGHT 80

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
