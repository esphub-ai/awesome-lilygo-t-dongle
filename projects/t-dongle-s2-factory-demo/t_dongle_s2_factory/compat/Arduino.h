// SPDX-License-Identifier: MIT
// The Arduino-ESP32 2.x core calls made by LILYGO's T-Dongle-S2 factory sketch and the TFT_eSPI
// library bundled with it, implemented on ESP-IDF in arduino_compat.cpp.
#pragma once

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sdkconfig.h"

typedef uint8_t byte;
typedef bool boolean;

#define LOW 0x0
#define HIGH 0x1
#define INPUT 0x01
#define OUTPUT 0x03

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

// Flash data is memory-mapped on ESP32 chips (Arduino-ESP32 pgmspace.h).
#define PROGMEM
#define pgm_read_byte(addr) (*(const unsigned char *)(addr))
#define pgm_read_word(addr) ({ typeof(addr) _addr = (addr); *(const unsigned short *)(_addr); })
#define pgm_read_dword(addr) ({ typeof(addr) _addr = (addr); *(const uint32_t *)(_addr); })

// Pins of the Arduino-ESP32 esp32s2 variant (pins_arduino.h).
static const uint8_t SS = 34;
static const uint8_t MOSI = 35;
static const uint8_t MISO = 37;
static const uint8_t SCK = 36;

#define digitalPinToBitMask(pin) (1UL << ((pin) % 32))

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int digitalRead(uint8_t pin);
unsigned long millis(void);
unsigned long micros(void);
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);
void yield(void);

// Arduino-ESP32 2.x LEDC API: channels are numbered, pins are attached to a channel.
double ledcSetup(uint8_t channel, double freq, uint8_t resolution_bits);
void ledcAttachPin(uint8_t pin, uint8_t channel);
void ledcWrite(uint8_t channel, uint32_t duty);

// Time (Arduino-ESP32 esp32-hal-time.c): SNTP with a fixed UTC offset.
void configTime(long gmtOffset_sec, int daylightOffset_sec, const char *server1,
    const char *server2 = nullptr, const char *server3 = nullptr);
bool getLocalTime(struct tm *info, uint32_t ms = 5000);

// stdlib_noniso.h
#ifdef __cplusplus
extern "C" {
#endif
char *ltoa(long value, char *result, int base);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
long random(long howbig);
long random(long howsmall, long howbig);

#include <algorithm>
using std::max;
using std::min;

#include "IPAddress.h"
#include "Print.h"
#include "WString.h"

// Serial goes to ESP-IDF logging, one ESP_LOGI line per println(), so EspHub remote logs show it.
class HardwareSerial : public Print {
public:
    void begin(unsigned long baud) { (void)baud; }
    size_t write(uint8_t c) override;
    using Print::write;

private:
    char line_[160];
    size_t len_ = 0;
};
extern HardwareSerial Serial;

class EspClass {
public:
    const char *getChipModel();
    uint8_t getChipRevision();
    uint32_t getPsramSize();
    uint32_t getFlashChipSize();
};
extern EspClass ESP;
#endif
