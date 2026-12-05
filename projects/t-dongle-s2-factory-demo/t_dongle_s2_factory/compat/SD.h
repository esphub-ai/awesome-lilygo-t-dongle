// SPDX-License-Identifier: MIT
// Arduino SD over SPI, mounted with esp_vfs_fat_sdspi_mount() on the SPIClass's bus.
#pragma once

#include <stdint.h>

#include "Arduino.h"
#include "FS.h"
#include "SPI.h"

typedef enum { CARD_NONE, CARD_MMC, CARD_SD, CARD_SDHC, CARD_UNKNOWN } sdcard_type_t;

namespace fs {
class SDFS {
public:
    bool begin(uint8_t ss_pin = SS, SPIClass &spi = SPI, uint32_t frequency = 4000000,
        const char *mountpoint = "/sd", uint8_t max_files = 5, bool format_if_empty = false);
    void end();
    sdcard_type_t cardType();
    uint64_t cardSize();

private:
    void *card_ = nullptr;
    const char *mountpoint_ = nullptr;
};
} // namespace fs

extern fs::SDFS SD;
using namespace fs;
