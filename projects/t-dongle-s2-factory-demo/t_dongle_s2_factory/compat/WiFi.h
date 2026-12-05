// SPDX-License-Identifier: MIT
// Read-only Arduino WiFi on the station that EspHub manages (eh_manage_wifi()). Scans go through
// the SDK so they never collide with its connection attempts.
#pragma once

#include <stdint.h>

#include "Arduino.h"
#include "esp_wifi_types.h"

#define WIFI_OFF WIFI_MODE_NULL
#define WIFI_STA WIFI_MODE_STA
#define WIFI_SCAN_FAILED (-2)

typedef enum {
    WL_IDLE_STATUS = 0,
    WL_NO_SSID_AVAIL = 1,
    WL_SCAN_COMPLETED = 2,
    WL_CONNECTED = 3,
    WL_CONNECT_FAILED = 4,
    WL_CONNECTION_LOST = 5,
    WL_DISCONNECTED = 6,
} wl_status_t;

class WiFiClass {
public:
    int16_t scanNetworks();
    String SSID(uint8_t index);
    int32_t RSSI(uint8_t index);
    wifi_auth_mode_t encryptionType(uint8_t index);
    String SSID();
    wl_status_t status();
    IPAddress localIP();
    // Only used when CONFIG_T_DONGLE_S2_FACTORY_WIFI_OFF_AFTER_SYNC turns the radio off as upstream does.
    bool disconnect(bool wifioff = false);
    bool mode(wifi_mode_t mode);

private:
    struct Network {
        char ssid[33];
        int8_t rssi;
        wifi_auth_mode_t auth;
    };
    Network *networks_ = nullptr;
    int16_t count_ = 0;
};

extern WiFiClass WiFi;
