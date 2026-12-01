#pragma once
#include <stdint.h>
#include <stddef.h>

class TwoWire {
public:
    int beginTransmission(uint8_t address) {
        address_ = address;
        writeCount_ = 0;
        return 0;
    }

    size_t write(uint8_t value) {
        if (writeCount_ == 0) {
            register_ = value;
        } else {
            if (register_ == 0x7E)
                ++commands_[value];
            registers_[register_++] = value;
        }
        ++writeCount_;
        return 1;
    }

    size_t write(const uint8_t* data, size_t length) {
        for (size_t i = 0; i < length; ++i) write(data[i]);
        return length;
    }

    int endTransmission(bool sendStop = true) {
        lastStopBit_ = sendStop;
        if (failNext_) {
            failNext_ = false;
            return 4;
        }
        return 0;
    }

    size_t requestFrom(uint8_t address, uint8_t count) {
        if (address != address_) return 0;
        bytesRemaining_ = count;
        return count;
    }

    uint8_t read() {
        if (bytesRemaining_ == 0) return 0;
        --bytesRemaining_;
        return registers_[register_++];
    }

    void setRegister(uint8_t reg, uint8_t value) { registers_[reg] = value; }
    uint8_t getRegister(uint8_t reg) const { return registers_[reg]; }
    unsigned commandCount(uint8_t value) const { return commands_[value]; }
    void failNextTransmission() { failNext_ = true; }
    bool lastStopBit() const { return lastStopBit_; }

private:
    uint8_t registers_[256]{};
    unsigned commands_[256]{};
    uint8_t address_ = 0;
    uint8_t register_ = 0;
    uint8_t writeCount_ = 0;
    uint8_t bytesRemaining_ = 0;
    bool lastStopBit_ = true;
    bool failNext_ = false;
};

extern TwoWire Wire;
