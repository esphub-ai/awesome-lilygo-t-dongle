// SPDX-License-Identifier: MIT
// The Arduino-ESP32 2.x calls made by LILYGO's T-Dongle-S2 factory sketch and its bundled TFT_eSPI,
// implemented on ESP-IDF drivers. Behaviour follows the matching Arduino-ESP32 2.0 sources.
#include <stdarg.h>

#include "Arduino.h"
#include "SD.h"
#include "SPI.h"
#include "WiFi.h"
#include "Wire.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "eh_agent_ext.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_rom_sys.h"
#include "esp_sntp.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sd_protocol_defs.h"
#include "sdmmc_cmd.h"

static const char *TAG = "factory";

HardwareSerial Serial;
EspClass ESP;
SPIClass SPI(FSPI);
fs::SDFS SD;
TwoWire Wire;
WiFiClass WiFi;

// ---- GPIO and timing ----

void pinMode(uint8_t pin, uint8_t mode)
{
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << pin;
    config.mode = mode == OUTPUT ? GPIO_MODE_INPUT_OUTPUT : GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&config));
}

void digitalWrite(uint8_t pin, uint8_t value)
{
    SPI.flush(); // TFT_eSPI switches DC and CS between bytes it has already sent.
    gpio_set_level((gpio_num_t)pin, value);
}

int digitalRead(uint8_t pin)
{
    return gpio_get_level((gpio_num_t)pin);
}

unsigned long millis(void)
{
    return (unsigned long)(esp_timer_get_time() / 1000ULL);
}

unsigned long micros(void)
{
    return (unsigned long)esp_timer_get_time();
}

void delay(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void delayMicroseconds(uint32_t us)
{
    esp_rom_delay_us(us);
}

void yield(void)
{
    taskYIELD();
}

long random(long howbig)
{
    return howbig == 0 ? 0 : (long)(esp_random() % (uint32_t)howbig);
}

long random(long howsmall, long howbig)
{
    return howsmall >= howbig ? howsmall : random(howbig - howsmall) + howsmall;
}

char *ltoa(long value, char *result, int base)
{
    if (base < 2 || base > 16) {
        *result = 0;
        return result;
    }
    char *out = result;
    unsigned long quotient = value < 0 && base == 10 ? 0UL - (unsigned long)value : (unsigned long)value;
    do {
        const unsigned long digit = quotient % base;
        *out++ = "0123456789abcdef"[digit];
        quotient /= base;
    } while (quotient);
    if (value < 0 && base == 10) {
        *out++ = '-';
    }
    *out = 0;
    for (char *start = result, *end = out - 1; start < end; start++, end--) {
        const char c = *start;
        *start = *end;
        *end = c;
    }
    return result;
}

// ---- LEDC (esp32-hal-ledc.c): channel n uses timer (n / 2) % 4 ----

static uint8_t s_ledc_bits[LEDC_CHANNEL_MAX];

double ledcSetup(uint8_t channel, double freq, uint8_t resolution_bits)
{
    if (channel >= LEDC_CHANNEL_MAX) {
        return 0;
    }
    ledc_timer_config_t timer = {};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.duty_resolution = (ledc_timer_bit_t)resolution_bits;
    timer.timer_num = (ledc_timer_t)((channel / 2) % 4);
    timer.freq_hz = (uint32_t)freq;
    timer.clk_cfg = LEDC_AUTO_CLK;
    if (ledc_timer_config(&timer) != ESP_OK) {
        ESP_LOGE(TAG, "LEDC timer setup failed");
        return 0;
    }
    s_ledc_bits[channel] = resolution_bits;
    return ledc_get_freq(LEDC_LOW_SPEED_MODE, timer.timer_num);
}

void ledcAttachPin(uint8_t pin, uint8_t channel)
{
    if (channel >= LEDC_CHANNEL_MAX) {
        return;
    }
    ledc_channel_config_t output = {};
    output.gpio_num = pin;
    output.speed_mode = LEDC_LOW_SPEED_MODE;
    output.channel = (ledc_channel_t)channel;
    output.timer_sel = (ledc_timer_t)((channel / 2) % 4);
    ESP_ERROR_CHECK(ledc_channel_config(&output));
}

void ledcWrite(uint8_t channel, uint32_t duty)
{
    if (channel >= LEDC_CHANNEL_MAX || !s_ledc_bits[channel]) {
        return;
    }
    const uint32_t max_duty = (1U << s_ledc_bits[channel]) - 1;
    if (duty == max_duty && max_duty != 1) {
        duty = max_duty + 1; // As Arduino-ESP32: the maximum value keeps the output fully on.
    }
    ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)channel, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)channel);
}

// ---- Time (esp32-hal-time.c) ----

static void set_time_zone(long offset, int daylight)
{
    char cst[32] = {0};
    char cdt[32] = "DST";
    char tz[64] = {0};
    if (offset % 3600) {
        snprintf(cst, sizeof(cst), "UTC%ld:%02u:%02u", offset / 3600, (unsigned)labs((offset % 3600) / 60),
            (unsigned)labs(offset % 60));
    } else {
        snprintf(cst, sizeof(cst), "UTC%ld", offset / 3600);
    }
    if (daylight != 3600) {
        const long tz_dst = offset - daylight;
        if (tz_dst % 3600) {
            snprintf(cdt, sizeof(cdt), "DST%ld:%02u:%02u", tz_dst / 3600, (unsigned)labs((tz_dst % 3600) / 60),
                (unsigned)labs(tz_dst % 60));
        } else {
            snprintf(cdt, sizeof(cdt), "DST%ld", tz_dst / 3600);
        }
    }
    snprintf(tz, sizeof(tz), "%s%s", cst, cdt);
    setenv("TZ", tz, 1);
    tzset();
}

void configTime(long gmtOffset_sec, int daylightOffset_sec, const char *server1, const char *server2,
    const char *server3)
{
    if (esp_sntp_enabled()) {
        esp_sntp_stop();
    }
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, server1);
    esp_sntp_setservername(1, server2);
    esp_sntp_setservername(2, server3);
    esp_sntp_init();
    set_time_zone(-gmtOffset_sec, daylightOffset_sec);
}

bool getLocalTime(struct tm *info, uint32_t ms)
{
    const uint32_t start = millis();
    time_t now;
    while ((millis() - start) <= ms) {
        time(&now);
        localtime_r(&now, info);
        if (info->tm_year > (2016 - 1900)) {
            return true;
        }
        delay(10);
    }
    return false;
}

// ---- Print, String, IPAddress (Print.cpp, WString.cpp, IPAddress.cpp) ----

size_t Print::write(const uint8_t *buffer, size_t size)
{
    size_t n = 0;
    while (size--) {
        if (!write(*buffer++)) {
            break;
        }
        n++;
    }
    return n;
}

size_t Print::print(const String &s)
{
    return write(s.c_str(), s.length());
}

size_t Print::print(long n, int base)
{
    if (base == 0) {
        return write((uint8_t)n);
    }
    if (base == 10 && n < 0) {
        const size_t sign = print('-');
        return printNumber((unsigned long long)(-(long long)n), 10) + sign;
    }
    return printNumber((unsigned long)n, base);
}

size_t Print::print(unsigned long n, int base)
{
    return base == 0 ? write((uint8_t)n) : printNumber(n, base);
}

size_t Print::print(long long n, int base)
{
    if (base == 0) {
        return write((uint8_t)n);
    }
    if (base == 10 && n < 0) {
        const size_t sign = print('-');
        return printNumber(0ULL - (unsigned long long)n, 10) + sign;
    }
    return printNumber((unsigned long long)n, base);
}

size_t Print::print(unsigned long long n, int base)
{
    return base == 0 ? write((uint8_t)n) : printNumber(n, base);
}

size_t Print::print(double n, int digits)
{
    return printFloat(n, digits);
}

int Print::printf(const char *format, ...)
{
    char text[64];
    va_list args;
    va_start(args, format);
    const int length = vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (length < 0) {
        return length;
    }
    if ((size_t)length < sizeof(text)) {
        return write((const uint8_t *)text, length);
    }
    char *big = (char *)malloc(length + 1);
    if (!big) {
        return 0;
    }
    va_start(args, format);
    vsnprintf(big, length + 1, format, args);
    va_end(args);
    const size_t written = write((const uint8_t *)big, length);
    free(big);
    return written;
}

size_t Print::printNumber(unsigned long long n, uint8_t base)
{
    char buf[8 * sizeof(n) + 1];
    char *str = &buf[sizeof(buf) - 1];
    *str = '\0';
    if (base < 2) {
        base = 10;
    }
    do {
        const char c = n % base;
        n /= base;
        *--str = c < 10 ? c + '0' : c + 'A' - 10;
    } while (n);
    return write(str);
}

size_t Print::printFloat(double number, uint8_t digits)
{
    if (isnan(number)) {
        return print("nan");
    }
    if (isinf(number)) {
        return print("inf");
    }
    if (number > 4294967040.0 || number < -4294967040.0) {
        return print("ovf");
    }
    size_t n = 0;
    if (number < 0.0) {
        n += print('-');
        number = -number;
    }
    double rounding = 0.5;
    for (uint8_t i = 0; i < digits; ++i) {
        rounding /= 10.0;
    }
    number += rounding;
    unsigned long int_part = (unsigned long)number;
    double remainder = number - (double)int_part;
    n += print(int_part);
    if (digits > 0) {
        n += print('.');
    }
    while (digits-- > 0) {
        remainder *= 10.0;
        const int digit = (int)remainder;
        n += print(digit);
        remainder -= digit;
    }
    return n;
}

void String::getBytes(unsigned char *buf, unsigned int bufsize, unsigned int index) const
{
    if (!bufsize || !buf) {
        return;
    }
    if (index >= s_.length()) {
        buf[0] = 0;
        return;
    }
    unsigned int n = bufsize - 1;
    if (n > s_.length() - index) {
        n = s_.length() - index;
    }
    memcpy(buf, s_.data() + index, n);
    buf[n] = 0;
}

std::string String::format(unsigned long long value, unsigned char base)
{
    if (base < 2 || base > 36) {
        base = 10;
    }
    char buf[8 * sizeof(value) + 1];
    char *str = &buf[sizeof(buf) - 1];
    *str = '\0';
    do {
        const char c = value % base;
        value /= base;
        *--str = c < 10 ? c + '0' : c + 'a' - 10;
    } while (value);
    return str;
}

std::string String::format(long long value, unsigned char base)
{
    if (base == 10 && value < 0) {
        return "-" + format(0ULL - (unsigned long long)value, base);
    }
    return format((unsigned long long)value, base);
}

size_t IPAddress::printTo(Print &p) const
{
    size_t n = 0;
    for (int i = 0; i < 3; i++) {
        n += p.print((*this)[i], DEC);
        n += p.print('.');
    }
    return n + p.print((*this)[3], DEC);
}

// ---- Serial and ESP ----

size_t HardwareSerial::write(uint8_t c)
{
    if (c == '\n') {
        line_[len_] = '\0';
        ESP_LOGI(TAG, "%s", line_);
        len_ = 0;
    } else if (c != '\r' && len_ < sizeof(line_) - 1) {
        line_[len_++] = (char)c;
    }
    return 1;
}

const char *EspClass::getChipModel()
{
    esp_chip_info_t info;
    esp_chip_info(&info);
    switch (info.model) {
    case CHIP_ESP32S2: return "ESP32-S2";
    case CHIP_ESP32S3: return "ESP32-S3";
    case CHIP_ESP32C3: return "ESP32-C3";
    case CHIP_ESP32: return "ESP32-D0WD";
    default: return "Unknown";
    }
}

uint8_t EspClass::getChipRevision()
{
    esp_chip_info_t info;
    esp_chip_info(&info);
    return info.revision / 100; // ESP-IDF 5 reports major * 100 + minor; Arduino-ESP32 2.x printed the major.
}

uint32_t EspClass::getPsramSize()
{
    multi_heap_info_t info;
    heap_caps_get_info(&info, MALLOC_CAP_SPIRAM);
    return info.total_free_bytes + info.total_allocated_bytes;
}

uint32_t EspClass::getFlashChipSize()
{
    uint32_t size = 0;
    return esp_flash_get_size(NULL, &size) == ESP_OK ? size : 0;
}

// ---- SPI ----

static constexpr size_t kSpiChunk = 4092;

static spi_host_device_t spi_host(uint8_t bus)
{
    return bus == FSPI ? SPI2_HOST : SPI3_HOST;
}

void SPIClass::begin(int8_t sck, int8_t miso, int8_t mosi, int8_t ss)
{
    (void)ss;
    if (started_) {
        return;
    }
    if (sck < 0 && miso < 0 && mosi < 0) {
        sck = SCK;
        mosi = MOSI;
    }
    sck_ = sck;
    miso_ = miso;
    mosi_ = mosi;
    spi_bus_config_t config = {};
    config.mosi_io_num = mosi;
    config.miso_io_num = miso;
    config.sclk_io_num = sck;
    config.quadwp_io_num = -1;
    config.quadhd_io_num = -1;
    config.max_transfer_sz = kSpiChunk;
    ESP_ERROR_CHECK(spi_bus_initialize(spi_host(bus_), &config, SPI_DMA_CH_AUTO));
    started_ = true;
}

void SPIClass::end()
{
    flush();
    if (device_) {
        spi_bus_remove_device((spi_device_handle_t)device_);
        device_ = nullptr;
    }
    if (started_) {
        spi_bus_free(spi_host(bus_));
        started_ = false;
    }
    heap_caps_free(buffer_);
    buffer_ = nullptr;
}

void SPIClass::setFrequency(uint32_t freq)
{
    flush();
    if (device_ && freq == clock_) {
        return;
    }
    if (device_) {
        spi_bus_remove_device((spi_device_handle_t)device_);
        device_ = nullptr;
    }
    spi_device_interface_config_t config = {};
    config.clock_speed_hz = (int)freq;
    config.mode = 0;
    config.spics_io_num = -1; // the sketch's libraries drive chip select themselves
    config.flags = SPI_DEVICE_HALFDUPLEX; // write-only, like esp_lcd's SPI panel IO
    config.queue_size = 1;
    spi_device_handle_t device;
    ESP_ERROR_CHECK(spi_bus_add_device(spi_host(bus_), &config, &device));
    device_ = device;
    clock_ = freq;
}

void SPIClass::beginTransaction(SPISettings settings)
{
    if (!device_ || settings.clock != clock_) {
        setFrequency(settings.clock);
    }
}

void SPIClass::endTransaction()
{
    flush();
}

void SPIClass::queue(uint8_t data)
{
    if (!buffer_) {
        buffer_ = (uint8_t *)heap_caps_malloc(kSpiChunk, MALLOC_CAP_DMA);
        assert(buffer_);
    }
    buffer_[queued_++] = data;
    if (queued_ == kSpiChunk) {
        flush();
    }
}

uint8_t SPIClass::transfer(uint8_t data)
{
    queue(data);
    return 0;
}

uint16_t SPIClass::transfer16(uint16_t data)
{
    queue(data >> 8);
    queue(data & 0xFF);
    return 0;
}

void SPIClass::flush()
{
    if (!queued_) {
        return;
    }
    if (!device_) {
        setFrequency(1000000);
    }
    spi_transaction_t transaction = {};
    transaction.length = queued_ * 8;
    transaction.tx_buffer = buffer_;
    ESP_ERROR_CHECK(spi_device_polling_transmit((spi_device_handle_t)device_, &transaction));
    queued_ = 0;
}

// ---- SD ----

bool fs::SDFS::begin(uint8_t ss_pin, SPIClass &spi, uint32_t frequency, const char *mountpoint, uint8_t max_files,
    bool format_if_empty)
{
    if (card_) {
        return true;
    }
    if (!spi.started()) {
        spi.begin();
    }
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = spi_host(spi.bus());
    host.max_freq_khz = (int)(frequency / 1000);
    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.gpio_cs = (gpio_num_t)ss_pin;
    slot.host_id = spi_host(spi.bus());
    esp_vfs_fat_sdmmc_mount_config_t mount = {};
    mount.format_if_mount_failed = format_if_empty;
    mount.max_files = max_files;
    sdmmc_card_t *card = nullptr;
    const esp_err_t err = esp_vfs_fat_sdspi_mount(mountpoint, &host, &slot, &mount, &card);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SD card mount failed: %s", esp_err_to_name(err));
        return false;
    }
    card_ = card;
    mountpoint_ = mountpoint;
    ESP_LOGI(TAG, "SD card mounted on %s", mountpoint);
    return true;
}

void fs::SDFS::end()
{
    if (card_) {
        esp_vfs_fat_sdcard_unmount(mountpoint_, (sdmmc_card_t *)card_);
        card_ = nullptr;
    }
}

sdcard_type_t fs::SDFS::cardType()
{
    const sdmmc_card_t *card = (const sdmmc_card_t *)card_;
    if (!card) {
        return CARD_NONE;
    }
    if (card->is_mmc) {
        return CARD_MMC;
    }
    return (card->ocr & SD_OCR_SDHC_CAP) ? CARD_SDHC : CARD_SD;
}

uint64_t fs::SDFS::cardSize()
{
    const sdmmc_card_t *card = (const sdmmc_card_t *)card_;
    return card ? (uint64_t)card->csd.capacity * card->csd.sector_size : 0;
}

// ---- Wire ----

bool TwoWire::begin(int sda, int scl, uint32_t frequency)
{
    (void)frequency; // i2c_master_probe() always runs at the driver's 100 kHz probe speed
    if (bus_) {
        return true;
    }
    i2c_master_bus_config_t config = {};
    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = (gpio_num_t)sda;
    config.scl_io_num = (gpio_num_t)scl;
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = 7;
    config.flags.enable_internal_pullup = true; // as Arduino-ESP32 Wire
    i2c_master_bus_handle_t bus;
    const esp_err_t err = i2c_new_master_bus(&config, &bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus setup failed: %s", esp_err_to_name(err));
        return false;
    }
    bus_ = bus;
    return true;
}

uint8_t TwoWire::endTransmission(bool send_stop)
{
    (void)send_stop;
    if (!bus_) {
        return 4;
    }
    const esp_err_t err = i2c_master_probe((i2c_master_bus_handle_t)bus_, address_, 50);
    switch (err) {
    case ESP_OK: return 0;
    case ESP_ERR_NOT_FOUND: return 2;
    case ESP_ERR_TIMEOUT: return 5;
    default: return 4;
    }
}

// ---- WiFi ----

static constexpr int kMaxScan = 24;

int16_t WiFiClass::scanNetworks()
{
    free(networks_);
    networks_ = nullptr;
    count_ = 0;
    eh_ap_t *found = (eh_ap_t *)calloc(kMaxScan, sizeof(eh_ap_t));
    if (!found) {
        return WIFI_SCAN_FAILED;
    }
    // Waits while the SDK is joining a network, which can take up to 15 s per saved network.
    const int n = eh_wifi_scan(found, kMaxScan, 30000);
    if (n < 0) {
        ESP_LOGE(TAG, "Wi-Fi scan failed");
        free(found);
        return WIFI_SCAN_FAILED;
    }
    if (n > 0) {
        networks_ = (Network *)calloc(n, sizeof(Network));
        if (!networks_) {
            free(found);
            return WIFI_SCAN_FAILED;
        }
    }
    for (int i = 0; i < n; i++) {
        memcpy(networks_[i].ssid, found[i].ssid, sizeof(networks_[i].ssid));
        networks_[i].ssid[sizeof(networks_[i].ssid) - 1] = '\0';
        networks_[i].rssi = found[i].rssi;
        networks_[i].auth = (wifi_auth_mode_t)found[i].auth;
    }
    free(found);
    count_ = n;
    return count_;
}

String WiFiClass::SSID(uint8_t index)
{
    return index < count_ ? String(networks_[index].ssid) : String();
}

int32_t WiFiClass::RSSI(uint8_t index)
{
    return index < count_ ? networks_[index].rssi : 0;
}

wifi_auth_mode_t WiFiClass::encryptionType(uint8_t index)
{
    return index < count_ ? networks_[index].auth : WIFI_AUTH_OPEN;
}

String WiFiClass::SSID()
{
    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) != ESP_OK || mode == WIFI_MODE_NULL) {
        return String();
    }
    wifi_config_t config;
    if (esp_wifi_get_config(WIFI_IF_STA, &config) != ESP_OK) {
        return String();
    }
    char ssid[sizeof(config.sta.ssid) + 1] = {0};
    memcpy(ssid, config.sta.ssid, sizeof(config.sta.ssid));
    volatile uint8_t *bytes = (volatile uint8_t *)&config; // the copy also holds the passphrase
    for (size_t i = 0; i < sizeof(config); i++) {
        bytes[i] = 0;
    }
    return String(ssid);
}

static bool station_ip(esp_netif_ip_info_t *ip)
{
    esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    return netif && esp_netif_is_netif_up(netif) && esp_netif_get_ip_info(netif, ip) == ESP_OK && ip->ip.addr;
}

wl_status_t WiFiClass::status()
{
    esp_netif_ip_info_t ip = {};
    return station_ip(&ip) ? WL_CONNECTED : WL_DISCONNECTED;
}

IPAddress WiFiClass::localIP()
{
    esp_netif_ip_info_t ip = {};
    return station_ip(&ip) ? IPAddress(ip.ip.addr) : IPAddress();
}

bool WiFiClass::disconnect(bool wifioff)
{
    esp_wifi_disconnect();
    if (wifioff) {
        esp_wifi_stop();
    }
    return true;
}

bool WiFiClass::mode(wifi_mode_t mode)
{
    if (mode == WIFI_MODE_NULL) {
        return esp_wifi_stop() == ESP_OK;
    }
    return true;
}
