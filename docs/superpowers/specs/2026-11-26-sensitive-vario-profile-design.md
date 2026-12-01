# Sensitive Vario Profile Design

## Intent

Make the current stable BMP388/BMX160 pair react faster to weak lift and
vertical-speed changes without turning calibration, safety checks, or
measurement validation into user-tunable shortcuts.

## Goals

- Reduce pressure prefilter time from 0.10 s to 0.05 s.
- Reduce output low-pass time from 0.40 s to 0.18 s.
- Increase IMU confidence for the stable sensor by using:
  - complementary alpha 0.97
  - accelerometer process variance 3.5
  - accelerometer bias variance 0.000001
  - barometer variance 0.12
  - adaptive factor 0.5
- Apply the new defaults to clean devices and migrate only devices that still
  carry the exact old factory fusion profile.
- Preserve custom Android-app settings, QNH, and audio settings.

## Non-goals

- Do not relax sensor readiness, saturation, stale-data, or ground-calibration
  checks.
- Do not change climb limits, audio deadbands, or flight-state thresholds.
- Do not add a runtime sensitivity preset selector.

## Anti-goals

- Faster output must not create overshoot or an unbounded stop tail.
- A saved custom fusion profile must not be silently replaced.

## Approach

Use a balanced profile instead of an aggressive profile. The hardware is now
stable enough to reduce temporal filtering while retaining the Kalman,
robust-pressure, calibration, and saturation safeguards. Runtime-tunable
fusion values remain available to the app.

During NVS load, migrate only an exact match of the old factory fusion tuple;
all other valid saved fusion settings remain unchanged. The migration keeps
the stored QNH and all audio fields.

## Verification

- Test that the compile-time constants equal the approved profile.
- Test that the old exact factory fusion tuple migrates to the new tuple while
  preserving QNH and audio settings.
- Test that a custom fusion tuple is preserved.
- Test a quiet synthetic sensor signal for bounded noise, a weak constant lift
  for nonzero sensitivity, and a 4 m/s step for faster 90% response without
  overshoot.
- Build and upload the production ESP32-S3 firmware to COM5.
