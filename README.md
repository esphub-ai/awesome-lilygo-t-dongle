# awesome-lilygo-t-dongle

EspHub projects and firmware examples for LILYGO T-Dongle series.

## Supported Boards

| Board ID | Model | SoC | Flash | PSRAM |
|---|---|---|---|---|
| `lilygo/t-dongle-s3` | LILYGO T-Dongle-S3 | `esp32s3` | 16 MB (Quad) | None |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| `rgb-blink` | T-Dongle-S3 RGB Blink | `lilygo/t-dongle-s3` | `96805085-b2b5-4d98-b98e-234a170d1751` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```
