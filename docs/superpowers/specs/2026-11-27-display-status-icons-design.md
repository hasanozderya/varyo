# Display Status Icons Design

## Intent

Show Bluetooth and GPS connectivity at the display's upper-right corner
without displacing measured values.

## Requirements

- Bluetooth icon reflects `BleLinkState.connected`.
- GPS icon reflects `GpsState.fix`.
- Active icons remain continuously visible.
- Inactive icons blink in a 500 ms on / 500 ms off cycle.
- ST7565R uses two 8×8 monochrome bitmaps placed at x=44 and x=55, y=1.
- ILI9341 uses matching compact line icons in the upper-right header.
- Existing status text, coordinates, and measured-value rows remain unchanged.

## Non-goals

- No new BLE characteristic, protocol field, or GPS source.
- No pairing/authentication encoding in the Bluetooth icon.
- No signal strength, satellite-count bars, or animated icon transitions.

## Verification

- Host test pins icon drawing for active states.
- Host test pins hidden/visible alternating states when inactive.
- Bounds checks verify the ST7565R 64×128 layout.
- Host suite and PlatformIO production build run before COM5 upload.
