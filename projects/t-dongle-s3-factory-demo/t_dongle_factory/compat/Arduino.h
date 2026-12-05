// SPDX-License-Identifier: MIT
// The Arduino-ESP32 3.x calls made by LILYGO's T-Dongle-S3 factory sketch, implemented on ESP-IDF.
#pragma once

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LOW 0
#define HIGH 1
#define INPUT 0x01
#define OUTPUT 0x03

#define log_d(format, ...) ESP_LOGD("factory", format, ##__VA_ARGS__)

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int digitalRead(uint8_t pin);
unsigned long millis();
void delay(uint32_t ms);
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t resolution);
bool ledcWrite(uint8_t pin, uint32_t duty);

// Serial is the ESP-IDF console (USB Serial/JTAG on this board).
class HardwareSerial {
public:
    void begin(unsigned long) {}
    void print(const char *text) { fputs(text, stdout); }
    void println(const char *text = "") { puts(text); }
    int printf(const char *format, ...) __attribute__((format(printf, 2, 3)));
};

extern HardwareSerial Serial;
