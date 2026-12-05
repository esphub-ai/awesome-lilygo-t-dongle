# awesome-lilygo-t-dongle

EspHub projects and firmware examples for LILYGO T-Dongle series.

## On EspHub

[EspHub](https://esphub.ai) gives coding agents such as Claude Code, Codex, and Cursor MCP tools to build, wirelessly OTA-flash, roll back, and remotely access ESP32 boards. The projects in this repository are published to the EspHub catalog and can be installed over the air.

- **Board pages:** [LILYGO T-Dongle-C5](https://esphub.ai/boards/lilygo/t-dongle-c5) · [LILYGO T-Dongle-S2](https://esphub.ai/boards/lilygo/t-dongle-s2) · [LILYGO T-Dongle-S3](https://esphub.ai/boards/lilygo/t-dongle-s3)
- **Project pages:** [T-Dongle C5 Factory Demo](https://esphub.ai/projects/t-dongle-c5-factory-demo) · [T-Dongle LED Web](https://esphub.ai/projects/t-dongle-led-web) · [T-Dongle S2 Factory Demo](https://esphub.ai/projects/t-dongle-s2-factory-demo) · [T-Dongle S3 Factory Demo](https://esphub.ai/projects/t-dongle-s3-factory-demo)
- **Compare:** [ESP32-S3 boards with display](https://esphub.ai/boards/best/esp32-s3-display) · [Wi-Fi 6 / Thread / Zigbee boards](https://esphub.ai/boards/best/esp32-wifi6-thread)
- **Browse:** [All LILYGO boards](https://esphub.ai/boards/lilygo) · [All ESP32 boards](https://esphub.ai/boards) · [All projects](https://esphub.ai/projects)

## Supported Boards

| Board ID | Model | SoC | Flash | PSRAM |
|---|---|---|---|---|
| `lilygo/t-dongle-c5` | LILYGO T-Dongle-C5 | `esp32c5` | 16 MB (Quad) | 8 MB (Quad) |
| `lilygo/t-dongle-s2` | LILYGO T-Dongle-S2 | `esp32s2` | 4 MB (Quad) | 8 MB (Quad) |
| `lilygo/t-dongle-s3` | LILYGO T-Dongle-S3 | `esp32s3` | 16 MB (Quad) | None |

## Projects (4)

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| [t-dongle-c5-factory-demo](projects/t-dongle-c5-factory-demo) | T-Dongle C5 Factory Demo | `lilygo/t-dongle-c5` | `1b2c4cf2-7d37-4eff-b1d3-e4253dd649be` |
| [t-dongle-led-web](projects/t-dongle-led-web) | T-Dongle LED Web | `lilygo/t-dongle-c5`, `lilygo/t-dongle-s2`, `lilygo/t-dongle-s3` | `92632032-c879-4dd9-a299-27ef8fd53b72` |
| [t-dongle-s2-factory-demo](projects/t-dongle-s2-factory-demo) | T-Dongle S2 Factory Demo | `lilygo/t-dongle-s2` | `868d8160-cd56-4f6e-9460-eaed9d9a4238` |
| [t-dongle-s3-factory-demo](projects/t-dongle-s3-factory-demo) | T-Dongle S3 Factory Demo | `lilygo/t-dongle-s3` | `936eeb52-9ed6-4690-ba7f-4e1ceff8c269` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

## Return to EspHub Bootloader

For an in-app **Return to EspHub Bootloader** action, include `eh_agent.h` and call `eh_enter_bootloader()` after `eh_agent_start()` succeeds. The device restarts on success. If the call returns an error, report it in the application.
