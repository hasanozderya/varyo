#pragma once

#include <Arduino.h>

// Select the fitted IMU. Override VARIO_IMU_TYPE and VARIO_IMU_ADDRESS from
// PlatformIO build flags when maintaining multiple hardware variants.
#define IMU_MPU6050 1
#define IMU_LSM6DS3 2
#define IMU_LSM6DS3TR 3
#define IMU_LSM6DSOX 4
#define IMU_BMI160 5
#define IMU_BMI270 6
#define IMU_BNO055 7
#define IMU_BMX160 8

#ifndef VARIO_IMU_TYPE
    #define VARIO_IMU_TYPE IMU_BMX160
#endif

#if VARIO_IMU_TYPE < IMU_MPU6050 || VARIO_IMU_TYPE > IMU_BMX160
    #error "Unsupported VARIO_IMU_TYPE"
#endif

#ifndef VARIO_IMU_ADDRESS
    #if VARIO_IMU_TYPE == IMU_LSM6DS3 || VARIO_IMU_TYPE == IMU_LSM6DS3TR ||                        \
        VARIO_IMU_TYPE == IMU_LSM6DSOX
        #define VARIO_IMU_ADDRESS 0x6A
    #elif VARIO_IMU_TYPE == IMU_BNO055
        #define VARIO_IMU_ADDRESS 0x28
    #elif VARIO_IMU_TYPE == IMU_BMX160
        #define VARIO_IMU_ADDRESS 0x68
    #else
        #define VARIO_IMU_ADDRESS 0x68
    #endif
#endif

#if (VARIO_IMU_TYPE == IMU_LSM6DS3 || VARIO_IMU_TYPE == IMU_LSM6DS3TR ||                           \
     VARIO_IMU_TYPE == IMU_LSM6DSOX) &&                                                            \
    (VARIO_IMU_ADDRESS != 0x6A && VARIO_IMU_ADDRESS != 0x6B)
    #error "Selected LSM6DS IMU address must be 0x6A or 0x6B"
#elif VARIO_IMU_TYPE == IMU_BNO055 && (VARIO_IMU_ADDRESS != 0x28 && VARIO_IMU_ADDRESS != 0x29)
    #error "BNO055 address must be 0x28 or 0x29"
#elif (VARIO_IMU_TYPE == IMU_MPU6050 || VARIO_IMU_TYPE == IMU_BMI160 ||                            \
       VARIO_IMU_TYPE == IMU_BMX160 || VARIO_IMU_TYPE == IMU_BMI270) &&                            \
    (VARIO_IMU_ADDRESS != 0x68 && VARIO_IMU_ADDRESS != 0x69)
    #error "Selected IMU address must be 0x68 or 0x69"
#endif

// Select the fitted barometer. Only one driver is compiled into a firmware
// variant. Alternate I2C addresses can be supplied with a build flag.
#define BAROMETER_MS5607 1
#define BAROMETER_MS5611 2
#define BAROMETER_BMP280 3
#define BAROMETER_LPS22HB 4
#define BAROMETER_DPS310 5
#define BAROMETER_HP303B 6
#define BAROMETER_BMP388 7
#define BAROMETER_BMP390 8
#define BAROMETER_BMP580 9
#define BAROMETER_BMP581 10
#define BAROMETER_BME280 11

#ifndef VARIO_BAROMETER_TYPE
    #define VARIO_BAROMETER_TYPE BAROMETER_BMP388
#endif

#ifndef VARIO_BAROMETER_ADDRESS
    #if VARIO_BAROMETER_TYPE == BAROMETER_BMP280 || VARIO_BAROMETER_TYPE == BAROMETER_BME280 ||    \
        VARIO_BAROMETER_TYPE == BAROMETER_BMP390
        #define VARIO_BAROMETER_ADDRESS 0x76
    #elif VARIO_BAROMETER_TYPE == BAROMETER_BMP388
        #define VARIO_BAROMETER_ADDRESS 0x76
    #elif VARIO_BAROMETER_TYPE == BAROMETER_LPS22HB
        #define VARIO_BAROMETER_ADDRESS 0x5C
    #elif VARIO_BAROMETER_TYPE == BAROMETER_DPS310 || VARIO_BAROMETER_TYPE == BAROMETER_HP303B
        #define VARIO_BAROMETER_ADDRESS 0x77
    #elif VARIO_BAROMETER_TYPE == BAROMETER_BMP580 || VARIO_BAROMETER_TYPE == BAROMETER_BMP581
        #define VARIO_BAROMETER_ADDRESS 0x47
    #else
        #define VARIO_BAROMETER_ADDRESS 0x77
    #endif
#endif

#if VARIO_BAROMETER_TYPE < BAROMETER_MS5607 || VARIO_BAROMETER_TYPE > BAROMETER_BME280
    #error "Unsupported VARIO_BAROMETER_TYPE"
#endif

#if (VARIO_BAROMETER_TYPE == BAROMETER_LPS22HB) &&                                                 \
    (VARIO_BAROMETER_ADDRESS != 0x5C && VARIO_BAROMETER_ADDRESS != 0x5D)
    #error "LPS22HB address must be 0x5C or 0x5D"
#elif (VARIO_BAROMETER_TYPE == BAROMETER_BMP580 || VARIO_BAROMETER_TYPE == BAROMETER_BMP581) &&    \
    (VARIO_BAROMETER_ADDRESS != 0x46 && VARIO_BAROMETER_ADDRESS != 0x47)
    #error "BMP580/BMP581 address must be 0x46 or 0x47"
#elif (VARIO_BAROMETER_TYPE == BAROMETER_MS5607 || VARIO_BAROMETER_TYPE == BAROMETER_MS5611 ||     \
       VARIO_BAROMETER_TYPE == BAROMETER_BMP280 || VARIO_BAROMETER_TYPE == BAROMETER_BME280 ||     \
       VARIO_BAROMETER_TYPE == BAROMETER_DPS310 || VARIO_BAROMETER_TYPE == BAROMETER_HP303B ||     \
       VARIO_BAROMETER_TYPE == BAROMETER_BMP388 || VARIO_BAROMETER_TYPE == BAROMETER_BMP390) &&    \
    (VARIO_BAROMETER_ADDRESS != 0x76 && VARIO_BAROMETER_ADDRESS != 0x77)
    #error "Selected barometer address must be 0x76 or 0x77"
#endif

#ifndef VARIO_ENABLE_GPS
    #define VARIO_ENABLE_GPS 0
#endif

#if VARIO_ENABLE_GPS != 0 && VARIO_ENABLE_GPS != 1
    #error "Unsupported VARIO_ENABLE_GPS value; expected 0 or 1"
#endif

namespace Pins {
constexpr int I2C_SDA = 8;
constexpr int I2C_SCL = 7;
#if VARIO_ENABLE_GPS != 0
    #define VARIO_GPS_PINS_AVAILABLE
    #ifndef VARIO_GPS_RX
        #define VARIO_GPS_RX 0
    #endif
    #ifndef VARIO_GPS_TX
        #define VARIO_GPS_TX 1
    #endif
constexpr int GPS_RX = VARIO_GPS_RX;
constexpr int GPS_TX = VARIO_GPS_TX;
#endif
constexpr int DISPLAY_CS = 10;
constexpr int DISPLAY_DC = 11;
constexpr int DISPLAY_RST = 12;
constexpr int DISPLAY_BL = 13;
constexpr int SPI_SCK = 1;
constexpr int SPI_MOSI = 2;
constexpr int SPI_MISO = 3;
constexpr int AUDIO_DATA = 4;
constexpr int AUDIO_BCLK = 5;
constexpr int AUDIO_WS = 6;
constexpr int POWER_BUTTON = 9;
} // namespace Pins

namespace I2CAddr {
constexpr uint8_t BAROMETER = VARIO_BAROMETER_ADDRESS;
constexpr uint8_t IMU = VARIO_IMU_ADDRESS;
constexpr uint8_t OLED = 0x3C;
} // namespace I2CAddr

#define DISPLAY_ILI9341 1
#define DISPLAY_ST7565R_SPI 2

#ifndef VARIO_DISPLAY_TYPE
    #define VARIO_DISPLAY_TYPE DISPLAY_ST7565R_SPI
#endif

#if VARIO_DISPLAY_TYPE < DISPLAY_ILI9341 || VARIO_DISPLAY_TYPE > DISPLAY_ST7565R_SPI
    #error "Unsupported VARIO_DISPLAY_TYPE"
#endif

#define ST7565R_ROTATION_CCW90 1
#define ST7565R_ROTATED_WIDTH 64
#define ST7565R_ROTATED_HEIGHT 128
