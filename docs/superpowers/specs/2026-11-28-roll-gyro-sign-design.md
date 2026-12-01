# Roll Gyroscope Sign Design

## Intent

Reverse the gyro sign used for roll so roll direction follows the requested sensor convention.

## Approaches

- Enable the existing `INVERT_GX` configuration default (selected): uses the axis inversion mechanism already shared by startup calibration and fusion.
- Negate `gx` directly in Mahony integration: rejected because it bypasses that shared configuration path.

## Scope and constraints

The current fusion code derives roll from the quaternion X component, so GX is the roll gyro axis for this configuration. Set only the default `INVERT_GX` value to enabled; do not change accelerometer axes, other gyro axes, or the fusion algorithm. Add a focused host regression check and run the relevant host test and firmware build. This changes firmware behavior only; it does not flash the device.
