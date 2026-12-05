// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

// Read-only view of the station that eh_manage_wifi() connects.
class WiFiClass {
public:
    int8_t RSSI(); // 0 while not connected, as in Arduino-ESP32
};

extern WiFiClass WiFi;
