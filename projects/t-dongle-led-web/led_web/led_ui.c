// SPDX-License-Identifier: MIT
#include "led_ui.h"

#include <stdio.h>
#include <string.h>

#include "lvgl.h"

#define REFRESH_MS 40
#if LED_UI_VIRTUAL_LIGHT
// 240x135: the right half is the light, with a glow ring around it.
#define DOT_SIZE 8
#define DOT_PITCH 14
#define SWATCH_SIZE 78
#define HALO_SIZE 98
#define LIGHT_CX 190
#define LIGHT_CY 52
#define BAR_WIDTH 116
#define NAME_FONT lv_font_montserrat_28
#define SMALL_FONT lv_font_montserrat_14
#else
#define DOT_SIZE 6
#define DOT_PITCH 10
#define SWATCH_SIZE 42
#define NAME_FONT lv_font_montserrat_20
#define SMALL_FONT lv_font_montserrat_12
#endif

static led_ui_reader_t s_read;
static lv_obj_t *s_name;
static lv_obj_t *s_dots[LED_EFFECT_COUNT];
static lv_obj_t *s_brightness;
static lv_obj_t *s_wifi;
static lv_obj_t *s_swatch;
#if LED_UI_VIRTUAL_LIGHT
static lv_obj_t *s_halo;
static lv_obj_t *s_bar;
#endif
static led_ui_status_t s_shown;
static bool s_first = true;

static lv_obj_t *plain_obj(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

static lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_obj_set_pos(obj, x, y);
    return obj;
}

static lv_color_t to_lv(led_rgb_t c)
{
    return lv_color_make(c.r, c.g, c.b);
}

static void refresh(lv_timer_t *timer)
{
    (void)timer;
    led_ui_status_t now = {0};
    s_read(&now);
    const led_settings_t *set = &now.settings;

    if (s_first || set->effect != s_shown.settings.effect) {
        lv_label_set_text(s_name, led_effect_label(set->effect));
        for (int i = 0; i < LED_EFFECT_COUNT; ++i) {
            lv_obj_set_style_bg_color(s_dots[i], lv_color_hex(i == (int)set->effect ? 0xffffff : 0x3a3a3a), 0);
        }
    }
    if (s_first || set->brightness != s_shown.settings.brightness) {
        lv_label_set_text_fmt(s_brightness, "Brightness %u%%", (unsigned)set->brightness);
#if LED_UI_VIRTUAL_LIGHT
        lv_obj_set_width(s_bar, set->brightness ? (BAR_WIDTH * set->brightness + 50) / 100 : 0);
#endif
    }
    if (s_first || strcmp(now.ip, s_shown.ip) != 0) {
        if (now.ip[0]) {
            lv_label_set_text_fmt(s_wifi, LV_SYMBOL_WIFI " http://%s", now.ip);
            lv_obj_set_style_text_color(s_wifi, lv_color_hex(0x4cd964), 0);
        } else {
            lv_label_set_text(s_wifi, LV_SYMBOL_WIFI " Connecting...");
            lv_obj_set_style_text_color(s_wifi, lv_color_hex(0x8a8a8a), 0);
        }
    }
    bool off = set->effect == LED_EFFECT_OFF || set->brightness == 0;
    led_rgb_t live = off ? (led_rgb_t){0, 0, 0} : now.live;
#if LED_UI_VIRTUAL_LIGHT
    // No RGB LED: the screen is the light, dimmed by the brightness setting.
    live = led_virtual_color(live, set->brightness);
#endif
    now.live = live;
    if (s_first || memcmp(&live, &s_shown.live, sizeof(live)) != 0) {
        lv_obj_set_style_bg_color(s_swatch, to_lv(live), 0);
#if LED_UI_VIRTUAL_LIGHT
        lv_obj_set_style_bg_color(s_halo, to_lv(live), 0);
        lv_obj_set_style_bg_opa(s_halo, off ? LV_OPA_TRANSP : LV_OPA_30, 0);
#endif
    }
    s_shown = now;
    s_first = false;
}

void led_ui_create(led_ui_reader_t read)
{
    s_read = read;
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

#if LED_UI_VIRTUAL_LIGHT
    const lv_coord_t x0 = 10, name_y = 8, dots_y = 46, brightness_y = 62, wifi_y = 114;
#else
    const lv_coord_t x0 = 6, name_y = 5, dots_y = 33, brightness_y = 44, wifi_y = 63;
#endif
    s_name = label(scr, &NAME_FONT, 0xffffff, x0, name_y);
    for (int i = 0; i < LED_EFFECT_COUNT; ++i) {
        s_dots[i] = plain_obj(scr);
        lv_obj_set_size(s_dots[i], DOT_SIZE, DOT_SIZE);
        lv_obj_set_pos(s_dots[i], x0 + 1 + i * DOT_PITCH, dots_y);
        lv_obj_set_style_radius(s_dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(s_dots[i], LV_OPA_COVER, 0);
    }
    s_brightness = label(scr, &SMALL_FONT, 0xb0b0b0, x0, brightness_y);
    s_wifi = label(scr, &SMALL_FONT, 0x8a8a8a, x0, wifi_y);
    lv_obj_set_width(s_wifi, LED_UI_WIDTH - 2 * x0);
    lv_label_set_long_mode(s_wifi, LV_LABEL_LONG_DOT);

#if LED_UI_VIRTUAL_LIGHT
    lv_obj_t *track = plain_obj(scr);
    lv_obj_set_size(track, BAR_WIDTH, 6);
    lv_obj_set_pos(track, x0, brightness_y + 22);
    lv_obj_set_style_radius(track, 3, 0);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(track, lv_color_hex(0x2a2a2a), 0);
    s_bar = plain_obj(scr);
    lv_obj_set_size(s_bar, 0, 6);
    lv_obj_set_pos(s_bar, x0, brightness_y + 22);
    lv_obj_set_style_radius(s_bar, 3, 0);
    lv_obj_set_style_bg_opa(s_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_bar, lv_color_hex(0xd0d0d0), 0);

    s_halo = plain_obj(scr);
    lv_obj_set_size(s_halo, HALO_SIZE, HALO_SIZE);
    lv_obj_set_pos(s_halo, LIGHT_CX - HALO_SIZE / 2, LIGHT_CY - HALO_SIZE / 2);
    lv_obj_set_style_radius(s_halo, LV_RADIUS_CIRCLE, 0);
#endif

    s_swatch = plain_obj(scr);
    lv_obj_set_size(s_swatch, SWATCH_SIZE, SWATCH_SIZE);
#if LED_UI_VIRTUAL_LIGHT
    lv_obj_set_pos(s_swatch, LIGHT_CX - SWATCH_SIZE / 2, LIGHT_CY - SWATCH_SIZE / 2);
#else
    lv_obj_set_pos(s_swatch, LED_UI_WIDTH - SWATCH_SIZE - 8, 6);
#endif
    lv_obj_set_style_radius(s_swatch, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_swatch, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_swatch, 2, 0);
    lv_obj_set_style_border_color(s_swatch, lv_color_hex(0x3a3a3a), 0);

    refresh(NULL);
    lv_timer_create(refresh, REFRESH_MS, NULL);
}
