#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>

namespace Timing {
constexpr uint32_t I2C_CLOCK_HZ = 400000;
constexpr uint16_t I2C_TIMEOUT_MS = 4;
constexpr uint32_t GPS_BAUD = 9600;
constexpr uint32_t VARIO_TASK_HZ = 100;
constexpr uint32_t UI_TASK_HZ = 500;
constexpr uint32_t DISPLAY_REFRESH_HZ = 5;
constexpr TickType_t I2C_MUTEX_TIMEOUT = pdMS_TO_TICKS(50);
} // namespace Timing

namespace VarioDebug {
#ifndef VARIO_ENABLE_BLE
    #define VARIO_ENABLE_BLE 1
#endif
#if VARIO_ENABLE_BLE != 0 && VARIO_ENABLE_BLE != 1
    #error "VARIO_ENABLE_BLE must be 0 or 1"
#endif

#ifndef DEBUG_AXIS
    #define DEBUG_AXIS 0
#endif

constexpr bool SERIAL_CSV = true;
constexpr uint32_t SERIAL_CSV_HZ = 50;
constexpr bool BLE_ENABLED = VARIO_ENABLE_BLE != 0;
constexpr bool MUTE_BUZZER_DURING_DIAG = false;
constexpr bool AXIS = DEBUG_AXIS != 0;
constexpr uint32_t AXIS_HZ = 50;
} // namespace VarioDebug
