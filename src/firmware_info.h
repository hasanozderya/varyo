#pragma once
#include <stdint.h>
#define VARIO_FIRMWARE_VERSION "2.3.0"
#ifdef __cplusplus
namespace FirmwareInfo {
constexpr uint8_t MAJOR = 2, MINOR = 3;
constexpr const char* VERSION = VARIO_FIRMWARE_VERSION;
constexpr const char* BUILD = __DATE__ " " __TIME__;
} // namespace FirmwareInfo
#endif
