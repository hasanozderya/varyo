#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

class TwoWire {
public:
    void setRegister(uint8_t reg, uint8_t value) { registers_[reg] = value; }
    uint8_t registerValue(uint8_t reg) const { return registers_[reg]; }
    size_t writeCount(uint8_t reg, uint8_t value) const {
        size_t count = 0;
        for (const auto& write : writes_) {
            if (write.first == reg && write.second == value) ++count;
        }
        return count;
    }
    size_t readCount(uint8_t reg, uint8_t size) const {
        size_t count = 0;
        for (const auto& read : reads_) {
            if (read.first == reg && read.second == size) ++count;
        }
        return count;
    }

    int beginTransmission(uint8_t) {
        tx_.clear();
        return 0;
    }
    size_t write(uint8_t value) {
        tx_.push_back(value);
        return 1;
    }
    int endTransmission(bool = true) {
        if (failNext_) {
            failNext_ = false;
            return 4;
        }
        if (tx_.empty()) return 0;
        cursor_ = tx_[0];
        for (size_t i = 1; i < tx_.size(); ++i) {
            const uint8_t reg = static_cast<uint8_t>(tx_[0] + i - 1);
            registers_[reg] = tx_[i];
            writes_.emplace_back(reg, tx_[i]);
        }
        return 0;
    }
    size_t requestFrom(uint8_t, uint8_t size) {
        reads_.emplace_back(cursor_, size);
        remaining_ = size;
        return size;
    }
    uint8_t read() {
        if (remaining_ == 0) return 0;
        --remaining_;
        return registers_[cursor_++];
    }
    void failNextTransmission() { failNext_ = true; }

private:
    std::array<uint8_t, 256> registers_{};
    std::vector<uint8_t> tx_;
    std::vector<std::pair<uint8_t, uint8_t>> writes_;
    std::vector<std::pair<uint8_t, uint8_t>> reads_;
    uint8_t cursor_ = 0;
    uint8_t remaining_ = 0;
    bool failNext_ = false;
};

extern TwoWire Wire;
