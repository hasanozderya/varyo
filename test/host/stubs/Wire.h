#pragma once
#include <stdint.h>
#include <stddef.h>

class TwoWire {
public:
    void begin() {}
    int beginTransmission(uint8_t) { return 0; }
    size_t write(uint8_t) { return 1; }
    size_t write(const uint8_t*, size_t) { return 0; }
    int endTransmission(bool = true) { return 0; }
    size_t requestFrom(uint8_t, uint8_t) { return 0; }
    uint8_t read() { return 0; }
};

extern TwoWire Wire;
