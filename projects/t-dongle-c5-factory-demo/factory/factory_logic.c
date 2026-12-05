// SPDX-License-Identifier: MIT
// Behaviour of the LILYGO T-Dongle-C5 Factory example that does not touch
// hardware: the BOOT button state machine, the RGB LED colour and the SD card
// write/read test. The host simulation compiles this file unchanged.
#include "factory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "esp_log.h"

static const char *TAG = "factory";

// lib/Button/LilyGo_Button.h
#define LONGPRESS_MS 1200
#define DOUBLECLICK_MS 400

void factory_button_init(factory_button_t *button, uint32_t debounce_ms)
{
    memset(button, 0, sizeof(*button));
    button->prev_high = true;
    button->curr_high = true;
    button->debounce_ms = debounce_ms;
}

// Same branch order as LilyGo_Button::update().
factory_btn_event_t factory_button_update(factory_button_t *button, bool level_high, uint64_t now_ms)
{
    button->prev_high = button->curr_high;
    button->curr_high = level_high;

    if (button->prev_high && !button->curr_high) {
        button->down_ms = now_ms;
        button->pressed_triggered = false;
        button->click_count++;
        button->click_ms = button->down_ms;
    } else if (!button->prev_high && button->curr_high) {
        button->down_time_ms = (uint32_t)(now_ms - button->down_ms);
        if (button->down_time_ms >= button->debounce_ms) {
            return FACTORY_BTN_RELEASED;
        }
    } else if (!button->curr_high && !button->pressed_triggered &&
               (now_ms - button->down_ms >= button->debounce_ms && !button->long_pressed_detected)) {
        button->long_down_ms = now_ms;
        button->pressed_triggered = true;
        return FACTORY_BTN_PRESSED;
    } else if (button->pressed_triggered && (now_ms - button->long_down_ms) > LONGPRESS_MS &&
               !button->long_pressed_detected) {
        button->pressed_triggered = false;
        button->long_pressed_detected = true;
        return FACTORY_BTN_LONG_PRESSED;
    } else if (button->curr_high && now_ms - button->click_ms > DOUBLECLICK_MS) {
        factory_btn_event_t event = FACTORY_BTN_NONE;
        if (button->long_pressed_detected) {
            button->long_pressed_detected = false;
            button->click_count = 0;
        }
        if (button->click_count > 0) {
            button->long_down_ms = 0;
            button->pressed_triggered = false;
            switch (button->click_count) {
            case 1:
                event = FACTORY_BTN_CLICK;
                break;
            case 2:
                event = FACTORY_BTN_DOUBLE_CLICK;
                break;
            case 3:
                event = FACTORY_BTN_TRIPLE_CLICK;
                break;
            default:
                break;
            }
        }
        button->click_count = 0;
        button->click_ms = 0;
        return event;
    }
    return FACTORY_BTN_NONE;
}

// examples/Factory/Factory.ino led_task(). Arduino millis() is a 32-bit unsigned long.
factory_rgb_t factory_led_color(uint64_t now_ms)
{
    const double pi = 3.14159265358979323846;
    unsigned long time = (unsigned long)(uint32_t)now_ms;
    double raw_red = (sin(time / 3000.0 * 2 * pi) + 1) / 2;
    double raw_green = (sin(time / 3000.0 * 2 * pi + 2) + 1) / 2;
    double raw_blue = (sin(time / 3000.0 * 2 * pi + 4) + 1) / 2;

    factory_rgb_t color = {
        .red = (uint8_t)(pow(raw_red, 2.2) * 255),
        .green = (uint8_t)(pow(raw_green, 2.2) * 255),
        .blue = (uint8_t)(pow(raw_blue, 2.2) * 255),
    };
    return color;
}

// APA102::startFrame(), sendColor() and endFrame(1) from lib/apa102-arduino.
size_t factory_apa102_frame(uint8_t out[FACTORY_APA102_FRAME_BYTES], factory_rgb_t color, uint8_t brightness)
{
    memset(out, 0, 4); // Start frame
    out[4] = 0xe0 | brightness;
    out[5] = color.blue;
    out[6] = color.green;
    out[7] = color.red;
    // endFrame(count) sends (count + 14) / 16 zero bytes: none for one LED.
    return FACTORY_APA102_FRAME_BYTES;
}

// examples/Factory/Factory.ino writeFile() and readFile().
static bool write_file(const char *path, const char *message)
{
    ESP_LOGI(TAG, "Writing file: %s", path);
    FILE *file = fopen(path, "w");
    if (!file) {
        ESP_LOGE(TAG, "Failed to open file for writing");
        return false;
    }
    bool ok = fputs(message, file) >= 0;
    ok = (fclose(file) == 0) && ok;
    if (ok) {
        ESP_LOGI(TAG, "File written");
    } else {
        ESP_LOGE(TAG, "Write failed");
    }
    return ok;
}

static bool read_file(const char *path)
{
    ESP_LOGI(TAG, "Reading file: %s", path);
    FILE *file = fopen(path, "r");
    if (!file) {
        ESP_LOGE(TAG, "Failed to open file for reading");
        return false;
    }
    // The test message is at most 49 characters, so one log line holds the file.
    char text[64];
    size_t len = fread(text, 1, sizeof(text) - 1, file);
    text[len] = '\0';
    bool ok = !ferror(file);
    fclose(file);
    ESP_LOGI(TAG, "Read from file: %s", text);
    return ok;
}

bool factory_sd_test_once(const char *mount_point, unsigned count)
{
    char path[64];
    char message[50];
    snprintf(path, sizeof(path), "%s/test.txt", mount_point);
    snprintf(message, sizeof(message), "T-Dongle-C5 SD Test #%u", count);
    bool written = write_file(path, message);
    bool read = read_file(path);
    return written && read;
}
