// SPDX-License-Identifier: MIT
#include <stdarg.h>

#include "Arduino.h"
#include "FastLED.h"
#include "SD_MMC.h"
#include "WiFi.h"

#include "driver/ledc.h"
#include "driver/sdmmc_host.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "esp_wifi.h"
#include "sd_protocol_defs.h"

static const char *TAG = "arduino_compat";

HardwareSerial Serial;
SDMMCFS SD_MMC;
WiFiClass WiFi;
CFastLED FastLED;

void pinMode(uint8_t pin, uint8_t mode)
{
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << pin;
    config.mode = mode == OUTPUT ? GPIO_MODE_INPUT_OUTPUT : GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&config));
}

void digitalWrite(uint8_t pin, uint8_t value)
{
    gpio_set_level((gpio_num_t)pin, value);
}

int digitalRead(uint8_t pin)
{
    return gpio_get_level((gpio_num_t)pin);
}

unsigned long millis()
{
    return (unsigned long)(esp_timer_get_time() / 1000);
}

void delay(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

// Arduino-ESP32 3.x LEDC API: channels are addressed by pin.
static struct {
    int pin;
    uint8_t resolution;
} ledc_pins[LEDC_TIMER_MAX];

bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t resolution)
{
    for (int channel = 0; channel < LEDC_TIMER_MAX; channel++) {
        if (ledc_pins[channel].resolution) {
            continue;
        }
        ledc_timer_config_t timer = {};
        timer.speed_mode = LEDC_LOW_SPEED_MODE;
        timer.duty_resolution = (ledc_timer_bit_t)resolution;
        timer.timer_num = (ledc_timer_t)channel;
        timer.freq_hz = freq;
        timer.clk_cfg = LEDC_AUTO_CLK;
        ledc_channel_config_t output = {};
        output.gpio_num = pin;
        output.speed_mode = LEDC_LOW_SPEED_MODE;
        output.channel = (ledc_channel_t)channel;
        output.timer_sel = (ledc_timer_t)channel;
        if (ledc_timer_config(&timer) != ESP_OK || ledc_channel_config(&output) != ESP_OK) {
            return false;
        }
        ledc_pins[channel] = {pin, resolution};
        return true;
    }
    return false;
}

bool ledcWrite(uint8_t pin, uint32_t duty)
{
    for (int channel = 0; channel < LEDC_TIMER_MAX; channel++) {
        if (!ledc_pins[channel].resolution || ledc_pins[channel].pin != pin) {
            continue;
        }
        const uint32_t max_duty = (1U << ledc_pins[channel].resolution) - 1;
        if (duty == max_duty && max_duty != 1) {
            duty = max_duty + 1; // As Arduino-ESP32: the maximum value keeps the output high.
        }
        ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)channel, duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)channel);
        return true;
    }
    ESP_LOGE(TAG, "LEDC is not attached to pin %u", pin);
    return false;
}

int HardwareSerial::printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    const int written = vprintf(format, args);
    va_end(args);
    return written;
}

bool SDMMCFS::setPins(int clk, int cmd, int d0, int d1, int d2, int d3)
{
    clk_ = clk;
    cmd_ = cmd;
    d0_ = d0;
    d1_ = d1;
    d2_ = d2;
    d3_ = d3;
    return true;
}

bool SDMMCFS::begin(const char *mountpoint)
{
    if (card_) {
        return true;
    }
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED; // Arduino-ESP32's default BOARD_MAX_SDMMC_FREQ
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 4;
    slot.clk = (gpio_num_t)clk_;
    slot.cmd = (gpio_num_t)cmd_;
    slot.d0 = (gpio_num_t)d0_;
    slot.d1 = (gpio_num_t)d1_;
    slot.d2 = (gpio_num_t)d2_;
    slot.d3 = (gpio_num_t)d3_;
    esp_vfs_fat_sdmmc_mount_config_t mount = {};
    mount.max_files = 5;
    const esp_err_t err = esp_vfs_fat_sdmmc_mount(mountpoint, &host, &slot, &mount, &card_);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "SD card mount failed: %s", esp_err_to_name(err));
        card_ = nullptr;
        return false;
    }
    return true;
}

sdcard_type_t SDMMCFS::cardType()
{
    if (!card_) {
        return CARD_NONE;
    }
    if (card_->is_mmc) {
        return CARD_MMC;
    }
    return (card_->ocr & SD_OCR_SDHC_CAP) ? CARD_SDHC : CARD_SD;
}

uint64_t SDMMCFS::cardSize()
{
    return card_ ? (uint64_t)card_->csd.capacity * card_->csd.sector_size : 0;
}

int8_t WiFiClass::RSSI()
{
    wifi_ap_record_t ap;
    return esp_wifi_sta_get_ap_info(&ap) == ESP_OK ? ap.rssi : 0;
}

// FastLED's hsv2rgb_rainbow and scale8 math (FastLED is MIT licensed).
static uint8_t scale8(uint8_t value, uint8_t scale)
{
    return ((uint16_t)value * (1 + scale)) >> 8;
}

static uint8_t scale8_video(uint8_t value, uint8_t scale)
{
    return (((uint16_t)value * scale) >> 8) + ((value && scale) ? 1 : 0);
}

// The factory sketch only uses full saturation, so FastLED's desaturation step is omitted.
CRGB &CRGB::operator=(const CHSV &hsv)
{
    const uint8_t offset8 = (hsv.h & 0x1F) << 3;
    const uint8_t third = scale8(offset8, 256 / 3);
    const uint8_t two_thirds = scale8(offset8, (256 * 2) / 3);
    switch (hsv.h >> 5) {
    case 0: r = 255 - third; g = third; b = 0; break;
    case 1: r = 171; g = 85 + third; b = 0; break;
    case 2: r = 171 - two_thirds; g = 170 + third; b = 0; break;
    case 3: r = 0; g = 255 - third; b = third; break;
    case 4: r = 0; g = 171 - two_thirds; b = 85 + two_thirds; break;
    case 5: r = third; g = 0; b = 255 - third; break;
    case 6: r = 85 + third; g = 0; b = 171 - third; break;
    default: r = 170 + third; g = 0; b = 85 - third; break;
    }
    if (hsv.v != 255) {
        const uint8_t value = scale8_video(hsv.v, hsv.v);
        r = value ? scale8(r, value) : 0;
        g = value ? scale8(g, value) : 0;
        b = value ? scale8(b, value) : 0;
    }
    return *this;
}

void CFastLED::attach(uint8_t data_pin, uint8_t clock_pin, EOrder order, CRGB *leds, int count)
{
    data_pin_ = data_pin;
    clock_pin_ = clock_pin;
    order_ = order;
    leds_ = leds;
    count_ = count;
    pinMode(data_pin, OUTPUT);
    pinMode(clock_pin, OUTPUT);
    digitalWrite(clock_pin, LOW);
}

void CFastLED::write_byte(uint8_t value)
{
    for (int bit = 7; bit >= 0; bit--) {
        gpio_set_level((gpio_num_t)data_pin_, (value >> bit) & 1);
        gpio_set_level((gpio_num_t)clock_pin_, 1);
        gpio_set_level((gpio_num_t)clock_pin_, 0);
    }
}

// APA102 frame: 32 zero bits, then 0xFF global brightness and three color bytes per pixel, then end bits.
void CFastLED::show()
{
    if (!leds_) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        write_byte(0x00);
    }
    for (int i = 0; i < count_; i++) {
        const uint8_t r = scale8(leds_[i].r, brightness_);
        const uint8_t g = scale8(leds_[i].g, brightness_);
        const uint8_t b = scale8(leds_[i].b, brightness_);
        write_byte(0xFF);
        write_byte(order_ == BGR ? b : r);
        write_byte(g);
        write_byte(order_ == BGR ? r : b);
    }
    for (int i = 0; i < count_ / 16 + 1; i++) {
        write_byte(0xFF);
    }
}
