// SPDX-License-Identifier: MIT
// The LVGL screen of the LILYGO T-Dongle-C5 Factory example (setup() and
// lvgl_update_cb() in examples/Factory/Factory.ino). The host simulation
// compiles this file unchanged.
#include "factory.h"

#include <inttypes.h>
#include <stdio.h>

#include "lvgl.h"

static lv_obj_t *s_sd_size_label;
static lv_obj_t *s_wifi_status_label;
static lv_obj_t *s_wifi_rssi_label;
static factory_status_reader_t s_read_status;

static void update_cb(lv_timer_t *timer)
{
    (void)timer;
    factory_status_t status = {0};
    s_read_status(&status);

    char text[48];
    // WiFi.RSSI() reads 0 while the station is not connected.
    snprintf(text, sizeof(text), "Rssi: %d dBm", status.wifi_connected ? status.rssi : 0);
    lv_label_set_text(s_wifi_rssi_label, text);
    snprintf(text, sizeof(text), "Size: %" PRIu64 "MB", status.card_mb);
    lv_label_set_text(s_sd_size_label, text);

    // The example tried a hard-coded network once for 10 s at boot. EspHub joins
    // the saved networks in the background, so the label follows the connection.
    if (status.wifi_connected) {
        lv_label_set_text_fmt(s_wifi_status_label, "%s", status.ssid);
    } else if (status.wifi_gave_up) {
        lv_label_set_text(s_wifi_status_label, "WiFi: DisConnected");
    }
}

static lv_obj_t *add_label(lv_obj_t *parent, const char *text, uint32_t color, const lv_font_t *font, int y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, y);
    return label;
}

void factory_ui_create(bool sd_mounted, factory_status_reader_t read_status)
{
    s_read_status = read_status;

    lv_obj_t *src = lv_obj_create(lv_scr_act());
    lv_obj_set_size(src, FACTORY_LCD_WIDTH, FACTORY_LCD_HEIGHT);
    lv_obj_set_style_bg_color(src, lv_color_hex(0x000000), 0); // Black background
    lv_obj_set_style_border_width(src, 0, 0);                  // No border
    lv_obj_set_style_pad_all(src, 5, 0);                       // Inner padding

    add_label(src, "T-Dongle-C5", 0xFFFFFF, &lv_font_montserrat_14, 0);
    add_label(src, sd_mounted ? "SD: Mounted" : "SD: Not Mounted", sd_mounted ? 0x00FF00 : 0xFF0000,
              &lv_font_montserrat_12, 13);
    s_sd_size_label = add_label(src, "Size: -- MB", 0xFFFFFF, &lv_font_montserrat_12, 13 * 2);
    s_wifi_status_label = add_label(src, "WiFi: --", 0xFFFFFF, &lv_font_montserrat_12, 13 * 3);
    // The example showed one fixed network name. Names saved in EspHub can have 32
    // characters, so long ones end in "..." inside the 150 px row instead of scrolling.
    lv_obj_set_width(s_wifi_status_label, FACTORY_LCD_WIDTH - 2 * 5);
    lv_obj_set_style_text_align(s_wifi_status_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_wifi_status_label, LV_LABEL_LONG_DOT);
    s_wifi_rssi_label = add_label(src, "Rssi: -- dBm", 0xFFFFFF, &lv_font_montserrat_12, 13 * 4);

    lv_timer_create(update_cb, 1000, NULL);
}
