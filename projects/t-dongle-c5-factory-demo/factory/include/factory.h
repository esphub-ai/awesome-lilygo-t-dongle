// SPDX-License-Identifier: MIT
// Native ESP-IDF port of the LILYGO T-Dongle-C5 Factory example
// (Xinyuan-LilyGO/T-Dongle-C5, examples/Factory). See ../NOTICE.md.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Pins from the upstream include/pin_config.h and examples/Factory/pin_config.h.
#define FACTORY_SPI_MOSI 2
#define FACTORY_SPI_MISO 7
#define FACTORY_SPI_SCK 6
#define FACTORY_LCD_BL 0
#define FACTORY_LCD_RST 1
#define FACTORY_LCD_DC 3
#define FACTORY_LCD_CS 10
#define FACTORY_LED_CI 4
#define FACTORY_LED_DI 5
#define FACTORY_SD_CS 23
#define FACTORY_BOOT_BTN 28

// The panel is 80x160; the example runs it in landscape (setRotation(3)).
#define FACTORY_LCD_WIDTH 160
#define FACTORY_LCD_HEIGHT 80

// ---------------------------------------------------------------------------
// Hardware-independent parts. They hold all of the example's behaviour and are
// also compiled unchanged by the host simulation.
// ---------------------------------------------------------------------------

// Port of LilyGo_Button (lib/Button), which reports at most one event per update.
typedef enum {
    FACTORY_BTN_NONE,
    FACTORY_BTN_PRESSED,
    FACTORY_BTN_RELEASED,
    FACTORY_BTN_CLICK,
    FACTORY_BTN_LONG_PRESSED,
    FACTORY_BTN_DOUBLE_CLICK,
    FACTORY_BTN_TRIPLE_CLICK,
} factory_btn_event_t;

typedef struct {
    bool prev_high;
    bool curr_high;
    uint8_t click_count;
    uint64_t click_ms;
    uint64_t down_ms;
    uint64_t long_down_ms;
    uint32_t debounce_ms;
    uint32_t down_time_ms;
    bool pressed_triggered;
    bool long_pressed_detected;
} factory_button_t;

void factory_button_init(factory_button_t *button, uint32_t debounce_ms);
// level_high is the pin level (the BOOT button pulls it low while pressed).
factory_btn_event_t factory_button_update(factory_button_t *button, bool level_high, uint64_t now_ms);

// The Factory led_task colour: a 3 s rainbow cycle with gamma 2.2.
typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} factory_rgb_t;

#define FACTORY_LED_BRIGHTNESS 10 // Of 31, as in the example.
#define FACTORY_APA102_FRAME_BYTES 8 // Start frame plus one LED; one LED needs no end bytes.

factory_rgb_t factory_led_color(uint64_t now_ms);
// Encodes the APA102 frame the Pololu library sends for one LED.
size_t factory_apa102_frame(uint8_t out[FACTORY_APA102_FRAME_BYTES], factory_rgb_t color, uint8_t brightness);

// The Factory sd_test_task body: write "T-Dongle-C5 SD Test #<count>" to
// <mount>/test.txt and read it back. Returns true if both steps worked.
bool factory_sd_test_once(const char *mount_point, unsigned count);

// Values shown on the info screen.
typedef struct {
    bool sd_mounted;
    uint64_t card_mb;
    bool wifi_connected;
    bool wifi_gave_up; // The example gives up after 10 s without a connection.
    char ssid[33];
    int rssi;
} factory_status_t;

typedef void (*factory_status_reader_t)(factory_status_t *status);

// Builds the Factory screen on lv_scr_act() and refreshes it every second from
// read_status. Call with the LVGL lock held (before the LVGL task starts).
void factory_ui_create(bool sd_mounted, factory_status_reader_t read_status);

// ---------------------------------------------------------------------------
// ESP32-C5 hardware layer (factory_board.c).
// ---------------------------------------------------------------------------

// Runs the Factory setup(): SD card, display, LVGL, LED and button tasks.
// Wi-Fi is left to EspHub (eh_manage_wifi()).
void tdongle_factory_main(void);

#ifdef __cplusplus
}
#endif
