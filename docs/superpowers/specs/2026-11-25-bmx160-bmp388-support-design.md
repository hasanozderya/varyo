# BMX160 and BMP388 Sensor Support Design

## Intent

Expose BMX160 module naming as a compatibility alias for the already-supported
BMI160 IMU, and confirm that BMP388 remains an available barometer selection.

## Approaches

1. Add separate BMX160 and BMP388 drivers.
2. Alias BMX160 to the existing BMI160 driver and leave BMP388 on its existing
   BMP3xx driver (selected approach).

The first approach duplicates register code and creates two nearly identical
drivers. The selected approach reuses the BMI160 register implementation and
NVS calibration behavior. BMX160 modules commonly expose a BMI160 core, while
the existing BMP388 implementation already provides the required BMP3
register and compensation model.

## Requirements

- `VARIO_IMU_TYPE IMU_BMX160` must compile and use `Bmi160Driver`.
- `IMU_BMX160` must accept I2C addresses `0x68` and `0x69`.
- BMI160/BMX160 calibration remains sensor-keyed and no device-specific
  calibration coefficients are added.
- `BAROMETER_BMP388` remains compiled through `BMP3xxBarometer` and uses the
  BMP388 chip ID `0x50`.

## Implementation

Define `IMU_BMX160` as numeric sensor type `8`, update BMI160
address/type branches to accept it, route it through `Bmi160Driver`, and
document it in the IMU selection guide.
