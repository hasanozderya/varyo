# IMU Accelerometer Audit Design

## Intent

Audit accelerometer configuration and conversion from sensor registers through
fusion, and resolve the mismatch between the installed sensor's marked axes,
the current fusion mapping, and the reported approximately 2 g stationary
reading.

## Proposed Behavior

- Preserve the sensor's marked directions in raw diagnostics: +X right,
  +Y backward, +Z up. These directions form a left-handed basis, so do not
  feed them directly into the right-handed quaternion fusion.
- Use +X right, +Y forward, +Z up as the internal right-handed fusion basis.
  Convert acceleration as `(sensorX, -sensorY, sensorZ)` and gyroscope rates
  as `(-sensorGx, sensorGy, -sensorGz)` using the axial-vector transform.
  Keep configured accelerometer offsets/scales in sensor axes and apply the
  existing explicit inversion flags after the basis conversion.
- Audit all supported sensor drivers' range-register settings, raw byte
  decoding, conversion factors to g, and saturation checks. Change only
  verified mismatches; do not alter range selections speculatively.
- Keep the active BMI160/BMX160 accelerometer at 100 Hz by writing
  `ACC_CONF (0x40)=0x28`; keep the independent ±4 g range in
  `ACC_RANGE (0x41)=0x05`.
- Preserve the existing `@IMU_AXIS` fields and append signed raw
  accelerometer counts so a stationary 1 g sample can be distinguished from
  a 2 g conversion/configuration error. Keep those counts in sensor-marked
  axes; fusion telemetry continues to describe the internal fusion axes.
- Keep app ground-calibration persistence unchanged: gyro bias and temperature
  remain persistent; fixed accelerometer corrections remain in firmware
  configuration.

## Approaches

- Keep the fixed 90-degree remapping and update tests to match it. Rejected
  because it does not represent the user's stated sensor-marked directions.
- Feed the sensor-marked directions directly into quaternion fusion. Rejected
  because the stated basis is left-handed while quaternion fusion assumes a
  right-handed basis.
- Explicitly convert the marked sensor basis into a right-handed fusion basis
  and add raw-count diagnostics (proposed). This preserves sensor-axis
  observability, makes the fusion convention explicit, and supplies evidence
  for the reported scale issue.

## Non-goals

- Do not change calibration storage, barometer behavior, estimator tuning, or
  sensor range choices without evidence of a mismatch.
- Do not change other sensor ODR settings as part of this audit.
- Do not use the gravity baseline to normalize an incorrect sensor scale.

## Verification

- Add focused host checks for the explicit handedness conversion, physical
  tilt/gyro signs, and the active BMI160/BMX160 ±4 g conversion (8192 raw
  counts per g) and independent 100 Hz ODR register (`0x40=0x28`); cover
  other driver conversions where the existing host harness supports them.
- Verify the diagnostic exposes raw counts while retaining existing log fields.
- Run the IMU host checks and the relevant PlatformIO firmware build.
