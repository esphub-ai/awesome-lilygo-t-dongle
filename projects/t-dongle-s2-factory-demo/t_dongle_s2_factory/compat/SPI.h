// SPDX-License-Identifier: MIT
// Arduino SPI for TFT_eSPI's generic backend and the SD card bus. The display only writes, so
// transfer() queues bytes and returns 0; queued bytes go out before any GPIO changes (TFT_eSPI
// drives DC and CS with digitalWrite) and when a transaction ends.
#pragma once

#include <stddef.h>
#include <stdint.h>

#define SPI_HAS_TRANSACTION
#define MSBFIRST 1
#define SPI_MODE0 0
#define SPI_MODE1 1
#define SPI_MODE2 2
#define SPI_MODE3 3

// Arduino-ESP32 bus numbers on the ESP32-S2: FSPI is SPI2, HSPI is SPI3.
#define FSPI 1
#define HSPI 2

class SPISettings {
public:
    SPISettings(uint32_t clock = 1000000, uint8_t bit_order = MSBFIRST, uint8_t data_mode = SPI_MODE0)
        : clock(clock), bit_order(bit_order), data_mode(data_mode) {}
    uint32_t clock;
    uint8_t bit_order;
    uint8_t data_mode;
};

class SPIClass {
public:
    explicit SPIClass(uint8_t bus = HSPI) : bus_(bus) {}
    // Without pins, uses the esp32s2 variant's SCK and MOSI. MISO is left out: nothing reads the bus.
    void begin(int8_t sck = -1, int8_t miso = -1, int8_t mosi = -1, int8_t ss = -1);
    void end();
    void beginTransaction(SPISettings settings);
    void endTransaction();
    void setFrequency(uint32_t freq);
    uint8_t transfer(uint8_t data);
    uint16_t transfer16(uint16_t data);
    void flush();

    uint8_t bus() const { return bus_; }
    int8_t pinSCK() const { return sck_; }
    int8_t pinMISO() const { return miso_; }
    int8_t pinMOSI() const { return mosi_; }
    bool started() const { return started_; }

private:
    void queue(uint8_t data);

    uint8_t bus_;
    int8_t sck_ = -1, miso_ = -1, mosi_ = -1;
    bool started_ = false;
    uint32_t clock_ = 0;
    void *device_ = nullptr;
    uint8_t *buffer_ = nullptr;
    size_t queued_ = 0;
};

extern SPIClass SPI;
