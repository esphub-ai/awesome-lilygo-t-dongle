// SPDX-License-Identifier: MIT
// Arduino Wire, enough for an address scan: endTransmission() probes the address with the
// ESP-IDF I2C master driver and returns Arduino's codes (0 ACK, 2 address NACK, 4 error, 5 timeout).
#pragma once

#include <stdint.h>

class TwoWire {
public:
    bool begin(int sda = -1, int scl = -1, uint32_t frequency = 0);
    void beginTransmission(uint16_t address) { address_ = address; }
    uint8_t endTransmission(bool send_stop = true);

private:
    void *bus_ = nullptr;
    uint16_t address_ = 0;
};

extern TwoWire Wire;
