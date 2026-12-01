#pragma once
#include "../stubs/Arduino.h"

inline void delay(uint32_t milliseconds) {
    fakeUs += static_cast<uint64_t>(milliseconds) * 1000;
}
