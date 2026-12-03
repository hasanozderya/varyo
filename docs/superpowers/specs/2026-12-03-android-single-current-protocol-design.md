# Android Single Current-Protocol Design

## Intent and why

Maintain one Android application source targeting the current Vario firmware
protocol, rather than carrying UI/model branches for older firmware versions.
This also removes fixed filter values from Android settings because those values
are compile-time firmware defaults, not user-editable persistent settings.

## Goals

- Keep the single Flutter application at `C:\Users\ozder\StudioProjects\vario_ble`.
- Target the current firmware protocol, version 2.3.x (current firmware: 2.3.0).
- Remove old-firmware compatibility branches from device settings and status
  capability handling.
- Remove compile-time fixed filter values from Android settings state, UI and
  outgoing `setSettings` payloads.
- Keep current runtime settings, BLE security and user data intact.
- Explicitly report/reject a connected device older than the supported firmware
  instead of silently degrading features.

## Non-goals

- Do not delete the single Android application or create/recreate app variants.
- Do not remove backward compatibility for stored flight records, OpenAIP data,
  or third-party Remote ID packets.
- Do not change firmware tuning/NVS behavior in this Android change.
- Do not remove Android BLE cache-refresh recovery needed after firmware updates.

## Constraints

- Current firmware is `2.3.0`; its device-health byte no longer uses bit 4 for
  NVS settings-storage health.
- Fixed filter values are `alpha`, `kfA`, `kfAB`, `kfBaro`, `kAdapt`, `deadband`,
  `climbMax`, and `sinkAlarm`.
- Keep current runtime fields such as QNH, IMU enable, tones, strong-sink,
  hysteresis, volume, beep periods, weak-lift and altitude alert.
- Preserve unrelated dirty worktree edits and integrate only changes required by
  this design.

## Approaches considered

1. Keep one app while retaining old-firmware capability detection and fallback
   settings behavior. Rejected because it continues to support multiple firmware
   generations in the same Android program.
2. Keep one app and target current firmware 2.3.x only. Selected by the user:
   remove old-firmware gates/fallbacks, require the current protocol on
   connection, and retain the current runtime controls only.

## Selected design

Remove `imuEnabledSupported`, audio `advanced`/`altitudeAlertSupported` gates,
and old-firmware health-version fallbacks from Android settings/status models.
Treat current settings and health fields as the supported schema; reject older
firmware clearly at connection rather than trying to disable individual
features. Remove obsolete settings-storage status decoding and its tests because
firmware 2.3.0 no longer publishes that bit. Keep normal input validation and
defensive error reporting.

Update the Flutter tests and protocol documentation to prove fixed fields are
absent from UI and BLE writes, current settings round-trip, and unsupported
older firmware is not accepted. Do not edit unrelated files from either dirty
worktree.
