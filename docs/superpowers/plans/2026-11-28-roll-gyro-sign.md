# Roll Gyroscope Sign Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Enable the existing GX inversion by default so the roll gyro sign is reversed.

**Architecture:** Keep axis correction in `ImuFusion::correctAxes()` and change only the default `INVERT_GX` macro. Pin the default and unaffected axes in the existing host fusion checks.

**Tech Stack:** C++17 firmware, existing Windows host-check runner, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-28-roll-gyro-sign-design.md`

## Global Constraints

- Change only the `INVERT_GX` default; do not alter accelerometer axes, other gyro axes, or the fusion algorithm.
- Keep the macro overrideable with the existing `#ifndef` pattern.
- Do not flash the device.

## Review Focus

- Default `ImuFusionConfig` must negate GX: assert the corrected `gxRadS` is `-0.1f`.
- Default accelerometer signs must remain unchanged: assert AX/AY/AZ retain their inputs.
- Gyro Y and Z signs must remain unchanged by the GX default: assert corrected GY/GZ retain their inputs.
- Existing explicit axis inversion must continue working: retain the configured AX and GY inversion assertions.
- Startup bias calibration must use corrected gyro signs: assert the GX residual bias is `-0.02f` for a `+0.02f` input with default inversion.
- The production firmware target must still compile: run the PlatformIO build.

---

### Task 1: Enable default roll gyro inversion

**Files:**
- Modify: `src/imus/ImuFusion.h`
- Modify: `src/docs/BLE_ANDROID.md`
- Test: `test/host/imu_fusion_checks.cpp.in`

**Interfaces:**
- Consumes: `ImuFusionConfig` defaults and `ImuFusion::correctAxes(...)`.
- Produces: `INVERT_GX` defaults to `1`, unless overridden at build time.

- [x] **Step 1: Add failing default-axis assertions**

Add a check using `ImuFusion{}` and assert that `correctAxes(0.5f, 0.25f, -0.75f, 0.1f, 0.2f, 0.3f)` returns the original acceleration values, GX `-0.1f`, and the original GY/GZ values. Update the existing explicit AX/GY inversion assertion to expect GX `-0.1f` while preserving its explicit AX/GY expectations.

- [x] **Step 2: Run the host checks and confirm the regression**

Run: `python test\host\run_host_checks.py`
Expected: the IMU fusion check fails because default GX is currently not inverted.

- [x] **Step 3: Enable the `INVERT_GX` default**

In `src/imus/ImuFusion.h`, change only the fallback definition from `#define INVERT_GX 0` to `#define INVERT_GX 1`; preserve the `#ifndef` guard. Update the startup bias assertion to expect GX `-0.02f` because calibration accumulates the now-inverted GX stream. In `src/docs/BLE_ANDROID.md`, document the default inversion and the `-DINVERT_GX=0` build override.

- [x] **Step 4: Verify the focused host check and firmware build**

Run: `powershell.exe -NoProfile -File .superpowers\sdd\2026-11-28-roll-gyro-sign\run-imu-fusion-check.ps1`
Expected: `PASS: ImuFusion startup, quaternion, tilt, high-g and axis checks`.

The full host runner has also been run. It reaches the passing IMU fusion check and then fails on the unrelated existing `configured sink threshold starts sound` assertion; do not modify sink/audio behavior for this task.

Run: `pio run -e esp32-s3-devkitc-1`
Expected: the firmware build succeeds without flashing.
