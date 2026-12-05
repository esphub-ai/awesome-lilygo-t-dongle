# Notice

This project builds LILYGO's T-Dongle-S2 factory sketch and the TFT_eSPI library bundled with it. No upstream source is stored in this repository: the build downloads each file from the pinned commit and checks it against `t_dongle_s2_factory/upstream.sha256`.

- Upstream repository: https://github.com/Xinyuan-LilyGO/T-Dongle-ESP32S2
- Upstream commit: `86471ffc844bc619515af97d3a61d7e9daf7f327`
- Upstream licence: MIT License, Copyright (c) 2022 Xinyuan-LilyGO (`LICENSE` in the upstream repository)
- Upstream paths used:
  - `example/factory/factory.ino`, `pin_config.h` and `picoImage.h`: the sketch, its pins and the boot image
  - `lib/TFT_eSPI` (TFT_eSPI 2.4.43 by Bodmer, with LILYGO's `User_Setup_Select.h` selecting `User_Setups/Setup203_ST7789.h` for this board): `TFT_eSPI.cpp`/`.h`, the generic processor backend, the ST7789 driver files, the fonts and the extensions they include

TFT_eSPI carries its own licence terms in `lib/TFT_eSPI/license.txt`: parts derived from Adafruit_ILI9341 and Adafruit_GFX are under the MIT and BSD licences, and Bodmer's additions are under the FreeBSD licence. The Adafruit GFX free fonts in `lib/TFT_eSPI/Fonts/GFXFF` are described in `Fonts/GFXFF/license.txt`.

Changes from upstream:

- `esphub.patch` is the only change to upstream source. It removes the hard-coded `ssid`/`password` and the `WiFi.begin()` call, drops the `WiFi.mode(WIFI_STA)`/`WiFi.disconnect()` before the scan, prints the network EspHub joins on the "Connecting to" line, and puts the final `WiFi.disconnect(true)`/`WiFi.mode(WIFI_OFF)` behind `CONFIG_T_DONGLE_S2_FACTORY_WIFI_OFF_AFTER_SYNC` (off by default).
- `t_dongle_s2_factory/compat/` (this repository, MIT) implements the Arduino-ESP32 2.x calls used by the sketch and TFT_eSPI on ESP-IDF drivers. TFT_eSPI is compiled with its generic SPI backend instead of its ESP32 register-level backend; the LCD bus is write-only.
- `main.cpp` (this repository, MIT) calls `eh_agent_start()` and `eh_manage_wifi()` before `setup()`, then runs `loop()` forever.
