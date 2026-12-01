# GMG12864-06D ST7565R Display Design

## Intent

Add a monochrome 128×64 ST7565R SPI display option beside the existing ILI9341
color TFT. The selected display is compile-time configurable so existing
hardware behavior remains unchanged.

## Approaches

1. Retain ILI9341 and add an ST7565R parallel driver with a full custom renderer.
2. Use U8g2 for ST7565R 4-wire SPI and add a compact monochrome renderer
   (selected approach).

The panel has SPI pins SCK, MOSI, CS, RS and RES. U8g2 provides the ST7565R
transfer and contrast setup while the firmware keeps one `Display` interface.
This avoids duplicating UI task state and preserves the existing 320×240 ILI9341
build by default.

## Goals

- Support `DISPLAY_ST7565R_SPI` as a compile-time display type.
- Use SPI pins already present in `Pins`: CS=10, DC/RS=11, RST=12,
  SCK=14, MOSI=15.
- Render vario, altitude, GPS status and BLE/flight status on 128×64.
- Preserve ILI9341 as the default display.

## Non-goals

- Adding 8080 parallel support.
- I2C/ST7565R conversion modules.
- Changing sensor or GPS behavior.
- Making runtime display hot-swapping available.
