#pragma once
#include "../stubs/Arduino.h"

inline void delay(uint32_t ms) { fakeUs += (uint64_t)ms * 1000; }
