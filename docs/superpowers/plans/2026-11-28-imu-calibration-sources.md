# IMU Calibration Sources Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Keep fixed IMU axis corrections in config, startup residuals in RAM, and persist only app-triggered gyro ground calibration plus its temperature validity reference.

**Architecture:** Keep `ImuFusionConfig` as the fixed accelerometer correction source; `ImuFusion::updateSample()` already applies these values, so do not change the fusion path. Replace the persisted calibration payload with version 5 containing gyro biases and temperature, while continuing to read version-4 records and ignoring their accelerometer residual.

**Tech Stack:** C++17 firmware, Arduino Preferences/NVS, FreeRTOS queues, existing native host-check runner.

**Spec:** `docs/superpowers/specs/2026-11-28-imu-calibration-sources-design.md`

## Global Constraints

- The fixed accelerometer offsets and scales in `ImuFusionConfig` remain the source of truth for static axis correction. `ImuFusion::updateSample()` already applies them to active fusion input; do not apply them a second time.
- Startup calibration remains runtime-only; it is not read from or written to persistent storage.
- The app-triggered ground calibration continues to persist its three gyro biases and calibration temperature. The existing ±10°C validity check stays.
- Do not persist the scalar accelerometer norm residual: it is not consumed by the active estimator. Keep it as a runtime diagnostic for the current boot.
- Continue loading existing version-4 calibration records, using their gyro biases and temperature while ignoring the legacy accelerometer residual. Write only the smaller version-5 record for new calibrations.
- Leave unrelated settings and tunables persistence untouched.

## Review Focus

- No record or malformed record: calibration must remain invalid and gyro biases must stay zero; test missing and invalid records.
- Existing version-4 record: calibrated gyro biases and temperature must still load while the saved accelerometer residual is ignored; test legacy loading.
- New version-5 record: only gyro biases and temperature are persisted; test the exact payload size and values.
- Temperature boundary: a difference of exactly 10°C remains valid and a difference greater than 10°C is invalid; test both.
- Storage failure: failed NVS write must not report a successful calibration; test the existing `SaveFailed` status behavior.

---

### Task 1: Narrow IMU Calibration Persistence

**Files:**
- Create: `test/host/imu_calibration_checks.cpp.in`
- Create: `test/host/imu_stubs/Preferences.h`
- Create: `test/host/imu_stubs/freertos/queue.h`
- Modify: `test/host/run_host_checks.py`
- Modify: `test/host/bmi160_checks.cpp.in`
- Modify: `src/imus/imu.cpp`
- Modify: `src/imus/imu.h`
- Modify: `src/docs/IMU_SELECTION.md`
- Test: `test/host/imu_calibration_checks.cpp.in`
- Regression test: `test/host/imu_fusion_checks.cpp.in`

**Interfaces:**
- Test driver: compile `src/imus/imu.cpp` and `src/imus/bmi160.cpp` with the existing IMU Arduino/Wire stubs and isolated Preferences/queue stubs.
- Persistent v5 payload: `uint32_t version`, `uint32_t sensorType`, `float gyroDps[3]`, `float temperatureC`.
- Legacy v4 payload: retain the existing field layout only for reading; ignore its `accelBiasG`.
- Keep `Imu::accelBiasG()` as a current-boot diagnostic for the existing CSV output, but do not include that value in NVS payloads.

- [ ] **Step 1: Add focused host tests and isolated stubs**

Add test cases for:
- `testMissingOrInvalidCalibrationStartsUncalibrated`: missing and malformed records leave calibration invalid and gyro biases zero;
- `testV4CalibrationLoadsGyroAndTemperatureOnly`: a valid version-4 record loads gyro biases and temperature while ignoring its accelerometer residual;
- `testGroundCalibrationWritesV5WithoutAccelResidual`: an app-triggered calibration writes only version, sensor type, three gyro biases, and temperature;
- `testCalibrationTemperatureToleranceBoundary`: exactly ±10°C is valid and a larger difference is invalid;
- `testNvsWriteFailureDoesNotMarkCalibrationSaved`: a failed storage write leaves status `SaveFailed`.

Register the standalone IMU calibration test in `run_host_checks.py`, with a `--stop-after-imu` option to finish after the related IMU checks. Use isolated stubs so the existing generic Preferences stub and unrelated host tests are unchanged. Also add `testConfiguredAccelCorrectionIsUsedInStartupFusion` in `imu_fusion_checks.cpp.in`. Make axis-only assertions use an explicit identity calibration config rather than relying on current nonzero defaults; verify that a nonzero configured accelerometer correction is applied by `updateSample()` during startup/fusion.

- [ ] **Step 2: Run the focused host test and confirm it fails against the old record behavior**

Run: `python test/host/run_host_checks.py`

Expected: existing fusion checks pass with explicit test configurations; the new persistence test fails because the current implementation writes/loads the version-4 record including `accelBiasG`.

- [ ] **Step 3: Implement version-5 persistence in `src/imus/imu.cpp` and `src/imus/imu.h`**

Increment the written calibration version to 5. Write only gyro biases and calibration temperature. Keep the accelerometer norm residual in RAM for current-boot diagnostics and retain existing measurement acceptance checks. In `loadCalibration()`, dispatch by record size/version; for v4, validate sensor type, gyro ranges, and temperature, copy only gyro biases and temperature, and ignore the old residual. Keep the ±10°C temperature validity check. Remove obsolete scalar-persistence state/API without changing the existing CSV field.

- [ ] **Step 4: Verify fixed config corrections and startup calibration remain unchanged**

Run: `python test/host/run_host_checks.py --stop-after-imu`

Expected: all pre-BMP host checks pass, including the new persistence cases and existing startup calibration, tilt, gyro-sign, and BMX160 register checks.

The full `python test/host/run_host_checks.py` was also attempted. It currently reaches unrelated BMP3xx checks and fails on their existing register/measurement expectations; do not change barometer code in this task.

- [ ] **Step 5: Update IMU calibration documentation**

Update `src/docs/IMU_SELECTION.md` to document that fixed accelerometer offsets/scales live in `ImuFusionConfig`, app-triggered ground calibration persists gyro bias and temperature, the temperature check is ±10°C, and startup residual calibration is recalculated in RAM rather than saved. Note that old v4 calibration records remain readable.

- [ ] **Step 6: Build the firmware**

Run: `pio run -e esp32-s3-devkitc-1`

Expected: successful firmware build with no new warnings or errors.
