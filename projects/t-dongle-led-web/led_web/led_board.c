// SPDX-License-Identifier: MIT
#include "led_board.h"

#include <assert.h>
#include <string.h>

#include "driver/gpio.h"
#if defined(PIN_LED_MONO)
#include "driver/ledc.h"
#endif
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_ui.h"
#include "lvgl.h"

#define LCD_HOST SPI2_HOST
#define LVGL_TICK_MS 2
#if LED_UI_VIRTUAL_LIGHT
// Two 240x20 buffers: 19 KiB of the ESP32-S2's internal RAM.
#define LVGL_BUF_LINES 20
#else
#define LVGL_BUF_LINES 40
#endif

static esp_lcd_panel_io_handle_t s_lcd_io;
static lv_disp_drv_t s_disp_drv;
static volatile bool s_lvgl_flushing; // Only LVGL transfers report back to LVGL

// -------------------------------------------------------- ST7735 / ST7789 ---

typedef struct {
    uint8_t cmd;
    uint8_t len;
    uint8_t delay_ms;
    uint8_t data[16];
} lcd_init_cmd_t;

// Each board keeps the initialisation sequence of its LILYGO example.
static const lcd_init_cmd_t k_lcd_init[] = {
    {0x01, 0, 150, {0}}, // SWRESET
    {0x11, 0, 255, {0}}, // SLPOUT
#if CONFIG_IDF_TARGET_ESP32S3
    // vendor_specific_init_default in examples/factory_screen/esp_lcd_st7735.c
    {0xB1, 3, 0, {0x05, 0x3A, 0x3A}},
    {0xB2, 3, 0, {0x05, 0x3A, 0x3A}},
    {0xB3, 6, 0, {0x05, 0x3A, 0x3A, 0x05, 0x3A, 0x3A}},
    {0xB4, 1, 0, {0x03}},
    {0xC0, 3, 0, {0x62, 0x02, 0x04}},
    {0xC1, 1, 0, {0xC0}},
    {0xC2, 2, 0, {0x0D, 0x00}},
    {0xC3, 2, 0, {0x8D, 0x6A}},
    {0xC4, 2, 0, {0x8D, 0xEE}},
    {0xC5, 1, 0, {0x0E}},
    {0x21, 0, 0, {0}},    // INVON
    {0x3A, 1, 0, {0x05}}, // COLMOD: 16-bit
    {0xE0, 16, 0, {0x10, 0x0E, 0x02, 0x03, 0x0E, 0x07, 0x02, 0x07, 0x0A, 0x12, 0x27, 0x37, 0x00, 0x0D, 0x0E, 0x10}},
    {0xE1, 16, 0, {0x10, 0x0E, 0x03, 0x03, 0x0F, 0x06, 0x02, 0x08, 0x0A, 0x13, 0x26, 0x36, 0x00, 0x0D, 0x0E, 0x10}},
#elif CONFIG_IDF_TARGET_ESP32S2
    // ST7789 lcd_init() in Xinyuan-LilyGO/LilyGo-T-Display-S2 ESP_IDF_Exapmles/main/app_main.c,
    // LILYGO's ESP-IDF example for the same 1.14" 135x240 panel on the same pins.
    {0x13, 0, 0, {0}},                            // NORON
    {0xB6, 2, 0, {0x0A, 0x82}},                   // Display function control
    {0x3A, 1, 10, {0x55}},                        // COLMOD: 16-bit
    {0xB2, 5, 0, {0x0C, 0x0C, 0x00, 0x33, 0x33}}, // PORCTRL
    {0xB7, 1, 0, {0x35}},                         // GCTRL
    {0xBB, 1, 0, {0x28}},                         // VCOMS
    {0xC0, 1, 0, {0x0C}},                         // LCMCTRL
    {0xC2, 2, 0, {0x01, 0xFF}},                   // VDVVRHEN
    {0xC3, 1, 0, {0x10}},                         // VRHS
    {0xC4, 1, 0, {0x20}},                         // VDVSET
    {0xC6, 1, 0, {0x0F}},                         // FRCTR2
    {0xD0, 2, 0, {0xA4, 0xA1}},                   // PWCTRL1
    {0xE0, 14, 0, {0xD0, 0x00, 0x02, 0x07, 0x0A, 0x28, 0x32, 0x44, 0x42, 0x06, 0x0E, 0x12, 0x14, 0x17}},
    {0xE1, 14, 0, {0xD0, 0x00, 0x02, 0x07, 0x0A, 0x28, 0x31, 0x54, 0x47, 0x0E, 0x1C, 0x17, 0x1B, 0x1E}},
    {0x21, 0, 0, {0}}, // INVON
#else
    // Adafruit_ST7735 initR() sequence in lib/lcd_st7735/st7735.cpp
    {0xB1, 3, 0, {0x01, 0x2C, 0x2D}},
    {0xB2, 3, 0, {0x01, 0x2C, 0x2D}},
    {0xB3, 6, 0, {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D}},
    {0xB4, 1, 0, {0x07}},
    {0xC0, 3, 0, {0xA2, 0x02, 0x84}},
    {0xC1, 1, 0, {0xC5}},
    {0xC2, 2, 0, {0x0A, 0x00}},
    {0xC3, 2, 0, {0x8A, 0x2A}},
    {0xC4, 2, 0, {0x8A, 0xEE}},
    {0xC5, 1, 0, {0x0E}},
    {0x21, 0, 0, {0}},    // INVON
    {0x3A, 1, 0, {0x05}}, // COLMOD: 16-bit
    {0xE0, 16, 0, {0x02, 0x1c, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2d, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10}},
    {0xE1, 16, 0, {0x03, 0x1d, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10}},
#endif
    {0x13, 0, 10, {0}},  // NORON
    {0x29, 0, 100, {0}}, // DISPON
};

#if CONFIG_IDF_TARGET_ESP32S2
// setRotation(1) in the same LILYGO example: MX | MV | BGR, and the 135x240
// panel's RAM offsets in landscape.
#define LCD_MADCTL_LANDSCAPE 0x68
#define LCD_X_GAP 40
#define LCD_Y_GAP 53
#else
// Landscape with the BGR bit: MY | MV | BGR. Both examples end up here.
#define LCD_MADCTL_LANDSCAPE 0xA8
// The 80x160 panel's RAM offsets in landscape.
#define LCD_X_GAP 1
#define LCD_Y_GAP 26
#endif

static void lcd_cmd(uint8_t cmd, const void *data, size_t len)
{
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(s_lcd_io, cmd, data, len));
}

static void lcd_set_window(int x0, int y0, int x1, int y1)
{
    x0 += LCD_X_GAP;
    x1 += LCD_X_GAP;
    y0 += LCD_Y_GAP;
    y1 += LCD_Y_GAP;
    const uint8_t caset[4] = {x0 >> 8, x0 & 0xff, x1 >> 8, x1 & 0xff};
    const uint8_t raset[4] = {y0 >> 8, y0 & 0xff, y1 >> 8, y1 & 0xff};
    lcd_cmd(0x2A, caset, sizeof(caset));
    lcd_cmd(0x2B, raset, sizeof(raset));
}

static bool lcd_color_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *edata, void *ctx)
{
    (void)io;
    (void)edata;
    (void)ctx;
    if (s_lvgl_flushing) {
        s_lvgl_flushing = false;
        lv_disp_flush_ready(&s_disp_drv);
    }
    return false;
}

static void lcd_init(void *clear_buffer, size_t clear_lines)
{
    gpio_config_t rst = {.pin_bit_mask = 1ULL << PIN_LCD_RST, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&rst));
    gpio_set_level(PIN_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    spi_bus_config_t bus = {
        .mosi_io_num = PIN_LCD_MOSI,
        .miso_io_num = PIN_LCD_MISO,
        .sclk_io_num = PIN_LCD_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LED_UI_WIDTH * LVGL_BUF_LINES * sizeof(lv_color_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = PIN_LCD_CS,
        .dc_gpio_num = PIN_LCD_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_PCLK_HZ,
        .trans_queue_depth = 4,
        .on_color_trans_done = lcd_color_done,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &s_lcd_io));

    for (size_t i = 0; i < sizeof(k_lcd_init) / sizeof(k_lcd_init[0]); ++i) {
        const lcd_init_cmd_t *c = &k_lcd_init[i];
        lcd_cmd(c->cmd, c->len ? c->data : NULL, c->len);
        if (c->delay_ms) vTaskDelay(pdMS_TO_TICKS(c->delay_ms));
    }
    const uint8_t madctl = LCD_MADCTL_LANDSCAPE;
    lcd_cmd(0x36, &madctl, 1);

    // Clear the panel before the backlight comes on. Each transfer is queued,
    // so the NOP after each one waits for it to finish before the buffer is reused.
    memset(clear_buffer, 0, LED_UI_WIDTH * clear_lines * sizeof(lv_color_t));
    for (int y = 0; y < LED_UI_HEIGHT; y += clear_lines) {
        int lines = LED_UI_HEIGHT - y < (int)clear_lines ? LED_UI_HEIGHT - y : (int)clear_lines;
        lcd_set_window(0, y, LED_UI_WIDTH - 1, y + lines - 1);
        ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(s_lcd_io, 0x2C, clear_buffer, LED_UI_WIDTH * lines * sizeof(lv_color_t)));
        lcd_cmd(0x00, NULL, 0);
    }
}

// ------------------------------------------------------------------ LVGL ---

static void lvgl_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *pixels)
{
    (void)drv;
    size_t bytes = (size_t)(area->x2 - area->x1 + 1) * (area->y2 - area->y1 + 1) * sizeof(lv_color_t);
    lcd_set_window(area->x1, area->y1, area->x2, area->y2);
    s_lvgl_flushing = true;
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(s_lcd_io, 0x2C, pixels, bytes));
}

static void lvgl_tick(void *arg)
{
    (void)arg;
    lv_tick_inc(LVGL_TICK_MS);
}

static void lvgl_task(void *arg)
{
    (void)arg;
    while (1) {
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void led_board_start_lvgl(void)
{
    xTaskCreate(lvgl_task, "lvgl", 6144, NULL, 2, NULL);
}

// ------------------------------------------------------------------- LED ---

#if defined(PIN_LED_MONO)
// The single-color LED shows how bright the light is: the effect's strongest
// channel at the chosen brightness.
void led_board_led_write(led_rgb_t color, uint8_t level)
{
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, led_mono_duty(color, level)));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

static void led_init(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    const ledc_channel_config_t channel = {
        .gpio_num = PIN_LED_MONO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}
#else
static void apa102_byte(uint8_t byte)
{
    for (int bit = 7; bit >= 0; --bit) {
        gpio_set_level(PIN_LED_DI, (byte >> bit) & 1);
        gpio_set_level(PIN_LED_CI, 1);
        gpio_set_level(PIN_LED_CI, 0);
    }
}

void led_board_led_write(led_rgb_t color, uint8_t level)
{
    uint8_t frame[LED_APA102_FRAME_BYTES];
    size_t len = led_apa102_frame(frame, color, level);
    for (size_t i = 0; i < len; ++i) apa102_byte(frame[i]);
    gpio_set_level(PIN_LED_DI, 0);
}

static void led_init(void)
{
    gpio_config_t out = {.pin_bit_mask = (1ULL << PIN_LED_DI) | (1ULL << PIN_LED_CI), .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_set_level(PIN_LED_DI, 0);
    gpio_set_level(PIN_LED_CI, 0);
}
#endif

bool led_board_boot_pressed(void)
{
    return gpio_get_level(PIN_BOOT) == 0;
}

// ----------------------------------------------------------------- setup ---

void led_board_init(void)
{
    gpio_config_t button = {
        .pin_bit_mask = 1ULL << PIN_BOOT,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button));

    uint64_t outputs = 1ULL << PIN_LCD_BL;
#if PIN_SD_CS >= 0
    outputs |= 1ULL << PIN_SD_CS;
#endif
    gpio_config_t out = {.pin_bit_mask = outputs, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_set_level(PIN_LCD_BL, !LCD_BL_ON); // Backlight off until the panel is cleared
#if PIN_SD_CS >= 0
    gpio_set_level(PIN_SD_CS, 1);
#endif
    led_init();
    led_board_led_write((led_rgb_t){0, 0, 0}, 0);

    const size_t buf_pixels = LED_UI_WIDTH * LVGL_BUF_LINES;
    lv_color_t *buf1 = heap_caps_malloc(buf_pixels * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    lv_color_t *buf2 = heap_caps_malloc(buf_pixels * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    assert(buf1 && buf2);

    lcd_init(buf1, LVGL_BUF_LINES);
    gpio_set_level(PIN_LCD_BL, LCD_BL_ON);

    lv_init();
    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, buf_pixels);
    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.draw_buf = &draw_buf;
    s_disp_drv.flush_cb = lvgl_flush;
    s_disp_drv.hor_res = LED_UI_WIDTH;
    s_disp_drv.ver_res = LED_UI_HEIGHT;
    lv_disp_drv_register(&s_disp_drv);

    const esp_timer_create_args_t tick_args = {.callback = lvgl_tick, .name = "lvgl_tick"};
    esp_timer_handle_t tick;
    ESP_ERROR_CHECK(esp_timer_create(&tick_args, &tick));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick, LVGL_TICK_MS * 1000));
}
