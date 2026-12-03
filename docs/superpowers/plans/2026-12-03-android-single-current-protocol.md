# Android Single Current-Protocol Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Keep one Android application targeting Vario firmware 2.3.x and remove old-firmware settings/status fallbacks plus fixed filter settings.

**Architecture:** Integrate with the user's existing uncommitted Android changes; do not revert unrelated work. Simplify the Android settings and device-health models to the current firmware schema, reject older firmware explicitly at connection, and update the protocol documentation without changing firmware code.

**Tech Stack:** Flutter/Dart, Flutter Blue Plus, existing Flutter tests, firmware BLE JSON and binary health protocol.

**Spec:** `docs/superpowers/specs/2026-12-03-android-single-current-protocol-design.md`

## Global Constraints

- Keep the single Flutter application at `C:\Users\ozder\StudioProjects\vario_ble`.
- Target current firmware protocol version 2.3.x (current firmware: 2.3.0).
- Remove old-firmware gates/fallbacks from device settings and status handling.
- Fixed filter values are `alpha`, `kfA`, `kfAB`, `kfBaro`, `kAdapt`, `deadband`, `climbMax`, and `sinkAlarm`.
- Keep current runtime settings, BLE security and user data intact.
- Preserve unrelated dirty worktree edits and integrate only changes required by this design.

## Review Focus

- A 2.2 or earlier health version must not finish connecting; test a 2.2 packet and require a clear unsupported-firmware error.
- Current 2.3 health flags must not expose the removed settings-storage status; test bit 4 as reserved.
- Fixed filter values must not appear in UI or outgoing writes, while runtime settings remain; test `toJson()` and dialog save.
- Current firmware requires authenticated commands; test that a device without the secure-command flag is rejected.
- A current device missing required current-protocol characteristics must fail explicitly, not connect with degraded behavior; test missing health/GPS/Remote ID channels.

---

### Task 1: Simplify Android device settings to current schema

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\models\vario_settings.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\ui\widgets\settings_dialog.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\settings_validation_test.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\device_protocol_test.dart`

**Interfaces:**
- `VarioSettings.fromJson(Map<String, dynamic>)` reads current firmware settings.
- `VarioSettings.toJson()` emits only current runtime-writable settings.
- The settings dialog edits current runtime settings only.

- [ ] **Step 1: Pin strict current payload and UI behavior in tests**

In the settings validation tests, assert that `setSettings` includes `qnh`, `imuEnabled`, tones, and all current audio fields, and excludes the eight fixed fields listed in Global Constraints. Keep UI absence assertions for fixed filter/audio fields. Replace tests asserting old-firmware defaulting/locking with a test that an incomplete legacy settings payload throws `FormatException`, plus a current-schema round-trip test.

- [ ] **Step 2: Run focused tests and verify the current dirty implementation fails**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/settings_validation_test.dart test/device_protocol_test.dart`

Expected: the legacy-payload test fails because the current model still fills missing fields with legacy defaults.

- [ ] **Step 3: Remove fixed and legacy-capability fields from settings model and dialog**

Remove `alpha`, `kfA`, `kfAB`, `kfBaro`, `kAdapt`, `deadband`, `climbMax`, and `sinkAlarm` from Android settings state and payload generation. Remove `imuEnabledSupported`, audio `advanced`, and `altitudeAlertSupported` capability gates; current 2.3.x settings contain the supported runtime fields. Update dialog validation/save to use only current fields. Require the current settings keys in `fromJson` rather than defaulting a legacy payload into an editable model.

- [ ] **Step 4: Run focused settings tests**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/settings_validation_test.dart test/device_protocol_test.dart`

Expected: tests pass; outgoing command excludes fixed keys and retains all current runtime settings.

### Task 2: Require current firmware health and BLE protocol

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\models\device_health.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\ble\vario_ble_controller.dart`
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\lib\ui\remote_id_page.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\device_output_health_test.dart`
- Test: `C:\Users\ozder\StudioProjects\vario_ble\test\ble_auto_connect_test.dart`

**Interfaces:**
- Device health accepts firmware 2.3.x and later; older major/minor versions are unsupported.
- The controller rejects missing current-protocol health, GPS, or Remote ID characteristics and devices without secure commands.
- Current health decoding does not expose a settings-storage field or old-version capability getters.

- [ ] **Step 1: Add failing tests for the current-only firmware contract**

Test that firmware 2.2 is rejected, firmware 2.3 is accepted, health bit 4 does not report storage state, and missing required characteristics or secure-command capability fail the connection with an actionable error.

- [ ] **Step 2: Run focused health and connection tests**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/device_output_health_test.dart test/ble_auto_connect_test.dart`

Expected: tests fail because current code tolerates older firmware and optional current-protocol channels.

- [ ] **Step 3: Enforce current 2.3.x protocol in the connection flow**

Remove `supportsOutputDiagnostics`/`supportsRemoteId` version fallbacks and the legacy branch in settings/UI. Validate the health packet version before completing connection; require current health/GPS/Remote ID characteristics and authenticated commands. Keep Android GATT-cache refresh recovery, which is not an old-firmware support path. Remove the obsolete settings-storage status field and old-firmware-specific Remote ID fallback message.

- [ ] **Step 4: Run focused health and connection tests**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && flutter test test/device_output_health_test.dart test/ble_auto_connect_test.dart`

Expected: current firmware connects and reports current health; older/missing-feature devices fail clearly.

### Task 3: Align protocol documentation and run complete verification

**Files:**
- Modify: `C:\Users\ozder\StudioProjects\vario_ble\PROTOCOL.md`
- Modify: `C:\Users\ozder\Documents\PlatformIO\Projects\varyo\src\docs\BLE_ANDROID.md`

**Interfaces:**
- Documentation describes one Android protocol target at firmware 2.3.x.
- Document current health flags and settings fields; do not describe the removed settings-storage status or older-firmware fallback behavior.

- [ ] **Step 1: Update both protocol documents**

Document 2.3.x as the supported Android target, the current BLE characteristics and security requirements, current settings payload fields, and health byte bit 4 as reserved (not settings storage health). Remove statements that imply old firmware remains supported.

- [ ] **Step 2: Format and run full Android verification**

Run: `cd C:\Users\ozder\StudioProjects\vario_ble && dart format lib/models/vario_settings.dart lib/models/device_health.dart lib/ble/vario_ble_controller.dart lib/ui/widgets/settings_dialog.dart lib/ui/remote_id_page.dart test/settings_validation_test.dart test/device_protocol_test.dart test/device_output_health_test.dart test/ble_auto_connect_test.dart && flutter analyze && flutter test`

Expected: formatting, analysis, and all Flutter tests pass.

- [ ] **Step 3: Verify no old-firmware gates remain in device settings/status**

Search `lib/models/vario_settings.dart`, `lib/models/device_health.dart`, `lib/ui/widgets/settings_dialog.dart`, `lib/ui/remote_id_page.dart`, and the BLE connection flow for old-firmware/version support gates and fixed setting keys. Expected: no settings/status fallback for firmware below 2.3.x; fixed keys remain only in tests asserting their absence or as ignored input names.
