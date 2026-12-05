# Notice

This project is a native ESP-IDF rewrite of the LILYGO T-Dongle-C5 factory example. It reproduces the example's behaviour and LVGL screen with ESP-IDF drivers instead of building the Arduino sketch.

- Upstream repository: https://github.com/Xinyuan-LilyGO/T-Dongle-C5
- Upstream commit: `0fe7367959509af38b45bd1b81471018932df625`
- Upstream paths used as the reference:
  - `examples/Factory/Factory.ino` and `examples/Factory/pin_config.h`: setup, screen, SD card test, LED and button behaviour
  - `lib/lcd_st7735/st7735.cpp` and `st7735.h`: ST7735 initialisation sequence, rotation and panel offsets
  - `lib/Button/LilyGo_Button.cpp` and `LilyGo_Button.h`: BOOT button state machine
  - `lib/apa102-arduino/APA102.h`: APA102 frame format
  - `lib/lv_conf.h`: LVGL configuration mirrored in `sdkconfig.defaults`

The upstream repository has no `LICENSE` file, and `Factory.ino`, `pin_config.h` and the `lcd_st7735` driver carry no licence or copyright notice. They are published by LILYGO (ShenZhen XinYuan Electronic Technology Co., Ltd). The bundled libraries state their own licences:

- `lib/Button`: MIT License, Copyright (c) 2023 ShenZhen XinYuan Electronic Technology Co., Ltd (Lewis He).
- `lib/apa102-arduino`: MIT License, Copyright (c) 2015-2020 Pololu Corporation (www.pololu.com).

Changes from the upstream example:

- Wi-Fi uses the networks saved in EspHub (`eh_manage_wifi()`) instead of a hard-coded network. The Wi-Fi line follows the connection instead of showing the result of a single 10 s attempt at boot, and long network names end in "..." inside the row.
- The LVGL task starts after the screen is built, so LVGL is only used from one task.
- LVGL 8.3.11 replaces the bundled 8.3.1 (same 8.3 API).
- Serial messages go through ESP-IDF logging (`ESP_LOGI`, and `ESP_LOGE` for failures) instead of `Serial`, so EspHub remote logs show them. The file contents are logged on the "Read from file:" line, and a failed card mount names the error.
