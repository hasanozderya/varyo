#pragma once

#include "hardware_config.h"

#include <stdint.h>

#if (VARIO_IMU_TYPE == IMU_BMI160 || VARIO_IMU_TYPE == IMU_BMX160) &&                              \
    (VARIO_BAROMETER_TYPE == BAROMETER_BMP388 || VARIO_BAROMETER_TYPE == BAROMETER_BMP390) &&      \
    VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI && VARIO_ENABLE_GPS == 0
    #define VARIO_POWER_BUTTON_SUPPORTED 1
#else
    #define VARIO_POWER_BUTTON_SUPPORTED 0
#endif

class SensorSupervisor;

namespace PowerControl {
void begin();
bool requested();
void acknowledge(uint32_t participant);
void waitForCancellation();
void service(uint32_t nowMs, SensorSupervisor& sensors);
} // namespace PowerControl
