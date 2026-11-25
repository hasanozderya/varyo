# Task 3: Compile Out GPS Runtime Code

## Status

Complete. GPS parsing and UART runtime code are compiled out when
`VARIO_ENABLE_GPS == 0`, while the display task and rendering remain active.

## Implementation

- Guarded `xctrack_protocol.h`, `TinyGPSPlus.h`, and `HardwareSerial.h` in
  `src/gps_ui_task.cpp`.
- Kept the existing enabled-GPS UART setup and TinyGPS geoid, fix, motion,
  altitude, and UTC parsing inside the enabled branch unchanged.
- Disabled builds create `GpsState state{}`, skip UART/TinyGPS work and
  `XcTrackProtocol::GpsStore::feed()`, then continue writing state and running
  display service/render scheduling.
- Added disabled-GPS copies for both renderers:
  - ST7565R status omits satellite count and shows `GPS OFF`, `SPD --`, and
    `HDG --`.
  - ILI9341 header omits satellite count and GPS fields show `SPD --` and
    `HDG --`.
- Updated the `gps_ui_task.h` comment to describe optional GPS parsing and the
  always-active display loop.

## Verification

### Host checks

Command:

```text
python test/host/run_host_checks.py
```

Result: exit code `0`.

Exact passing evidence:

```text
PASS: 413 production C++ checks
PASS: ST7565R renderer stays within the rotated 64-dot width
```

### ESP32-S3 build

Command:

```text
C:\Users\ozder\.platformio\penv\Scripts\pio.exe run -e esp32-s3-devkitc-1
```

Result: exit code `0`.

Exact passing evidence:

```text
Building in release mode
RAM:   [=         ]  13.3% (used 43640 bytes from 327680 bytes)
Flash: [=======   ]  71.8% (used 941329 bytes from 1310720 bytes)
========================= [SUCCESS] Took 40.00 seconds =========================
pio exit code: 0
```

The existing `platformio.ini` has a UTF-8 BOM that this PlatformIO core
rejects. The file was temporarily rewritten without the BOM only for the
build invocation and restored byte-for-byte afterward. The PlatformIO
environment was also restored because the requested `pio.exe` was initially
absent; no project source or configuration change was retained.

## Self-review

- All TinyGPS and GPS-store references in `gps_ui_task.cpp` are within the
  `VARIO_ENABLE_GPS != 0` branch.
- Enabled display strings and GPS formatting remain unchanged.
- Disabled display paths do not reference satellite/fix values for user-facing
  GPS output.
- `git diff --check` passes for all Task 3 files.

## Concerns

`TinyGPSPlus` remains listed as a direct PlatformIO dependency, so PlatformIO
may compile its library object even though disabled firmware has no
`gps_ui_task.cpp` references to it. Removing that dependency would require
separate environment dependency configuration and is outside this task.
