# Varyo firmware

Varyo is an ESP32-S3 barometric variometer. It combines a barometer and IMU for
vertical-speed estimation, and provides a display, I2S audio, and BLE telemetry
and controls. GPS and XCTrack output are optional build features.

The firmware version is **2.3.0**. The project is configured for an
ESP32-S3-DevKitC-1 with 4 MB flash. Its current source defaults are a BMX160 IMU,
a BMP388 barometer, and a GMG12864-06D ST7565R display. GPS is disabled in the
standard PlatformIO environment; BLE is enabled.

## What it does

- Runs sensor supervision and barometer/IMU vario estimation at 100 Hz, with a
  barometric fallback when IMU fusion is unavailable.
- Shows flight data on the selected display and produces vario tones and
  recorded audio cues through a MAX98357A I2S amplifier.
- Provides BLE telemetry, settings, status, and trend history. QNH and audio
  settings and the selected sensor-filter mode are stored on the device;
  other filter tuning constants are fixed in the firmware.
- Tracks flight state on the device and supports optional GPS and XCTrack data.
- Supports BLE Legacy OpenDroneID reception and optional experimental
  broadcasting. Broadcasting is off by default and is not a certification or
  claim of regulatory compliance.

The firmware does not provide maps, airspace warnings, landing-site guidance,
or persistent flight/IGC files. Those are phone-application responsibilities.
Displayed MSL altitude is not height above terrain. See the [integration
overview](INTEGRATION.md) and [documentation index](docs/README.md) for the
current feature boundaries and limitations.

## Build and run

1. Install PlatformIO Core and the ESP32 toolchain used by the project.
2. Connect the hardware described in [Hardware](docs/HARDWARE.md). Confirm the
   sensor, display, and I2C addresses in `src/hardware_config.h` before
   powering the board.
3. Build the default BLE-enabled firmware:

   ```powershell
   pio run -e esp32-s3-devkitc-1
   ```

4. Run the host checks:

   ```powershell
   python test/host/run_host_checks.py
   ```

   See the [testing guide](docs/TESTING.md#bilinen-host-suite-engeli) for the
   current host-suite limitation.

5. To flash and inspect serial output:

   ```powershell
   pio run -e esp32-s3-devkitc-1 --target upload
   pio device monitor
   ```

The default build has GPS disabled. Enable it only after checking the UART and
SPI pin assignments in the [hardware guide](docs/HARDWARE.md). A successful
host check or firmware build does not replace testing on the actual board,
sensors, display, phone, and speaker.

## Documentation

- [Documentation index](docs/README.md)
- [Getting started and build](docs/GETTING_STARTED.md)
- [Hardware and pin map](docs/HARDWARE.md)
- [Firmware architecture](docs/ARCHITECTURE.md)
- [Calibration and saved settings](docs/CALIBRATION.md)
- [BLE and Android protocol](docs/integrations/BLE_ANDROID.md)
- [Remote ID](docs/REMOTE_ID.md)
- [XCTrack setup](docs/integrations/XCTRACK_SETUP.md)
- [Testing and device acceptance](docs/TESTING.md)
- [Troubleshooting](docs/TROUBLESHOOTING.md)
- [Analysis and calibration tools](docs/tools/README.md)
- [Release history](CHANGELOG.md)

Detailed sensor-selection references are linked from the [hardware guide](docs/HARDWARE.md).
