# Disable Accelerometer Fusion Design

## Intent

Add an application switch that lets the user disable accelerometer use in
the variometer estimator without physically stopping the IMU.

## Approved Behavior

- The setting is named `fusion.imuEnabled` in the BLE settings protocol.
- It defaults to `true`.
- It is persisted independently in firmware NVS so the existing binary
  `settings` record layouts do not change and older installations migrate
  safely.
- When `true`, the current Mahony/IMU/3-state Kalman pipeline is unchanged.
- When `false`, `VarioEstimator` still reads IMU data for health, attitude,
  startup diagnostics and technical status, but supplies zero acceleration
  to the variometer Kalman and does not activate IMU/barometer fusion.
- Barometer-only variometer output, altitude, flight detection and audio stay
  operational.
- Changing the switch resets/rebases estimator state cleanly so a prior IMU
  velocity or acceleration residual is not carried into the new mode.
- The application shows the switch in the sensor-filter settings page and
  explains that disabling it selects barometer-only operation; it does not
  power off the IMU.

## Firmware Surfaces

- `TunablesStore`: read/write a dedicated persistent IMU-fusion enable flag.
- BLE `getSettings` / `setSettings`: return and accept
  `fusion.imuEnabled`.
- `VarioEstimator`: gate IMU acceleration/fusion activation and preserve
  barometer fallback.
- `VarioState` / technical display: continue reporting real IMU health and
  report `imuFusionActive=false` while disabled.
- Host tests: enabled, disabled, toggle/reset, persistence and barometer-only
  continuity.

## Application Surfaces

- `VarioFusionSettings`: backward-compatible `imuEnabled` with `true`
  fallback when talking to older firmware.
- Settings dialog: a labeled switch and explanatory text.
- Save serialization: send the boolean with existing fusion settings.
- Widget/model tests: old responses default to enabled; explicit false is
  parsed, displayed, saved and sent.

## Non-goals

- Do not power down or stop reading the physical IMU.
- Do not reinterpret `kfA=very high` as off; the switch is explicit.
- Do not change the existing NVS `Saved`/`SavedV3` binary layouts.
- Do not add a separate BLE command.

## Verification

- Focused firmware host tests plus the full existing host runner.
- Flutter focused settings/model tests followed by the full suite.
- PlatformIO build and COM5 upload.
- APK build if the Flutter full suite passes.
