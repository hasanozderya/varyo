# GPS Build Option Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a build-time GPS enable/disable option and set the ESP32-S3 firmware variant to use it without GPS hardware.

**Architecture:** Keep GPS behavior enabled by default for existing builds. Add `VARIO_ENABLE_GPS` as a compile-time macro in `hardware_config.h`; when disabled, `gps_ui_task.cpp` will keep the display/UI loop, publish an empty `GpsState`, avoid all TinyGPS/HardwareSerial/XCTrack GPS feeding code, and the display will show GPS values as unavailable. The `esp32-s3-devkitc-1` environment will pass `-DVARIO_ENABLE_GPS=0`.

**Tech Stack:** C/C++, Arduino ESP32, PlatformIO, TinyGPSPlus, SCons, existing host C++ check runner.

**Spec:** Conversation-approved short design in this session.

## Global Constraints

- Preserve GPS behavior when `VARIO_ENABLE_GPS` is omitted or set to `1`.
- Set `VARIO_ENABLE_GPS=0` only for the `esp32-s3-devkitc-1` environment.
- Keep SPI pins exactly as configured: SCK `1`, MOSI `2`, MISO `3`.
- Do not remove GPS display or BLE protocol code that may be used by other builds.
- Disabled GPS must not initialize `HardwareSerial`, include or instantiate `TinyGPSPlus`, or call `XcTrackProtocol::GpsStore::feed()`.

## Review Focus

- Default build omits the macro: GPS remains enabled; test `VARIO_ENABLE_GPS` with the macro omitted.
- Explicit GPS enable: GPS pin symbols and `HardwareSerial` path remain available.
- Explicit GPS disable: no GPS UART/TinyGPS/XCTrack work is compiled.
- SPI pins remain independent of GPS pin configuration.
- Disabled GPS display copy is valid for ILI9341 and ST7565R.

---

### Task 1: Add GPS Selection Host Check

**Files:**
- Modify: `test/host/run_host_checks.py`
- Create: `test/host/gps_selection_checks.cpp.in`
- Test: `test/host/gps_selection_checks.cpp.in`

**Interfaces:**
- Consumes: `VARIO_ENABLE_GPS` from `hardware_config.h`.
- Produces: compile-time checks for the default, enabled, and disabled variants.

- [ ] **Step 1: Add a preprocessing test that includes `hardware_config.h` and checks the macro contract.**

The test must assert:
- `VARIO_ENABLE_GPS` is defined.
- When enabled, `Pins::GPS_RX` and `Pins::GPS_TX` exist and equal `0` and `1` respectively.
- When disabled, `Pins::GPS_RX` and `Pins::GPS_TX` do not exist.
- `Pins::SPI_SCK == 1`, `Pins::SPI_MOSI == 2`, and `Pins::SPI_MISO == 3`.

- [ ] **Step 2: Extend `run_host_checks.py` to compile this test once as enabled and once as disabled.**

Use `-DVARIO_ENABLE_GPS=1` and `-DVARIO_ENABLE_GPS=0` on the host compiler commands. Execute both binaries successfully.

- [ ] **Step 3: Run the host checks and verify they fail before the macro is implemented.**

Run: `python test/host/run_host_checks.py`

Expected: failure stating `VARIO_ENABLE_GPS` or the GPS pin symbols are not yet defined.

- [ ] **Step 4: Implement only enough to make this test pass?**

This task is test-only: do not implement production code in this step.

### Task 2: Define GPS Build Macro and Pins

**Files:**
- Modify: `src/hardware_config.h:113-126`
- Modify: `platformio.ini:2-13`

**Interfaces:**
- Produces: `VARIO_ENABLE_GPS` macro, with default `1`.
- Produces: `Pins::GPS_RX == 0` and `Pins::GPS_TX == 1` only when GPS is enabled.
- Produces: `-DVARIO_ENABLE_GPS=0` in the `esp32-s3-devkitc-1` environment.

- [ ] **Step 1: Add macro validation and GPS pins to `hardware_config.h`.**

Define `VARIO_ENABLE_GPS` to `1` only when it is absent, accept only `0` or `1`, and expose `Pins::GPS_RX`/`Pins::GPS_TX` only when enabled. GPS RX/TX shall use `0`/`1` until overridden through build flags.

- [ ] **Step 2: Add `-DVARIO_ENABLE_GPS=0` to this environment's `build_flags`.**

Keep the flag in `platformio.ini`; do not change the existing SPI pin values.

- [ ] **Step 3: Run the GPS selection host check and both firmware builds.**

Run:
- `python test/host/run_host_checks.py`
- `pio run -e esp32-s3-devkitc-1`

Expected: host checks pass and the ESP32-S3 firmware builds successfully with GPS disabled.

### Task 3: Compile Out GPS Runtime Code

**Files:**
- Modify: `src/gps_ui_task.cpp`
- Modify: `src/display.cpp:80-88` and `src/display.cpp:220-245`
- Modify: `src/gps_ui_task.h`

**Interfaces:**
- Consumes: `VARIO_ENABLE_GPS`.
- Produces: disabled-GPS UI behavior with `GpsState` reset to invalid values.
- Keeps: display rendering and UI task scheduling for both display types.

- [ ] **Step 1: Guard GPS-only includes and runtime statements in `gps_ui_task.cpp`.**

When disabled, omit `TinyGPSPlus.h`, `XcTrackProtocol::GpsStore::feed()`, `HardwareSerial`, and all TinyGPS parsing. Start the UI loop with `GpsState state{};`, then periodically write that state to `SharedState`.

- [ ] **Step 2: Guard GPS-only setup and parsing when enabled.**

When enabled, retain the existing `HardwareSerial`, `TinyGPSPlus`, geoid, fix, motion, altitude, and UTC parsing behavior unchanged.

- [ ] **Step 3: Add disabled-GPS display copy.**

In ILI9341 and ST7565R rendering, show `"GPS OFF"` or equivalent unavailable text rather than satellite/fix values when `VARIO_ENABLE_GPS == 0`.

- [ ] **Step 4: Run host checks and ESP32-S3 build.**

Run:
- `python test/host/run_host_checks.py`
- `pio run -e esp32-s3-devkitc-1`

Expected: all checks pass and no GPS initialization or parsing code remains in the disabled build.
