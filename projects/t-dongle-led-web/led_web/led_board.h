// SPDX-License-Identifier: MIT
// T-Dongle-S3 and T-Dongle-C5 hardware: the same 0.96" 160x80 ST7735 panel, one
// APA102 RGB LED and the BOOT button, on different pins. The T-Dongle-S2 has a
// 1.14" 240x135 ST7789 panel and a single red LED instead of the RGB LED, so its
// screen shows a virtual light (LED_UI_VIRTUAL_LIGHT in led_ui.h).
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "led_logic.h"
#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32S3
// Xinyuan-LilyGO/T-Dongle-S3 examples/factory_screen
#define BOARD_NAME "T-Dongle-S3"
#define PIN_LCD_MOSI 3
#define PIN_LCD_MISO -1
#define PIN_LCD_SCK 5
#define PIN_LCD_CS 4
#define PIN_LCD_DC 2
#define PIN_LCD_RST 1
#define PIN_LCD_BL 38
#define LCD_BL_ON 0
#define PIN_LED_DI 40
#define PIN_LED_CI 39
#define PIN_BOOT 0
#define PIN_SD_CS -1
#define LCD_PCLK_HZ (40 * 1000 * 1000)
#elif CONFIG_IDF_TARGET_ESP32C5
// Xinyuan-LilyGO/T-Dongle-C5 examples/Factory/pin_config.h. The microSD card
// shares the LCD bus, so its chip select is held high.
#define BOARD_NAME "T-Dongle-C5"
#define PIN_LCD_MOSI 2
#define PIN_LCD_MISO -1
#define PIN_LCD_SCK 6
#define PIN_LCD_CS 10
#define PIN_LCD_DC 3
#define PIN_LCD_RST 1
#define PIN_LCD_BL 0
#define LCD_BL_ON 0
#define PIN_LED_DI 5
#define PIN_LED_CI 4
#define PIN_BOOT 28
#define PIN_SD_CS 23
#define LCD_PCLK_HZ (20 * 1000 * 1000)
#elif CONFIG_IDF_TARGET_ESP32S2
// Xinyuan-LilyGO/T-Dongle-ESP32S2 schematic.pdf and example/factory/pin_config.h.
// The backlight is switched by an NPN transistor (active high). The red LED2 on
// GPIO39 is the only programmable LED. The microSD card has its own SPI pins.
#define BOARD_NAME "T-Dongle-S2"
#define PIN_LCD_MOSI 35
#define PIN_LCD_MISO -1
#define PIN_LCD_SCK 36
#define PIN_LCD_CS 34
#define PIN_LCD_DC 37
#define PIN_LCD_RST 38
#define PIN_LCD_BL 33
#define LCD_BL_ON 1
#define PIN_LED_MONO 39
#define PIN_BOOT 0
#define PIN_SD_CS -1
#define LCD_PCLK_HZ (26 * 1000 * 1000)
#else
#error "Unsupported target: build for lilygo/t-dongle-s3, lilygo/t-dongle-c5 or lilygo/t-dongle-s2"
#endif

// Backlight, LED and button GPIOs, then the LCD and the LVGL display driver.
void led_board_init(void);
// Runs LVGL from its own task. Call after the screen is built.
void led_board_start_lvgl(void);
void led_board_led_write(led_rgb_t color, uint8_t level);
bool led_board_boot_pressed(void);
