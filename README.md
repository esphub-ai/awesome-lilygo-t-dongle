# awesome-lilygo-t-dongle

EspHub projects and firmware examples for LILYGO T-Dongle series.

## Supported Boards

| Board ID | Model | SoC | Flash | PSRAM |
|---|---|---|---|---|
| `lilygo/t-dongle-s3` | LILYGO T-Dongle-S3 | `esp32s3` | 16 MB (Quad) | None |

## Projects (1)

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| [lvgl-music-demo](projects/lvgl-music-demo) | T-Dongle S3 LVGL Music Demo | `lilygo/t-dongle-s3` | `780ca7d3-bf7c-44a6-9a17-88baa22313b5` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

## Return to EspHub Bootloader

For an in-app **Return to EspHub Bootloader** action, include `eh_agent.h` and call `eh_enter_bootloader()` after `eh_agent_start()` succeeds. The device restarts on success. If the call returns an error, report it in the application.
