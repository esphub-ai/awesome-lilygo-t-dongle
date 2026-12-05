// SPDX-License-Identifier: MIT
// ESP32-C5 hardware layer of the LILYGO T-Dongle-C5 Factory example port:
// setup() from examples/Factory/Factory.ino plus the ST7735 driver
// (lib/lcd_st7735), the APA102 driver (lib/apa102-arduino) and the BOOT
// button, rewritten for ESP-IDF drivers.
#include "factory.h"

#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "sdmmc_cmd.h"

#define LCD_HOST SPI2_HOST
#define LCD_PCLK_HZ (20 * 1000 * 1000) // SPISettings(20000000, MSBFIRST, SPI_MODE0)
#define SD_MAX_FREQ_KHZ 4000            // Arduino SD.begin() default
#define SD_MOUNT_POINT "/sdcard"
#define WIFI_GIVE_UP_US (10 * 1000 * 1000) // 20 attempts x 500 ms in setup()
#define LVGL_TICK_MS 2

static const char *TAG = "factory";

static esp_lcd_panel_io_handle_t s_lcd_io;
static lv_disp_drv_t s_disp_drv;
static volatile bool s_lvgl_flushing;
static bool s_lcd_on = true;
static factory_button_t s_button;

static sdmmc_card_t *s_card;
static bool s_sd_mounted;
static volatile uint32_t s_card_mb;
static int64_t s_wifi_start_us;

static uint64_t millis(void)
{
    return (uint64_t)(esp_timer_get_time() / 1000);
}

// ---------------------------------------------------------------- ST7735 ---

typedef struct {
    uint8_t cmd;
    uint8_t len;
    uint8_t delay_ms;
    uint8_t data[16];
} lcd_init_cmd_t;

// Adafruit_ST7735::sendInitCommands(); _madctl is still 0x00 at this point.
static const lcd_init_cmd_t k_lcd_init[] = {
    {0x01, 0, 150, {0}},                                  // SWRESET
    {0x11, 0, 255, {0}},                                  // SLPOUT
    {0xB1, 3, 0, {0x01, 0x2C, 0x2D}},                     // FRMCTR1
    {0xB2, 3, 0, {0x01, 0x2C, 0x2D}},                     // FRMCTR2
    {0xB3, 6, 0, {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D}},   // FRMCTR3
    {0xB4, 1, 0, {0x07}},                                 // INVCTR
    {0xC0, 3, 0, {0xA2, 0x02, 0x84}},                     // PWCTR1
    {0xC1, 1, 0, {0xC5}},                                 // PWCTR2
    {0xC2, 2, 0, {0x0A, 0x00}},                           // PWCTR3
    {0xC3, 2, 0, {0x8A, 0x2A}},                           // PWCTR4
    {0xC4, 2, 0, {0x8A, 0xEE}},                           // PWCTR5
    {0xC5, 1, 0, {0x0E}},                                 // VMCTR1
    {0x21, 0, 0, {0}},                                    // INVON
    {0x3A, 1, 0, {0x05}},                                 // COLMOD: 16-bit
    {0x36, 1, 0, {0x00}},                                 // MADCTL
    {0xE0, 16, 0, {0x02, 0x1c, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2d,
                   0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10}}, // GMCTRP1
    {0xE1, 16, 0, {0x03, 0x1d, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
                   0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10}}, // GMCTRN1
    {0x13, 0, 10, {0}},                                   // NORON
    {0x29, 0, 100, {0}},                                  // DISPON
};

// setRotation(3): MY | MV with the BGR bit, (0xA0 & 0xF7) | 0x08.
#define LCD_MADCTL_ROTATION_3 0xA8
// setAddrWindow() offsets of the 0.96" 80x160 panel in landscape.
#define LCD_X_GAP 1
#define LCD_Y_GAP 26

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

static void lcd_init(void *clear_buffer)
{
    // Adafruit_ST7735::begin(): hardware reset.
    gpio_config_t rst = {.pin_bit_mask = 1ULL << FACTORY_LCD_RST, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&rst));
    gpio_set_level(FACTORY_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(FACTORY_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(FACTORY_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = FACTORY_LCD_CS,
        .dc_gpio_num = FACTORY_LCD_DC,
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
        if (c->delay_ms) {
            vTaskDelay(pdMS_TO_TICKS(c->delay_ms));
        }
    }

    const uint8_t madctl = LCD_MADCTL_ROTATION_3;
    lcd_cmd(0x36, &madctl, 1);

    // tft.fillScreen(0x0000)
    memset(clear_buffer, 0, FACTORY_LCD_WIDTH * FACTORY_LCD_HEIGHT * 2);
    lcd_set_window(0, 0, FACTORY_LCD_WIDTH - 1, FACTORY_LCD_HEIGHT - 1);
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(s_lcd_io, 0x2C, clear_buffer,
                                              FACTORY_LCD_WIDTH * FACTORY_LCD_HEIGHT * 2));
    lcd_cmd(0x00, NULL, 0); // NOP: waits until the clear transfer has finished.
}

// ------------------------------------------------------------------ LVGL ---

static void lvgl_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    (void)drv;
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;
    lcd_set_window(area->x1, area->y1, area->x2, area->y2);
    s_lvgl_flushing = true;
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(s_lcd_io, 0x2C, color_p, w * h * sizeof(lv_color_t)));
}

static void lvgl_tick(void *arg)
{
    (void)arg;
    lv_tick_inc(LVGL_TICK_MS);
}

static void lvgl_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "LVGL Task");
    while (1) {
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

static void lvgl_init(lv_color_t *buf1, lv_color_t *buf2)
{
    lv_init();

    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, FACTORY_LCD_WIDTH * FACTORY_LCD_HEIGHT);
    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.draw_buf = &draw_buf;
    s_disp_drv.flush_cb = lvgl_flush;
    s_disp_drv.hor_res = FACTORY_LCD_WIDTH;
    s_disp_drv.ver_res = FACTORY_LCD_HEIGHT;
    s_disp_drv.full_refresh = 1; // Full-screen refresh avoids partial tearing, as in the example.
    lv_disp_drv_register(&s_disp_drv);

    const esp_timer_create_args_t tick_args = {.callback = lvgl_tick, .name = "lvgl_tick"};
    esp_timer_handle_t tick;
    ESP_ERROR_CHECK(esp_timer_create(&tick_args, &tick));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick, LVGL_TICK_MS * 1000));
}

// --------------------------------------------------------------- SD card ---

static bool sd_mount(void)
{
    esp_vfs_fat_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 4,
        .allocation_unit_size = 16 * 1024,
    };
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = LCD_HOST;
    host.max_freq_khz = SD_MAX_FREQ_KHZ;
    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = LCD_HOST;
    slot.gpio_cs = FACTORY_SD_CS;

    esp_err_t err = esp_vfs_fat_sdspi_mount(SD_MOUNT_POINT, &host, &slot, &mount_config, &s_card);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Card Mount Failed: %s (0x%x)", esp_err_to_name(err), err);
        return false;
    }
    return true;
}

static void sd_test_task(void *arg)
{
    (void)arg;
    uint16_t count = 0;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(3000));
        ESP_LOGI(TAG, "SD Test Task started");
        s_card_mb = (uint32_t)(((uint64_t)s_card->csd.capacity * s_card->csd.sector_size) / (1024 * 1024));
        count++;
        factory_sd_test_once(SD_MOUNT_POINT, count);

        uint64_t total = 0;
        uint64_t free_bytes = 0;
        if (esp_vfs_fat_info(SD_MOUNT_POINT, &total, &free_bytes) == ESP_OK) {
            ESP_LOGI(TAG, "Total space: %.2fMB", (double)total / (1024 * 1024));
            ESP_LOGI(TAG, "Used space: %.2fMB", (double)(total - free_bytes) / (1024 * 1024));
        }
    }
}

// ------------------------------------------------------- LED and button ---

static void apa102_transfer(uint8_t byte)
{
    for (int bit = 7; bit >= 0; --bit) {
        gpio_set_level(FACTORY_LED_DI, (byte >> bit) & 1);
        gpio_set_level(FACTORY_LED_CI, 1);
        gpio_set_level(FACTORY_LED_CI, 0);
    }
}

static void apa102_show(factory_rgb_t color)
{
    uint8_t frame[FACTORY_APA102_FRAME_BYTES];
    size_t len = factory_apa102_frame(frame, color, FACTORY_LED_BRIGHTNESS);
    for (size_t i = 0; i < len; ++i) {
        apa102_transfer(frame[i]);
    }
    // endFrame() calls init(), which leaves both lines driving low.
    gpio_set_level(FACTORY_LED_DI, 0);
    gpio_set_level(FACTORY_LED_CI, 0);
}

static void handle_button(factory_btn_event_t event)
{
    if (event == FACTORY_BTN_CLICK) {
        ESP_LOGI(TAG, "boot btn pressed");
        s_lcd_on = !s_lcd_on;
        gpio_set_level(FACTORY_LCD_BL, s_lcd_on ? 0 : 1);
    }
}

static void led_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "LED Task");
    while (1) {
        handle_button(factory_button_update(&s_button, gpio_get_level(FACTORY_BOOT_BTN) != 0, millis()));
        apa102_show(factory_led_color(millis()));
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// ----------------------------------------------------------------- Wi-Fi ---

static void read_status(factory_status_t *status)
{
    status->sd_mounted = s_sd_mounted;
    status->card_mb = s_card_mb;
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        status->wifi_connected = true;
        snprintf(status->ssid, sizeof(status->ssid), "%s", (const char *)ap.ssid);
        status->rssi = ap.rssi;
    }
    status->wifi_gave_up = esp_timer_get_time() - s_wifi_start_us >= WIFI_GIVE_UP_US;
}

// ----------------------------------------------------------------- setup ---

void tdongle_factory_main(void)
{
    ESP_LOGI(TAG, "Hello ESP32C5!");

    factory_button_init(&s_button, 50);
    gpio_config_t inputs = {
        .pin_bit_mask = 1ULL << FACTORY_BOOT_BTN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&inputs));
    gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << FACTORY_LED_CI) | (1ULL << FACTORY_LED_DI) | (1ULL << FACTORY_SD_CS) |
                        (1ULL << FACTORY_LCD_CS) | (1ULL << FACTORY_LCD_BL),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&outputs));
    gpio_set_level(FACTORY_LED_CI, 0);
    gpio_set_level(FACTORY_LED_DI, 0);
    gpio_set_level(FACTORY_SD_CS, 1);
    gpio_set_level(FACTORY_LCD_CS, 1);
    gpio_set_level(FACTORY_LCD_BL, 0); // Backlight on (active low)

    // The LCD and the SD card share one SPI bus.
    spi_bus_config_t bus = {
        .mosi_io_num = FACTORY_SPI_MOSI,
        .miso_io_num = FACTORY_SPI_MISO,
        .sclk_io_num = FACTORY_SPI_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = FACTORY_LCD_WIDTH * FACTORY_LCD_HEIGHT * sizeof(lv_color_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO));

    s_sd_mounted = sd_mount();
    vTaskDelay(pdMS_TO_TICKS(50));
    if (s_sd_mounted) {
        xTaskCreate(sd_test_task, "sd_test", 4096, NULL, 1, NULL);
    }

    // Two full-frame buffers, as in the example (DISP_BUF_SIZE = 160 * 80).
    const size_t frame_bytes = FACTORY_LCD_WIDTH * FACTORY_LCD_HEIGHT * sizeof(lv_color_t);
    lv_color_t *buf1 = heap_caps_malloc(frame_bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    lv_color_t *buf2 = heap_caps_malloc(frame_bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    assert(buf1 && buf2);

    lcd_init(buf1);
    lvgl_init(buf1, buf2);
    // The example joined a hard-coded network after building the screen and
    // showed the result after 10 s. EspHub manages Wi-Fi instead.
    s_wifi_start_us = esp_timer_get_time();
    factory_ui_create(s_sd_mounted, read_status);
    // Upstream starts this task inside lvgl_init(); starting it after the screen
    // exists keeps LVGL single-threaded.
    xTaskCreate(lvgl_task, "lvgl_task", 6144, NULL, 2, NULL);
    xTaskCreate(led_task, "led_task", 4096, NULL, 1, NULL);
    ESP_LOGI(TAG, "Wi-Fi is managed by EspHub");
}
