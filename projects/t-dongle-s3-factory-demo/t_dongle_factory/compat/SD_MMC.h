// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

#include "sdmmc_cmd.h"

typedef enum { CARD_NONE, CARD_MMC, CARD_SD, CARD_SDHC, CARD_UNKNOWN } sdcard_type_t;

// Mounts the card on /sdcard over the 4-bit SDMMC host, like Arduino-ESP32 SD_MMC.begin().
class SDMMCFS {
public:
    bool setPins(int clk, int cmd, int d0, int d1, int d2, int d3);
    bool begin(const char *mountpoint = "/sdcard");
    sdcard_type_t cardType();
    uint64_t cardSize();

private:
    int clk_ = -1, cmd_ = -1, d0_ = -1, d1_ = -1, d2_ = -1, d3_ = -1;
    sdmmc_card_t *card_ = nullptr;
};

extern SDMMCFS SD_MMC;
