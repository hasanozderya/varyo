# Disable Accelerometer Fusion Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let the user persistently disable accelerometer use from the Flutter app while retaining IMU diagnostics and barometer-only variometer operation.

**Architecture:** Store one independent firmware NVS boolean so existing serialized `Tunables` layouts remain compatible. Expose it as `fusion.imuEnabled` through BLE settings, gate only IMU acceleration/fusion in `VarioEstimator`, and add a backward-compatible Flutter model/switch.

**Tech Stack:** ESP32 Arduino C++17, existing cJSON BLE commands, Flutter/Dart, host C++ checks, Flutter tests, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-28-disable-accelerometer-fusion-design.md`

## Global Constraints

- The physical IMU remains readable for health, orientation and diagnostics.
- Disabled mode is barometer-only; barometer output and audio remain available.
- `fusion.imuEnabled` defaults to `true` for old firmware responses and fresh NVS.
- The existing `settings`/`settings_v3`/`settings_v2` binary layouts do not change.
- A runtime mode change must reset stale IMU fusion state.
- The setting is persisted in firmware, not only in Flutter shared preferences.

## Review Focus

- Old BLE responses lacking `imuEnabled` must remain enabled in the application.
- A failed NVS write must not publish a different in-memory mode.
- Turning the mode off mid-flight must not retain stale Kalman velocity.
- Turning it back on must require the existing fresh-start settling path.
- IMU health and pitch/roll remain available while fusion is disabled.

---

### Task 1: Firmware Persistence and BLE Protocol

**Files:**
- Modify: `src/tunables.h`
- Modify: `src/tunables.cpp`
- Modify: `src/ble_commands.cpp`
- Test: `test/host/stability_checks.cpp.in`
- Test: `test/host/command_checks.cpp.in`

**Interfaces:**
- Consumes: no prior task.
- Produces: `TunablesStore::imuFusionEnabled()`, `TunablesStore::setImuFusionEnabled(bool)`, and BLE `fusion.imuEnabled`.

- [ ] **Step 1: Add failing firmware settings tests**

Assert fresh/default state is enabled, set/write/read round-trips false, a failed
storage write preserves the previous value, `getSettings` emits the boolean,
and `setSettings` accepts only JSON booleans.

- [ ] **Step 2: Run host checks to verify RED**

Run: `python test/host/run_host_checks.py`

Expected: compile/test failure for the missing store API or `imuEnabled`.

- [ ] **Step 3: Implement independent NVS flag**

Store `f_imuOn` independently from the binary `Saved` record. Default to true,
read it after opening Preferences, and publish in-memory state only after a
successful write.

- [ ] **Step 4: Wire the BLE settings field**

Add `fusion.imuEnabled` to `getSettings`, accepted keys and `patchBool` in
`setSettings`, preserving the boolean when only other settings are patched.

- [ ] **Step 5: Run host checks**

Expected: all new protocol/persistence assertions pass; report unrelated
baseline failures by exact name.

### Task 2: Barometer-only Estimator Mode

**Files:**
- Modify: `src/vario/vario_estimator.h`
- Modify: `src/vario/vario_estimator.cpp`
- Test: `test/host/firmware_checks.cpp.in`
- Test: `test/host/stability_checks.cpp.in`

**Interfaces:**
- Consumes: Task 1 store API and current `VarioEstimate`.
- Produces: disabled fusion readiness and barometer-only continuity.

- [ ] **Step 1: Add failing mode-gating tests**

Assert `canUseImuAcceleration(...) == false` and `canUseImuFusion(...) == false`
when the explicit enable flag is false, while barometer readiness remains valid.

- [ ] **Step 2: Run host checks to verify RED**

Run: `python test/host/run_host_checks.py`

Expected: compile/test failure because no enable parameter exists.

- [ ] **Step 3: Gate and reset estimator state**

Track the previous `imuFusionEnabled` value in `VarioEstimator`. On a change,
clear IMU settling/fusion activation and reset the output filter/Kalman as
appropriate. Continue reading IMU samples, but do not use their acceleration
or activate fusion while disabled.

- [ ] **Step 4: Verify host checks and firmware build**

Run host checks, then `platformio run -e esp32-s3-devkitc-1`.

Expected: mode tests pass and firmware links.

### Task 3: Flutter Switch and Serialization

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\models\vario_settings.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\ui\widgets\settings_dialog.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\settings_validation_test.dart`

**Interfaces:**
- Consumes: firmware `fusion.imuEnabled` from Task 1.
- Produces: editable, backward-compatible `VarioFusionSettings.imuEnabled`.

- [ ] **Step 1: Add failing Flutter model/widget tests**

Assert a response without the key parses as enabled, a response with false
parses as disabled, and toggling then saving sends `imuEnabled=false`.

- [ ] **Step 2: Run focused Flutter tests to verify RED**

Run: `flutter test test/settings_validation_test.dart`

Expected: compile/assertion failure because the model and switch do not exist.

- [ ] **Step 3: Add model serialization**

Add `final bool imuEnabled` with default true in constructor, factory and
`toJson`.

- [ ] **Step 4: Add settings switch**

Add “İvmeölçeri kullan” to the sensor-filter page with a barometer-only
explanation and preserve it when saving all settings.

- [ ] **Step 5: Run Flutter and firmware verification**

Run focused Flutter test, full `flutter test`, `flutter build apk`, firmware host
checks, and PlatformIO upload to COM5.

Expected: focused/full Flutter tests pass, APK builds, firmware builds/uploads;
report only unrelated existing failures.
