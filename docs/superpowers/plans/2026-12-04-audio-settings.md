# Android Audio Settings Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the firmware and Android audio settings editor with the pilot-facing controls and persist the full configuration in ESP32 NVS.

**Architecture:** Extend `AudioParams` and the BLE JSON contract, persist the structure in `TunablesStore`, apply pitch/profile/curve behavior in `Buzzer`, and rebuild the Android audio tab around the same fields. Existing fixed fusion controls remain hidden.

**Tech Stack:** C++17/ESP-IDF Arduino, ESP32 Preferences NVS, BLE cJSON, Flutter/Dart.

**Spec:** `docs/superpowers/specs/2026-12-04-audio-settings-design.md`

## Global Constraints

- MAX98357A output remains 16 kHz mono I2S.
- `MASTER_GAIN` remains `0.55f`.
- Volume 0–100 is integer and 0 mutes tones and clips.
- Sink alarm disabled means no normal sink tone and no sink alarm.
- Pitch profile and response curve are user-persistent settings.

## Review Focus

- Muted mode: tests must confirm no tone, clip, alarm, or notification escapes volume zero.
- Sink disabled: tests must confirm neither normal nor strong sink behavior produces sound.
- Invalid audio values: tests must confirm BLE/NVS validation rejects invalid combinations.
- Restart persistence: tests must confirm valid NVS values load and corrupt/missing values fall back to defaults.
- Curve boundary: tests must confirm 0.14 m/s deadband and 5 m/s climb remain predictable for both linear and logarithmic curves.

---

### Task 1: Firmware audio model and NVS

**Files:**
- Modify: `src/tunables.h`
- Modify: `src/tunables.cpp`
- Modify: `src/tuning_defaults.h`
- Modify: `src/ble_commands.cpp`
- Modify: `test/host/tunables_ram_checks.cpp.in`
- Modify: `test/host/firmware_checks.cpp.in`

**Interfaces:**
- Produces fields `enabled`, `volume`, `deadband`, `sinkAlarmEnabled`, `sinkAlarm`, `pitchProfile`, `curveType`, and `periodMin` in `AudioParams` and BLE JSON.
- Produces `TunablesStore::validAudio()` validation and verified NVS load/write behavior.

- [ ] **Step 1: Add failing firmware tests for defaults, ranges, disabled sink, persistence, and corrupt-record fallback.**

In `test/host/tunables_ram_checks.cpp.in`, assert defaults are `enabled=true`, volume `55`, deadband `0.14`, sink alarm enabled `true`, sink alarm `-2.20`, pitch `balanced`, curve `logarithmic`, period minimum `130`, and period maximum `700`.
Assert out-of-range deadband, sink threshold, volume, pitch profile, curve type, and period minimum fail validation.

- [ ] **Step 2: Run the smallest host check and verify it fails before implementation.**

Run: `.venv\Scripts\python.exe test\host\run_host_checks.py --stop-after-imu`
Expected: The new persistence/model assertions fail because fields do not exist.

- [ ] **Step 3: Add the pilot-facing fields and enums to `AudioParams` and compile-time defaults.**

Use enum values `PitchProfile::Bass/Balanced/Treble` and `ResponseCurve::Linear/Logarithmic`. Store BLE names as `bass`, `balanced`, `treble`, `linear`, and `logarithmic`.

- [ ] **Step 4: Replace the fixed-audio tuning lock with validation of only adjustable fusion values.**

Keep fusion fixed-value checks for alpha/KF values and remove `climbDeadbandMps`, `climbMaxMps`, and `sinkAlarmMps` from `fixedTuning()`.

- [ ] **Step 5: Persist and verify the complete `AudioParams` record in the `vario` NVS namespace.**

Add one record key, load it in `TunablesStore::init()`, verify size and values, and use write/read verification in `TunablesStore::write()`. Preserve existing QNH behavior.

- [ ] **Step 6: Add exact BLE fields and update allowed/patch functions.**

`getSettings` must expose the fields listed in the interface. `setSettings` must accept only those pilot fields plus legacy compatibility fields marked as deprecated. Invalid enum strings and repeated keys remain rejected.

- [ ] **Step 7: Run host tests and ESP32 build.**

Run: `.venv\Scripts\python.exe test\host\run_host_checks.py`
Then: `platformio run -e esp32-s3-devkitc-1`
Expected: PASS or only explicitly documented unrelated baseline failures.

### Task 2: Firmware synthesis behavior

**Files:**
- Modify: `src/buzzer.cpp`
- Modify: `src/buzzer.h`
- Modify: `src/audio_pcm.cpp`
- Modify: `src/audio_pcm.h`
- Modify: `test/host/firmware_checks.cpp.in`
- Modify: `test/host/audio_pcm_checks.cpp`

**Interfaces:**
- Consumes `AudioParams.enabled`, pitch profile, curve type, sink enablement, deadband, and period minimum.
- Uses existing 16 kHz mono PCM and 12 ms fade.

- [ ] **Step 1: Add failing behavior tests for mute, sink disabled, pitch profile ranges, logarithmic/linear curves, and period minimum.**

Assert mute at volume zero produces zero samples. Assert sink disabled produces no sink state. Assert balanced profile maps to 480–1650 Hz and bass/treble use the design ranges. Assert period minimum 130 ms remains 130 ms at 5 m/s and does not fall below 100 ms.

- [ ] **Step 2: Run isolated audio checks and verify failure.**

Run: the VS compiler command for `test/host/audio_pcm_checks.cpp`
Expected: At least one profile/curve/mute assertion fails.

- [ ] **Step 3: Implement `enabled` as the highest-priority mute and zero every device tone and clip.**

`Buzzer::update()` must call zero-volume tone behavior and stop pending clips when disabled.

- [ ] **Step 4: Implement pitch profile mapping and linear/logarithmic climb curves.**

Use one profile-specific min/max pair. For logarithmic, normalize with `log1p(k*t)/log1p(k)`-style behavior bounded in [0,1]; choose a stable fixed curve coefficient locally and test literal boundary behavior.

- [ ] **Step 5: Implement sink disablement and period minimum.**

When disabled, skip sink and strong-sink branches. When enabled, keep normal sink continuous and strong sink at a fixed safety level. Set the climb period maximum to 700 ms and minimum to `p.periodMinMs`, clamped to 100–250.

- [ ] **Step 6: Re-run isolated audio tests and ESP32 build.**

Expected: all new audio tests pass and firmware compiles.

### Task 3: Android settings model and BLE contract

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\models\vario_settings.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\test\device_protocol_test.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\test\settings_validation_test.dart`

**Interfaces:**
- Produces `VarioAudioSettings.enabled`, `volume`, `deadband`, `sinkAlarmEnabled`, `sinkAlarm`, `pitchProfile`, `curveType`, `periodMin`.
- Produces JSON containing only the new pilot-facing fields plus QNH/IMU fusion fields.

- [ ] **Step 1: Add failing Dart model tests for parsing and serialization of the new fields.**

Expect the old fields `toneMin`, `toneMax`, `sinkTone`, `strongSink`, `hysteresis`, `weakLift`, `altitudeAlert`, `altitudeLimit`, and `altitudeMargin` to be excluded from a save payload.

- [ ] **Step 2: Run the focused Flutter tests and verify they fail.**

Run: `flutter test test/device_protocol_test.dart test/settings_validation_test.dart`
Expected: missing fields or old payload assertions fail.

- [ ] **Step 3: Update `VarioAudioSettings` parsing and `toJson()` with the new fields.**

Use strings for pitch profile and curve type. Preserve backward parsing of missing enum fields with balanced/logarithmic defaults.

- [ ] **Step 4: Update payload tests and run them.**

Expected: BLE payload remains below 512 bytes and contains only the approved audio fields.

### Task 4: Android audio UI

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\ui\widgets\settings_dialog.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\test\settings_validation_test.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\test\widget_test.dart`

**Interfaces:**
- Replaces the audio tab content with one enabled switch and the seven requested controls.
- Saves atomically through `onSaveSettings`.

- [ ] **Step 1: Add failing widget tests for the exact controls and removed controls.**

Find/supply keys: `audio-enabled-switch`, `audio-volume-slider`, `audio-deadband-slider`, `audio-sinkEnabled-switch`, `audio-sinkAlarm-slider`, `audio-pitchProfile-choice`, `audio-curveType-choice`, `audio-periodMin-slider`.
Assert old keys `audio-toneMin-slider`, `audio-toneMax-slider`, `audio-sinkTone-slider`, `audio-strongSink-slider`, `audio-hysteresis-slider`, `audio-altitudeAlert-switch`, and `audio-weakLift-switch` are absent.

- [ ] **Step 2: Run widget tests and verify they fail.**

Run: `flutter test test/settings_validation_test.dart`
Expected: old controls are found and new controls are missing.

- [ ] **Step 3: Implement the exact simplified audio UI.**

Use a SwitchListTile for enabled, a 0–100 volume slider, deadband 0.10–0.50, a sink switch with 1.00–4.00 magnitude mapped to -1.00–-4.00, three pitch profile segmented/choice buttons, two response curve choice buttons, and period minimum 100–250 ms.

- [ ] **Step 4: Add save validation and range bounds.**

Disabled sink hides and excludes the sink threshold from the invalid range check. Sink enabled requires -4.00 ≤ sinkAlarm ≤ -1.00.

- [ ] **Step 5: Run focused and full Flutter tests.**

Run: `flutter test`
Expected: full app test suite passes.
