# Missing IMU Sample Log Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Mark each `@IMU_AXIS` record as having a successful IMU sample or not.

**Architecture:** Add `sample_ok=%u` to the existing axis log format and pass `VarioEstimate::lastImuSampleOk`. Document the field; do not change sensor-read or estimation behavior.

**Tech Stack:** C++17 firmware, existing host checks, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-28-missing-imu-sample-log-design.md`

## Global Constraints

- Add `sample_ok=0|1` to each `@IMU_AXIS` record.
- Do not change BMI160 DRDY/I2C handling, fusion rejection, or Kalman behavior.
- Do not flash the device.

## Review Focus

- Successful read emits `sample_ok=1`: pass `estimate.lastImuSampleOk` to the format string.
- Failed or skipped read emits `sample_ok=0`: same field must remain false on the existing failure path.
- `sample_ok` must remain distinct from `ready`, which indicates fusion startup state.
- Preserve the comma-separated key/value record shape and all existing fields.
- The diagnostic change must not alter estimation outputs; run existing host checks and inspect the estimator diff.

---

### Task 1: Identify missing IMU samples in axis logs

**Files:**
- Modify: `src/vario_task.cpp`
- Modify: `src/docs/BLE_ANDROID.md`
- Test: `test/host/imu_axis_log_schema_check.py`

**Interfaces:**
- Consumes: `VarioEstimate::lastImuSampleOk`.
- Produces: each `@IMU_AXIS` line contains `sample_ok=0` or `sample_ok=1`.

- [x] **Step 1: Add the failing schema test**

The host schema check asserts that `sample_ok=%u` follows `ready=%u` and the matching argument is `estimate.lastImuSampleOk ? 1u : 0u`.

- [x] **Step 2: Verify the schema test fails**

Run: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\.venv-1\Scripts\python.exe test\host\imu_axis_log_schema_check.py`
Expected: FAIL because the `@IMU_AXIS` schema has no `sample_ok` field yet.

- [x] **Step 3: Add and document the sample-status field**

Add `sample_ok=%u` immediately after `ready=%u` and pass `estimate.lastImuSampleOk ? 1u : 0u` in the corresponding argument position. Update `src/docs/BLE_ANDROID.md` to explain that `sample_ok=0` means no successful IMU read was available for that cycle, not an all-zero sensor measurement.

- [x] **Step 4: Verify the schema, host checks, and firmware build**

Run: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\.venv-1\Scripts\python.exe test\host\imu_axis_log_schema_check.py`
Expected: PASS with the sample status distinct from fusion readiness.

Run: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\.venv-1\Scripts\python.exe test\host\run_host_checks.py`
Observed: schema check passes; runner then fails at `startup gyro bias follows corrected gyro-axis signs` in `imu_fusion_checks.exe`. This is outside the IMU-axis log change.

Run: `C:\Users\ozder\.platformio\penv\Scripts\platformio.exe run -e esp32-s3-devkitc-1`
Observed: firmware build succeeds without flashing.
