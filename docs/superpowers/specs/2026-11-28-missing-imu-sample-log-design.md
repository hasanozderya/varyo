# Missing IMU Sample Log Design

## Intent

Make an unsuccessful IMU read distinguishable from a real all-zero measurement in `@IMU_AXIS` diagnostics.

## Approaches

- Add a `sample_ok` field using `VarioEstimate::lastImuSampleOk` (selected): exposes the existing read result without changing estimation behavior.
- Hold Kalman state on missed reads: rejected because the current path already uses zero net acceleration and continues barometer corrections; the provided logs do not establish that zero samples are entering the filter.

## Scope and constraints

Add `sample_ok=0|1` to each `@IMU_AXIS` record. Do not change BMI160 DRDY/I2C handling, fusion rejection, or Kalman behavior. A false value identifies a missing/failed sample but does not distinguish DRDY-not-ready from I2C failure; existing `runtimeReadMisses` can be used for further diagnosis. Validate the output format through the existing host checks and firmware build. Do not flash the device.
