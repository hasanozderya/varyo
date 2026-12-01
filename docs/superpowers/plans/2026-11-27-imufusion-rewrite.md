# IMU Fusion Rewrite Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the ad-hoc IMU/gravity-removal path with a tested Mahony `ImuFusion` component while preserving the existing 3-state barometer/Kalman architecture.

**Architecture:** Add a driver-independent Mahony/LPF/startup-calibration class, feed its filtered World-Z acceleration into the existing `AltitudeKalman`, and keep barometer-only fallback authoritative. Integrate serial diagnostics and startup audio gating into the existing 100 Hz task rather than adding blocking work to `main.cpp`.

**Tech Stack:** C++17, ESP32 Arduino, BMX160 current hardware, BMP388 current barometer, FreeRTOS, existing host C++ checks, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-27-imufusion-rewrite-design.md`

## Global Constraints

- Current hardware remains BMX160 @0x68 + BMP388 @0x76; do not switch build defaults.
- `ImuFusion` input units are acceleration in g and angular rate in rad/s.
- Startup calibration duration is at least 1500 ms and no more than 2000 ms of valid stationary samples.
- World-Z acceleration is gravity-subtracted and then passed through a 15 Hz one-pole LPF.
- Accelerometer correction Kp is zero above 10% deviation from the calibrated gravity magnitude.
- IMU remains active during constant bank/tilt; low gyro rate alone never disables fusion.
- Vario audio remains muted until startup IMU calibration is complete when an IMU is available.
- Serial axis diagnostics default off and never exceed 50 Hz.
- Preserve the existing 3-state Kalman `[altitude, vertical velocity, acceleration bias]`.

## Review Focus

- Motion during startup must restart, not complete, bias/gravity calibration.
- Quaternion convention must preserve the existing body-to-world projection.
- A 45-degree static tilt must not produce World-Z acceleration from gravity.
- A high-g maneuver must suppress accelerometer correction without halting gyro integration.
- Short real vertical acceleration must remain visible under the 150 ms Kalman-response target.
- A missing IMU must preserve barometer-only operation and audio behavior after startup.

---

### Task 1: Create `ImuFusion` Core and Startup Calibration

**Files:**
- Create: `src/imus/ImuFusion.h`
- Create: `src/imus/ImuFusion.cpp`
- Modify: `test/host/run_host_checks.py`
- Create: `test/host/imu_fusion_checks.cpp.in`

**Interfaces:**
- Consumes: `ImuFusionConfig`, raw `(ax,ay,az)` g, `(gx,gy,gz)` rad/s, sample `dt`.
- Produces: `bool ready`, `pitchRad`, `rollRad`, corrected/normalized axes,
  measured gravity baseline, filtered `worldAccelMps2`.

- [ ] **Step 1: Write failing Mahony/startup tests**

Add literal checks for quaternion initialization at level orientation, flat
gyro-bias averaging over 2 seconds, motion rejection/restart, 45-degree static
gravity removal, and ±180-degree wrap continuity.

- [ ] **Step 2: Run the focused test and verify failure**

Run the host runner or the new standalone target.

Expected: FAIL because `ImuFusion` does not exist.

- [ ] **Step 3: Implement the minimal core**

Implement `ImuFusion::update(...)`, startup accumulation, axis inversion,
Mahony quaternion integration, gravity-baseline measurement, and public state
accessors. Use stable quaternion normalization and finite-input guards.

- [ ] **Step 4: Run focused tests and verify pass**

Expected: all startup, rotation, and gravity-removal cases pass.

### Task 2: Dynamic Kp and 15 Hz Acceleration LPF

**Files:**
- Modify: `src/imus/ImuFusion.h`
- Modify: `src/imus/ImuFusion.cpp`
- Test: `test/host/imu_fusion_checks.cpp.in`

**Interfaces:**
- Consumes: Task 1 calibrated gravity magnitude and quaternion.
- Produces: dynamic Kp, filtered `worldAccelMps2`, and finite diagnostics.

- [ ] **Step 1: Add failing maneuver and LPF tests**

Test that Kp reaches zero for >10% gravity-magnitude deviation, the static
45-degree result stays below 0.05 m/s², and the 15 Hz filter suppresses 60 Hz
noise while preserving lower-frequency acceleration.

- [ ] **Step 2: Run focused tests and verify failure**

Expected: FAIL on missing dynamic Kp/LPF behavior.

- [ ] **Step 3: Implement tapered Kp and one-pole LPF**

Set Kp to nominal within the trusted acceleration band, taper it before the
10% boundary, and set it to zero beyond the threshold. Use
`alpha = 1-exp(-2*pi*15*dt)`.

- [ ] **Step 4: Run focused tests and verify pass**

Expected: maneuver, noise, and static-tilt assertions pass.

### Task 3: Integrate `ImuFusion` into `VarioEstimator`

**Files:**
- Modify: `src/vario/vario_estimator.h`
- Modify: `src/vario/vario_estimator.cpp`
- Modify: `src/vario_task.cpp`
- Test: `test/host/firmware_checks.cpp.in`
- Test: `test/host/stability_checks.cpp.in`

**Interfaces:**
- Consumes: `ImuFusion` Task 2 outputs and existing barometer samples.
- Produces: `VarioEstimate` earth-Z acceleration, pitch/roll, fusion readiness,
  and audio-startup-ready state.

- [ ] **Step 1: Add failing integration tests**

Test that unready startup calibration produces no IMU acceleration or audio
validity, banked static input does not disable healthy IMU fusion, and real
vertical acceleration remains available.

- [ ] **Step 2: Run host checks and verify failure**

Expected: FAIL because `VarioEstimator` still uses `AttitudeFilter` directly.

- [ ] **Step 3: Replace estimator attitude input**

Instantiate `ImuFusion` in `VarioEstimator`, feed raw IMU samples from
`Imu::read`, use its filtered world-Z acceleration, and retain the current
3-state Kalman bias/altitude/velocity logic.

- [ ] **Step 4: Gate only audio during startup**

Add a separate startup-ready flag to the estimate and pass it to
`FlightSessionController`/`Buzzer`; do not hide healthy barometer telemetry or
flight state.

- [ ] **Step 5: Run host checks and verify pass**

Expected: new startup/bank tests pass; report the existing unrelated pairing
PIN failure by exact name if it remains.

### Task 4: Tune 3-State Kalman Response

**Files:**
- Modify: `src/tuning_defaults.h`
- Modify: `src/tunables.cpp` migration only if defaults change
- Test: `test/host/stability_checks.cpp.in`

**Interfaces:**
- Consumes: filtered acceleration from Task 3.
- Produces: validated process-noise values and <150 ms Kalman response.

- [ ] **Step 1: Add failing response/noise tests**

Drive a vertical step and static-bank gravity residual through the real
Kalman path. Assert filtered Kalman vario reaches 90% in <150 ms and quiet
bank output remains bounded.

- [ ] **Step 2: Measure current profile**

Run the tests against current `KF_ACCEL_VAR` and `KF_ACCEL_BIAS_VAR`.

Expected: capture current timing and identify the slow parameter.

- [ ] **Step 3: Tune the minimal process covariance**

Change only the value required by the measured response, retain the
accelerometer-bias state and robust barometer correction. Preserve custom
saved profiles through exact-match migration.

- [ ] **Step 4: Re-run host checks**

Expected: response/noise assertions pass without changing safety gates.

### Task 5: Axis Diagnostics and Production Verification

**Files:**
- Modify: `src/vario_task.cpp`
- Modify: `src/config.h` or `runtime_config.h`
- Modify: `src/docs/BLE_ANDROID.md`

- [ ] **Step 1: Add `DEBUG_AXIS` and sign configuration**

Expose `INVERT_AX/AY/AZ/GX/GY/GZ` and a disabled-by-default diagnostic flag.
Document the verified BMX160 current signs.

- [ ] **Step 2: Add 50 Hz non-blocking diagnostics**

Emit roll, pitch, corrected axes, quaternion gravity projection, LPF world-Z,
Kalman vario, and startup status through the existing sensor task/serial path.
Never call blocking `Serial.print` in the 100 Hz loop when Serial cannot accept it.

- [ ] **Step 3: Build and upload for physical capture**

Run `platformio run -e esp32-s3-devkitc-1 -t upload --upload-port COM5`.

- [ ] **Step 4: Verify flat and 45-degree cases on COM5**

Capture at 50 Hz, confirm stationary roll/pitch does not create sustained
World-Z/vario, and confirm real vertical motion produces prompt vario.

- [ ] **Step 5: Disable diagnostics and repeat upload**

Remove/disable production diagnostic output, rerun format/build checks, and
leave the clean firmware on COM5.
