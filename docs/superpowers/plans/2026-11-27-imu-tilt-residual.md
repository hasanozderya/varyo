# IMU Tilt Residual Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans. Steps use checkbox syntax.

**Goal:** Keep IMU fusion active during constant flight bank while removing measured tilt-induced gravity residual at its source.

**Architecture:** Revert the static-tilt cutoff, capture raw acceleration and AHRS gravity projection, then apply the smallest calibrated correction proven by a host test and physical serial measurement.

**Tech Stack:** C++17, ESP32, BMX160/BMI160, AHRS/Kalman host checks, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-27-imu-tilt-residual-design.md`

## Global Constraints

- Low gyro rate never proves ground or disables flight IMU.
- Preserve real upward/downward acceleration.
- Temporary diagnostics must be removed before final upload.

## Review Focus

- Static bank in flight must not stop fusion.
- Correct gravity removal must work at zero, ±30°, and ±45°.
- Barometric reference remains authoritative for slow drift.

---

### Task 1: Revert Flight-Unsafe Static Tilt Gate

- [ ] **Step 1:** Add a failing test that static tilt does not disable calibrated IMU acceleration.
- [ ] **Step 2:** Run host checks and observe the failure.
- [ ] **Step 3:** Remove static tilt detection fields and the extra suppression argument.
- [ ] **Step 4:** Run host checks and verify all relevant checks pass.

### Task 2: Capture Physical Residual

- [ ] **Step 1:** Add temporary raw-axis/pitch/roll/residual diagnostics.
- [ ] **Step 2:** Upload to COM5.
- [ ] **Step 3:** Capture flat and 45-degree stationary samples.
- [ ] **Step 4:** Identify which axis/vector mismatch causes the residual.

### Task 3: Correct and Verify

- [ ] **Step 1:** Add a failing static-tilt residual test with measured coefficients.
- [ ] **Step 2:** Implement the minimal correction.
- [ ] **Step 3:** Run host tests and physical capture.
- [ ] **Step 4:** Remove diagnostics and upload clean firmware.
