# T-Dongle LED Web

Control the APA102 RGB LED of a LILYGO T-Dongle-S3 or T-Dongle-C5 from the BOOT button, a web page or EspHub. One firmware source builds for both boards: they share the 0.96" 160x80 ST7735 screen, the single APA102 LED and the BOOT button, on different pins (`led_web/led_board.h`).

## BOOT button

| Action | Result |
|---|---|
| Click | Next effect: Rainbow, Breathe, Solid, Blink, Candle, Off |
| Hold for 0.7 s | Next palette color. Rainbow, Candle and Off switch to Solid so the color shows. |

The screen shows the effect, a swatch with the LED's live color, the brightness and the web address. Settings are saved 2 s after the last change and restored at boot.

## Web page

- LAN: `http://<device-ip>/`, shown on the screen once Wi-Fi is up.
- Anywhere: `https://<device-slug>.esphub.sh` through the EspHub tunnel, signed in with the EspHub account that owns the dongle. The T-Dongle-C5 keeps the tunnel buffers in PSRAM; the T-Dongle-S3 has none and reserves about 47 KiB of internal RAM at boot.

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
