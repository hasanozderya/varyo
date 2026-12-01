# Sensitive Vario Profile Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Increase vario sensitivity for the stable BMP388/BMX160 hardware while preserving custom settings and safety validation.

**Architecture:** Change the compile-time tuning defaults and add an exact-match NVS migration for the old factory fusion tuple. Extend the host checks to pin the profile, migration behavior, and synthetic response/noise behavior before upload.

**Tech Stack:** C++17 firmware, ESP32 NVS/Preferences, Python host-check runner, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-26-sensitive-vario-profile-design.md`

## Global Constraints

- Balanced profile exact values: output LPF 0.18 s, pressure LPF 0.05 s, alpha 0.97, accelerometer variance 3.5, bias variance 0.000001, barometer variance 0.12, adaptive factor 0.5.
- Preserve saved QNH and audio settings.
- Preserve valid non-factory fusion settings.
- Do not alter sensor readiness, saturation, flight-state, or calibration gates.

## Review Focus

- Old saved factory profile: migrate once without changing QNH/audio.
- Near-match custom profile: preserve it exactly.
- Step response: faster than 1.1 s, no overshoot.
- Quiet synthetic signal: bounded noise despite shorter filters.
- Weak 0.05 m/s lift: remain visible and nonzero.

---

### Task 1: Sensitive Profile and Persistence Migration

**Files:**
- Modify: `src/tuning_defaults.h`
- Modify: `src/tunables.cpp`
- Test: `test/host/stability_checks.cpp.in`

**Interfaces:**
- Consumes: `VarioTuning::*` compile-time defaults and valid saved `Saved`.
- Produces: current factory defaults and exact-match migration semantics.

- [ ] **Step 1: Write failing profile and migration assertions**

Add checks for exact approved constants, migration of an exact old profile with
preserved QNH/audio, and preservation of a one-field custom fusion profile.

- [ ] **Step 2: Run profile tests and verify failure**

Run: `python test/host/run_host_checks.py`

Expected: FAIL because the new constants or migration behavior are absent.

- [ ] **Step 3: Implement balanced constants and exact-match migration**

Update `VarioTuning` constants and migrate only the exact old fusion tuple
inside `TunablesStore::init()`, keeping QNH and audio fields.

- [ ] **Step 4: Verify profile and migration tests pass**

Run: `python test/host/run_host_checks.py`

Expected: Profile tests pass; any unrelated pre-existing failure is identified
by exact test name.

### Task 2: Response and Noise Bounds

**Files:**
- Modify: `test/host/firmware_checks.cpp.in`
- Modify: `test/host/stability_checks.cpp.in`
- Modify only if required: `src/sensor_fusion.cpp`

**Interfaces:**
- Consumes: approved defaults and production `VarioOutputFilter` /
  `AltitudeKalman`.
- Produces: bounded measured response characteristics; production changes only
  if the approved profile cannot meet them.

- [ ] **Step 1: Write failing synthetic sensitivity assertions**

Add checks that 0.05 m/s remains visible, a 4 m/s step reaches 90% in at most
0.65 s without overshoot, and quiet RMS remains below 0.15 m/s.

- [ ] **Step 2: Run checks and verify expected failure**

Run: `python test/host/run_host_checks.py`

Expected: FAIL on the old 0.40 s output response threshold.

- [ ] **Step 3: Implement the minimum required filter behavior**

Use the balanced time constants and existing production filter/robust Kalman
logic; do not bypass safeguards.

- [ ] **Step 4: Run the complete host checks**

Run: `python test/host/run_host_checks.py`

Expected: New response/noise checks pass; report any unrelated baseline
failure by name.

### Task 3: Production Build and Device Verification

**Files:**
- Build: `platformio.ini` / existing ESP32-S3 environment
- Upload: COM5

- [ ] **Step 1: Build and upload production firmware**

Run: `platformio run -e esp32-s3-devkitc-1 -t upload --upload-port COM5`

Expected: exit 0 with flash hash verified.

- [ ] **Step 2: Verify device boot**

Run the existing Python serial capture for COM5.

Expected: ESP32-S3 reset reaches the firmware log without a reboot loop.

- [ ] **Step 3: Review focused diff and run whitespace validation**

Run `git diff --check` on changed tuning, migration, and test files.

Expected: exit 0, excluding unrelated dirty work.
