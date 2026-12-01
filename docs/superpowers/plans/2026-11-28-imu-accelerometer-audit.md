# IMU Accelerometer Audit Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Correct the IMU sensor-to-fusion axis mapping, expose raw accelerometer counts, and verify/document the range-to-g conversion paths.

**Architecture:** Keep accelerometer calibration in sensor axes, convert the reported sensor basis (+X right, +Y backward, +Z up) to the right-handed fusion basis (+X right, +Y forward, +Z up), and carry raw counts alongside converted samples to the existing axis diagnostic. Audit all supported sensor drivers without changing a range unless its register and scale are proven inconsistent.

**Tech Stack:** C++17 Arduino/ESP32 firmware, PlatformIO, Python host-check runner, C++ host stubs.

**Spec:** `docs/superpowers/specs/2026-11-28-imu-accelerometer-audit-design.md`

## Global Constraints

- Preserve the sensor-marked raw directions: +X right, +Y backward, +Z up.
- Convert acceleration to the right-handed fusion basis as `(sensorX, -sensorY, sensorZ)`.
- Convert gyroscope rates with the corresponding axial-vector transform: `(-sensorGx, sensorGy, -sensorGz)`.
- Keep accelerometer offsets/scales in sensor axes and apply configured inversions after basis conversion.
- Keep BMI160/BMX160 `ACC_CONF (0x40)=0x28` for 100 Hz independently of `ACC_RANGE (0x41)=0x05` for ±4 g.
- Do not change calibration storage, barometer behavior, estimator tuning, or sensor ranges without evidence of a mismatch.
- Do not change other sensor ODR settings as part of this audit.
- Do not use the gravity baseline to normalize an incorrect sensor scale.
- Preserve existing `@IMU_AXIS` fields and append raw signed accelerometer counts in sensor axes.
- The target files already contain user changes; do not commit or stage whole files, and preserve all pre-existing edits.

## Review Focus

- BMI160/BMX160 range and ODR are separate: pin `0x40=0x28` (100 Hz), `0x41=0x05` (±4 g), 8192 counts/g, and 16384 counts as 2 g in `bmi160_checks.cpp.in`.
- Left-handed sensor basis: acceleration and gyro must use their distinct transforms. Pin all six outputs and configured inversion behavior in `imu_fusion_checks.cpp.in`.
- A stationary 2 g sample must not complete startup or establish a 2 g gravity baseline. Pin this in `imu_fusion_checks.cpp.in`.
- Raw diagnostic values must remain signed sensor-register counts while the existing axes remain fusion-frame values. Pin count propagation in `bmi160_checks.cpp.in` and the log schema in `imu_axis_log_schema_check.py`.
- Configured offsets/scales must be applied in sensor axes before basis conversion. Retain and extend the existing configured-offset check in `imu_fusion_checks.cpp.in`.

---

### Task 1: Correct Sensor-to-Fusion Coordinate Mapping

**Files:**
- Modify: `src/imus/ImuFusion.cpp`
- Test: `test/host/imu_fusion_checks.cpp.in`

**Interfaces:**
- Consumes: `ImuFusion::correctAxes(float axG, float ayG, float azG, float gxRadS, float gyRadS, float gzRadS)`.
- Produces: `ImuFusionAxes` in the right-handed fusion frame, with accelerometer `(sensorX, -sensorY, sensorZ)` and gyro `(-sensorGx, sensorGy, -sensorGz)` after configured offsets/scales and before the existing per-axis inversion flags.

- [ ] **Step 1: Write failing axis and startup checks**

  Extend the existing checks to assert that input `(0.1, 0.2, 0.9, 0.01, 0.02, 0.03)` maps to `(0.1, -0.2, 0.9, -0.01, 0.02, -0.03)` before inversions, that sensor-axis accelerometer offsets are applied before transformation, and that with `invertGx=true`, startup gyro bias for input `(0.02, -0.03, 0.01)` becomes `(0.02, -0.03, -0.01)`. Add a sustained 2 g input case that remains not-ready and leaves the gravity baseline at zero.

- [ ] **Step 2: Run the focused host checks and confirm failure**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: the fusion checks fail on the current hard-coded 90-degree mapping or the new 2 g startup assertion.

- [ ] **Step 3: Implement the explicit basis conversion**

  In `ImuFusion::correctAxes()`, keep offset/scale correction in sensor axes, then map acceleration to `(calAx, -calAy, calAz)` and gyro to `(-gxRadS, gyRadS, -gzRadS)`. Apply the existing inversion flags to those mapped axes. Do not change startup acceptance or gravity-baseline behavior.

- [ ] **Step 4: Run the focused host checks**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: fusion, BMI160/BMX160 driver, and IMU calibration host checks pass.

### Task 2: Propagate Raw Accelerometer Counts to Diagnostics

**Files:**
- Modify: `src/imus/imu_hardware.h`
- Modify: `src/imus/bmi160.cpp`
- Modify: `src/imus/bmi270.cpp`
- Modify: `src/imus/bno055.cpp`
- Modify: `src/imus/lsm6ds_family.cpp`
- Modify: `src/imus/mpu6050.cpp`
- Modify: `src/imus/imu.h`
- Modify: `src/imus/imu.cpp`
- Modify: `src/vario/vario_estimator.h`
- Modify: `src/vario/vario_estimator.cpp`
- Modify: `src/vario_task.cpp`
- Test: `test/host/bmi160_checks.cpp.in`
- Test: `test/host/imu_axis_log_schema_check.py`

**Interfaces:**
- Consumes: `ImuHardwareSample` returned by each selected driver.
- Produces: `ImuHardwareSample::rawAccelCounts[3]` and `VarioEstimate::rawAccelCounts[3]` as `int16_t`; `Imu::rawAccelCounts() const` returns `const int16_t*`; `@IMU_AXIS` appends `raw_cnt_x`, `raw_cnt_y`, and `raw_cnt_z`.

- [ ] **Step 1: Write failing raw-count and schema checks**

  In `bmi160_checks.cpp.in`, assert that a raw Z count of 8192 is retained as 8192 while converting to approximately 1 g, and that a raw Z count of 16384 is retained as 16384 while converting to approximately 2 g. Extend `imu_axis_log_schema_check.py` to require the three appended `raw_cnt_*` fields and their `estimate.rawAccelCounts[0..2]` arguments; extend its parsed-call boundary through the final raw-count argument.

- [ ] **Step 2: Run the focused checks and confirm failure**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: compilation or assertions fail because raw counts are not yet propagated to `ImuHardwareSample` and the log schema.

- [ ] **Step 3: Capture raw counts in every supported driver**

  Add `int16_t rawAccelCounts[3]` to `ImuHardwareSample`. Populate it from the already-decoded signed accelerometer words in BMI160/BMX160, BMI270, BNO055, LSM6DS-family, and MPU6050 drivers without changing their existing scale conversions.

- [ ] **Step 4: Carry counts through the estimator and append diagnostic fields**

  Cache the sample counts in `Imu`, copy them into `VarioEstimate` when an IMU sample is accepted, and append `raw_cnt_x/y/z` as signed decimal values to `@IMU_AXIS`. Leave the existing `ax/ay/az` fusion-frame values and `sample_ok` behavior intact.

- [ ] **Step 5: Run the focused host checks**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: the BMI160 ±4 g conversion/count assertions and the `@IMU_AXIS` schema check pass.

### Task 3: Keep BMI160 ODR Independent from Its Range

**Files:**
- Modify: `src/imus/bmi160.cpp`
- Test: `test/host/bmi160_checks.cpp.in`

**Interfaces:**
- Consumes: the BMI160/BMX160 recovery configuration writes to `ACC_CONF` (`0x40`) and `ACC_RANGE` (`0x41`).
- Produces: 100 Hz accelerometer ODR (`0x40=0x28`) with the existing ±4 g range (`0x41=0x05`).

- [ ] **Step 1: Write the failing register assertion**

  Change the host check to assert `Wire.getRegister(0x40) == 0x28` and `Wire.getRegister(0x41) == 0x05`, identifying the former as the 100 Hz accelerometer configuration and the latter as the ±4 g range.

- [ ] **Step 2: Run the focused host checks and confirm failure**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: the BMI160/BMX160 register assertion fails because the current driver writes `0x40=0x29`.

- [ ] **Step 3: Restore the 100 Hz accelerometer configuration**

  Change only the BMI160/BMX160 `ACC_CONF` write from `0x29` to `0x28`; retain the `ACC_RANGE` write `0x05` and the existing ±4 g conversion divisor.

- [ ] **Step 4: Run the focused host checks**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: the register, raw-count conversion, fusion, and calibration checks pass.

### Task 4: Document Sensor-Specific Acceleration Ranges and Verify Firmware

**Files:**
- Modify: `src/docs/IMU_SELECTION.md`
- Modify: `src/docs/BLE_ANDROID.md`
- Verify: `platformio.ini`, `src/hardware_config.h`, all five sensor-driver implementations

**Interfaces:**
- Consumes: driver register settings, ODR values, and raw-count-to-g conversion factors.
- Produces: documentation that lists each supported sensor family’s configured acceleration range and conversion factor, including BMI160/BMX160 at ±4 g and 100 Hz.

- [ ] **Step 1: Replace the inaccurate shared-range statement**

  Cross-check each supported driver’s configuration register, data-register ordering, signed byte decoding, conversion factor, and saturation threshold. Document the verified ranges and scales: MPU6050 ±8 g (`0x1C=0x10`, 4096 counts/g), LSM6DS-family ±8 g (`0x10=0x4C`, 0.000244 g/count), BMI160/BMX160 ±4 g (`0x40=0x28` for 100 Hz; `0x41=0x05`, 8192 counts/g), BMI270 ±8 g (4096 counts/g), and BNO055 ±8 g (980.665 counts/g). Do not change other drivers’ range or scale values unless the audit proves a mismatch. Update `BLE_ANDROID.md` to describe the internal right-handed mapping, raw sensor-frame counts, and zero-default inversion flags.

- [ ] **Step 2: Run IMU host checks**

  Run: `python test\host\run_host_checks.py --stop-after-imu`

  Expected: all included IMU host checks pass.

- [ ] **Step 3: Build the selected firmware**

  Run: `pio run -e esp32-s3-devkitc-1`

  Expected: PlatformIO completes the ESP32-S3 build successfully.

- [ ] **Step 4: Review the final diff**

  Run: `git diff -- src/imus src/vario src/vario_task.cpp test/host src/docs/IMU_SELECTION.md src/docs/BLE_ANDROID.md`

  Expected: the diff contains only the planned implementation edits in addition to pre-existing user changes; do not stage or commit these dirty files.
