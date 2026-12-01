# IMU Tilt Residual Correction Design

## Intent

Remove the flight-unsafe static-tilt IMU cutoff and correct the actual
gravity-removal residual using measured accelerometer/AHRS evidence.

## Goals

- Keep healthy calibrated IMU fusion active at constant bank/tilt angles.
- Diagnose raw acceleration axes and predicted gravity projection during a
  static tilt.
- Preserve real vertical acceleration; never infer motionlessness from a low
  gyro rate.
- Use barometric correction as the drift authority while correcting
  attitude/calibration mismatch.

## Non-goals

- Do not disable IMU fusion merely because tilt is constant.
- Do not apply a timer-based zero-velocity assumption during flight.
- Do not change display-only or Bluetooth behavior.

## Plan

1. Revert the 10-degree/0.5-second static-tilt suppression and its test gate.
2. Add temporary raw-axis and gravity-residual diagnostics for a controlled
   flat/45-degree capture.
3. Derive the minimal axis/attitude correction from that capture, with a
   focused host regression.
4. Remove temporary diagnostics and upload the production firmware.

## Review Focus

- Constant-bank flight must keep `fusionActive`.
- Real vertical acceleration must remain visible during tilt.
- Any correction must preserve the ideal static-tilt tests.
