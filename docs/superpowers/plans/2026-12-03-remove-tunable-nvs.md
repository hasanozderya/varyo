# Remove Vario Tunables NVS Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make Vario tuning and IMU-fusion toggle RAM-only while leaving IMU and Remote ID persistence untouched.

**Architecture:** Replace `TunablesStore` persistence, migration, readback, and mutex-backed NVS writes with validated RAM publication. Update BLE and host tests so they assert live-only behavior and no tuning storage state.

**Tech Stack:** C++ / Arduino ESP32 / existing host C++ test harness

**Spec:** `docs/superpowers/specs/2026-12-03-remove-tunable-nvs-design.md`

## Global Constraints

- Keep fixed tuning values sourced from `tuning_defaults.h`.
- Preserve runtime validation and fixed-tuning rejection behavior.
- Do not modify IMU calibration or Remote ID store code.
- Existing NVS keys may remain physically present but must not be read or written by tuning code.

## Review Focus

- Valid tuning write updates live values and IMU-fusion state; no flash dependency is involved.
- Invalid or fixed tuning rejection leaves live values unchanged.
- `init()` ignores fake/present tuning NVS data and restores all defaults.
- Reinitialization resets runtime tuning and QNH changes; it does not survive a reset.
- No tuning-specific BLE/NVS status remains in the public API or health payload.

---

### Task 1: Update host tests for RAM-only tunables

**Files:**
- Modify: `test/host/command_checks.cpp.in`
- Modify: `test/host/firmware_checks.cpp.in`
- Modify: `test/host/stability_checks.cpp.in`
- Modify: `test/host/firmware_checks.cpp.in`

- [ ] **Step 1: Add a failing test that seeds tuning NVS keys and expects defaults after `TunablesStore::init()`**

In `runFixedTuningChecks()`, replace migration/recovery assertions with:
- seed `"settings"` and `"f_imuOn"` with custom values;
- call `TunablesStore::init()`;
- assert QNH is `1013.25`, fixed tuning remains compile-time values, audio volume is `100`,
  and `imuFusionEnabled()` is `true`;
- assert `fakeNvs["unrelated"]` remains unchanged.

- [ ] **Step 2: Replace storage-failure write tests with live RAM publication tests**

In command and firmware host checks:
- remove `failStorage`, readback-failure, NVS-corruption, and persistence-survival assertions
  from tuning behavior;
- assert valid `write()` publishes immediately and invalid/fixed writes do not change live
  values;
- assert `init()` resets a previously changed QNH/tones/volume to their defaults.

- [ ] **Step 3: Run the host test target and verify it fails before implementation**

Run: `pio run -e native`
Expected: FAIL because tests still call tuning storage APIs or production code still reads NVS.

### Task 2: Remove tunables NVS implementation

**Files:**
- Modify: `src/tunables.cpp`
- Modify: `src/tunables.h`

**Interfaces:**
- Consumes: existing `FusionParams`, `AudioParams`, `Tunables`, and validation helpers.
- Produces: `TunablesStore::init()`, `read()`, `imuFusionEnabled()`,
  `setImuFusionEnabled()`, `write()`.
- Remove: `storageReady()` and `strongSinkDisabledOnLoad()`.

- [ ] **Step 1: Remove `Preferences.h`, persistence structs, checksum/migration helpers, and NVS globals**

Rewrite `src/tunables.cpp` so it contains only validation helpers and process-local
spinlock-protected tunables state.

- [ ] **Step 2: Seed compile-time defaults in `TunablesStore::init()`**

Set fusion QNH to `1013.25f`, audio values to `VarioTuning`/`AudioTuning` defaults,
and IMU fusion to `true`.

- [ ] **Step 3: Make `write()` validate and publish atomically**

`write(settings)` and `write(settings, imuEnabled)` must return `true` only for valid
fixed-tuning-compatible values, publish live settings, and set live IMU-fusion state.

- [ ] **Step 4: Remove storage-only declarations**

Remove `storageReady()` and `strongSinkDisabledOnLoad()` from `src/tunables.h`.

### Task 3: Remove tuning storage status from firmware surfaces

**Files:**
- Modify: `src/ble_commands.cpp`
- Modify: `src/ble_protocol.cpp`
- Modify: `src/main.cpp`
- Modify: `src/ble_commands.h` if its NVS comment is tuning-specific

- [ ] **Step 1: Remove tuning storage status output**

Remove `settingsStorageOk` from BLE status output and remove the tuning storage bit
from `BleProtocol::encodeHealth()`.

- [ ] **Step 2: Remove tuning load diagnostics**

Remove `strongSinkDisabledOnLoad()` startup handling from `main.cpp`.

- [ ] **Step 3: Update comments**

Keep only comments that describe actual behavior; remove tuning/NVS references that
no longer exist.

### Task 4: Verify and review

- [ ] **Step 1: Run host tests**

Run: `pio run -e native`
Expected: PASS.

- [ ] **Step 2: Search tuning code for persistence calls**

Run: `rg "Preferences|prefs\.|putBytes|getBytes|storageReady|strongSinkDisabledOnLoad" src/tunables.* src/ble_commands.cpp src/ble_protocol.cpp src/main.cpp`
Expected: no tuning-related matches.

- [ ] **Step 3: Run firmware build**

Run: `pio run`
Expected: build succeeds.
