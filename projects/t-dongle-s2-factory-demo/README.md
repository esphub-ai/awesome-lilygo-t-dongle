# T-Dongle S2 Factory Demo

LILYGO's factory sketch for the T-Dongle-S2 ([`example/factory`](https://github.com/Xinyuan-LilyGO/T-Dongle-ESP32S2/tree/86471ffc844bc619515af97d3a61d7e9daf7f327/example/factory)), built on ESP-IDF with the TFT_eSPI 2.4.43 library bundled upstream. The sketch and the library are compiled as published; `esphub.patch` changes a few lines and `t_dongle_s2_factory/compat/` provides the Arduino-ESP32 calls they use.

## What it shows

The screen steps through the factory tests every 3 s, as upstream:

1. Boot logo, with the backlight fading in.
2. Chip model, chip revision, PSRAM size and flash size.
3. I2C scan on SDA 44 / SCL 43.
4. microSD card over SPI (CLK 12, MISO 13, MOSI 11, CS 10): card type and size, or `Card Mount Failed` four times and `No SD_MMC card attached`.
5. Wi-Fi scan: the number of networks, then each name, signal strength and `*` for a protected network. More than 7 networks switch to the small font.
6. `Connecting to <network>`, `WiFi connected`, the IP address and `Synchronize RTC time` (NTP from `ntp1.aliyun.com` and `pool.ntp.org`).
7. A clock (`YYYY-MM-DD` and `HH-MM-SS`, UTC+8 as upstream), redrawn every second while the red LED on GPIO39 blinks.

Serial lines from the sketch (`scan done`, `no networks found`) go to ESP-IDF logging, so EspHub remote logs show them.

## Wi-Fi and EspHub

- The sketch joined a hard-coded network (`Your-ssid`). The port removes it: EspHub manages the station with its saved networks (`eh_manage_wifi()`), before `setup()` runs. Add or change networks with EspHub (`wifi_add`), not in the source.
- The Wi-Fi scan goes through the EspHub SDK, so it waits while the SDK is joining a network and never interrupts it. The SDK lists each network name once (strongest access point) and at most 24 networks; upstream listed every access point.
- As upstream, the screen waits on `Connecting to` (printing dots) until the station has an IP address, and on `Synchronize RTC time` until NTP answers. With no saved network the line reads `Connecting to` with an empty name.
- **Wi-Fi stays on.** Upstream turned the radio off after the time sync, which would leave the device unreachable from EspHub until it restarts. The port keeps it on; enable `CONFIG_T_DONGLE_S2_FACTORY_WIFI_OFF_AFTER_SYNC` (menu "T-Dongle-S2 Factory Demo") to restore the upstream behaviour. The clock keeps running from the RTC either way.

## Notes

- TFT_eSPI runs on its generic Arduino SPI backend (SPI2, 40 MHz, write-only) instead of its ESP32 register-level backend. The panel setup is TFT_eSPI's: `Setup203_ST7789.h` (135x240, `CGRAM_OFFSET`), rotation 1, BGR, inversion on.
- The console is the native USB port (USB CDC), like the EspHub Bootloader's `esp32s2-4mb` variant.
- Not verified on hardware yet.
