# IMU Calibration Sources Design

## Intent

Keep fixed, measured IMU axis corrections in firmware configuration, calculate
startup residuals afresh on every boot, and persist only the useful results of
an app-triggered ground calibration.

## Approved Behavior

- The fixed accelerometer offsets and scales in `ImuFusionConfig` remain the
  source of truth for static axis correction. `ImuFusion::updateSample()` already
  applies them to active fusion input; do not apply them a second time.
- Startup calibration remains runtime-only; it is not read from or written to
  persistent storage.
- The app-triggered ground calibration continues to persist its three gyro
  biases and calibration temperature. The existing ±10°C validity check stays.
- Do not persist the scalar accelerometer norm residual: it is not consumed by
  the active estimator. Keep it as a runtime diagnostic for the current boot.
- Continue loading existing version-4 calibration records, using their gyro
  biases and temperature while ignoring the legacy accelerometer residual.
  Write only the smaller version-5 record for new calibrations.
- Remove only IMU calibration storage code made unnecessary by this change.
  Leave unrelated settings and tunables persistence untouched.

## Approaches

- Keep all current IMU calibration fields in the persistent record. This
  continues storing an unused accelerometer residual.
- Remove IMU calibration persistence entirely. This prevents the requested
  occasional app-triggered ground calibration from surviving reboot.
- Keep only app-triggered gyro ground calibration and its temperature check in
  persistent storage; keep the existing config correction path and use RAM
  for startup residuals. This matches the requested calibration lifecycle.

## Non-goals

- Do not change sensor register configuration, barometer behavior, BLE
  calibration command semantics, or unrelated settings persistence.
- Do not add temperature compensation; temperature remains a validity check.

## Verification

Add focused host checks for preservation of existing version-4 calibration,
version-5 gyro/temperature persistence, and temperature validation. Keep the
existing IMU fusion checks for config corrections and startup runtime
calibration. Update IMU documentation and run the host checks plus the relevant
PlatformIO build.
