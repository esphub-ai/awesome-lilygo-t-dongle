# T-Dongle LED Web

Control the light of a LILYGO T-Dongle-S3, T-Dongle-C5 or T-Dongle-S2 from the BOOT button, a web page or EspHub. One firmware source builds for all three boards; the pins and the screen are selected by target in `led_web/led_board.h` and `led_web/include/led_ui.h`.

| Board | Light | Screen | Sources |
|---|---|---|---|
| T-Dongle-S3 | APA102 RGB LED | 0.96" 160x80 ST7735: effect, live color swatch, brightness, web address | [T-Dongle-S3 `examples/factory_screen`](https://github.com/Xinyuan-LilyGO/T-Dongle-S3/tree/fda1b85f75851e6dea66a5eb35f8d8e1bafcebea/examples/factory_screen) |
| T-Dongle-C5 | APA102 RGB LED | Same as the S3 | [T-Dongle-C5 `examples/Factory/pin_config.h`](https://github.com/Xinyuan-LilyGO/T-Dongle-C5/tree/0fe7367959509af38b45bd1b81471018932df625) |
| T-Dongle-S2 | **No RGB LED.** The screen is the light: a large color disc dimmed by the brightness setting. The red LED2 on GPIO39 follows the light's level (strongest channel × brightness, PWM). | 1.14" 240x135 ST7789: the light, effect, brightness bar, web address | [T-Dongle-ESP32S2 `schematic.pdf`, `example/factory/pin_config.h`](https://github.com/Xinyuan-LilyGO/T-Dongle-ESP32S2/tree/86471ffc844bc619515af97d3a61d7e9daf7f327); ST7789 setup from [LilyGo-T-Display-S2 `ESP_IDF_Exapmles`](https://github.com/Xinyuan-LilyGO/LilyGo-T-Display-S2/tree/063a93986aa51c046cb7c9ef84cfed9189d15486/ESP_IDF_Exapmles) |

T-Dongle-S2 pins: LCD MOSI 35, SCK 36, CS 34, DC 37, RST 38, backlight 33 (active high through an S8050), red LED 39, BOOT 0. The console is the native USB port (USB CDC), as in the EspHub Bootloader.

## BOOT button

| Action | Result |
|---|---|
| Click | Next effect: Rainbow, Breathe, Solid, Blink, Candle, Off |
| Hold for 0.7 s | Next palette color. Rainbow, Candle and Off switch to Solid so the color shows. |

The screen shows the effect, the light's live color (a swatch on the S3 and C5, the light itself on the S2), the brightness and the web address. Settings are saved 2 s after the last change and restored at boot.

## Web page

- LAN: `http://<device-ip>/`, shown on the screen once Wi-Fi is up.
- Anywhere: `https://<device-slug>.esphub.sh` through the EspHub tunnel, signed in with the EspHub account that owns the dongle. The T-Dongle-C5 and T-Dongle-S2 keep the tunnel buffers in PSRAM (the S2 also puts the Wi-Fi and lwIP buffers there); the T-Dongle-S3 has none and reserves about 47 KiB of internal RAM at boot.

The page polls the dongle every 2 s, so button presses show up in the browser.

### API

| Method | Path | Body | Response |
|---|---|---|---|
| `GET` | `/api/state` | | Status JSON |
| `POST` | `/api/state` | `{"effect":"solid","color":"#00ff88","brightness":50}` or `{"next":"effect"}` / `{"next":"color"}`. Absent fields are kept. | Status JSON, or `400` with `{"ok":false,"error":...}` |

Status JSON: `{"board":"T-Dongle-S3","effect":"solid","effects":[...],"palette":[...],"color":"#00ff88","brightness":50,"ip":"192.168.1.42","hub":true}`.

## EspHub

- `devices_send` payloads: `"status"`, `"next"`, or the same object as `POST /api/state`. A message with an ID gets the status JSON as its reply (read it with `logs_read`).
- Console command: `led [status|next|effect <name>|color <#rrggbb|next>|brightness <0..100>]`.
- Every change is logged and sent as an `led_state` event with its source (`button`, `web`, `esphub` or `command`).
