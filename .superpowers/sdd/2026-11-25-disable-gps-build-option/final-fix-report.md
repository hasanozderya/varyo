# Final fix report

## Scope
- Removed the UTF-8 BOM from `platformio.ini` while preserving all existing content and the `-DVARIO_ENABLE_GPS=0` build flag for `esp32-s3-devkitc-1`.
- Updated `README.md` hardware documentation to match the configured board state:
  - SPI SCK/MOSI/MISO = 1/2/3
  - GPS RX/TX disabled in the `esp32-s3-devkitc-1` variant; when `VARIO_ENABLE_GPS=1`, defaults are RX=0/TX=1 and remain overrideable via build flags
  - ST7565R CS/DC/RST = 10/11/12 with SPI 1/2/3
  - Added the note that the `esp32-s3-devkitc-1` build sets `VARIO_ENABLE_GPS=0` and GPS can be enabled by changing that build flag
- Left the display declarations and runtime code unchanged for the false signature finding.

## Verification
- `python test/host/run_host_checks.py` -> PASS (`413 production C++ checks` plus ST7565R renderer validation)
- `C:\Users\ozder\.platformio\penv\Scripts\pio.exe run -e esp32-s3-devkitc-1` -> SUCCESS (firmware build completed without errors)

## Notes
- The build reports no GPS UART symbols when GPS is disabled; this is expected for the `VARIO_ENABLE_GPS=0` build and does not require a runtime change.