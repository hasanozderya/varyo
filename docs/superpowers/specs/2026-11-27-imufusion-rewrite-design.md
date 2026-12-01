# IMU Fusion Rewrite Design

## Intent

Replace ad-hoc attitude/gravity-removal behavior with an independent
`ImuFusion` component that produces calibrated body-to-world vertical
acceleration for the existing barometer/IMU Kalman estimator.

## Approved Hardware and Architecture

- Hardware for this implementation: current BMX160 at 0x68 and BMP388.
- Driver-independent `ImuFusion` accepts acceleration in g and angular rate
  in rad/s; the same class remains reusable by the existing BMI270 driver.
- AHRS: normalized Mahony quaternion.
- Kalman: retain the existing 3-state `[altitude, vertical velocity,
  acceleration bias]` estimator. A 2-state Kalman is intentionally rejected
  because it cannot absorb persistent gravity-removal residual during a bank.

## Behavior

### Startup calibration

- Collect gyro and accelerometer samples for at least 1.5 seconds.
- Require low gyro rate and near-1 g acceleration. Movement resets/restarts
  the calibration window.
- Save mean gyro bias and the measured gravity magnitude in the running
  `ImuFusion` instance.
- Do not persist startup bias as the user's three-second ground calibration.
- Mute vario audio until startup calibration completes, provided an IMU is
  available.

### Attitude and gravity removal

- Correct raw gyro by the startup bias plus any persisted user gyro bias
  already applied by `Imu::read`.
- Integrate a normalized quaternion.
- Use the user-confirmed World-Z convention:

  `world_az = (2*x*z - 2*w*y)*ax + (2*y*z + 2*w*x)*ay +`
  `(w²-x²-y²+z²)*az - gravity_baseline`.

- Expose pitch/roll from the same quaternion used for acceleration.
- Apply a documented axis-sign block with `INVERT_AX/AY/AZ/GX/GY/GZ`;
  all zeros mean the present BMX160 convention.

### Maneuver protection

- When acceleration magnitude differs from `gravity_baseline` by more than
  10%, set accelerometer correction gain Kp to zero.
- Between the nominal region and threshold, taper Kp instead of creating an
  abrupt discontinuity.
- Do not disable IMU fusion merely because roll/pitch remains constant.

### Low-pass and covariance

- Apply a one-pole 15 Hz LPF to `world_az` before Kalman prediction.
- Tune `Q_accel` with deterministic step/tilt tests and physical captures;
  initial target is below 150 ms response without destabilizing quiet-bank
  residual suppression.
- Keep barometer corrections robust and authoritative for slow drift.

### Diagnostics

- Compile-time `DEBUG_AXIS` writes roll, pitch, corrected acceleration axes,
  quaternion gravity projection, filtered world-Z acceleration, and Kalman
  vario at no more than 50 Hz.
- Diagnostics run through the existing non-blocking serial mirror pattern;
  they are disabled by default.

## Six-position calibration

The same hardware will subsequently support a six-position accelerometer
calibration flow (`+X/-X/+Y/-Y/+Z/-Z`). That phase is required for complete
axis-scale/cross-axis correction but needs a user workflow and persistent
format. The first implementation exposes the residual and prepares the class
for that follow-on; it must not fake a flat-only scalar baseline as full
6-axis calibration.

## Non-goals

- No 2-state regression.
- No static-tilt timer that turns off IMU in banked flight.
- No source-level `main.cpp` 50 Hz blocking serial loop; the existing 100 Hz
  real-time task owns diagnostics and output.
- No BMI270/BMP581 selection flag in this approved current-hardware variant.

## Verification

- Unit tests for quaternion rotation, static 0/±30/±45 degree tilt, 360-degree
  quaternion continuity, high-g Kp suppression, 15 Hz LPF, startup
  calibration, and Kalman response.
- 50 Hz diagnostic capture on COM5.
- Full host checks and PlatformIO build/upload.
- Temporary diagnostics and logs removed from final production build.
