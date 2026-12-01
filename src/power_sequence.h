#pragma once

#include <stdint.h>

class PowerSequence {
  public:
    enum Result { Waiting, Ready, Cancelled };
    static constexpr uint32_t UiReady = 1;
    static constexpr uint32_t BleReady = 2;
    static constexpr uint32_t StorageReady = 4;
    static constexpr uint32_t AllReady = UiReady | BleReady | StorageReady;

    void start(uint32_t nowMs) {
        startedMs_ = nowMs;
    }

    Result update(uint32_t nowMs, bool buttonReleased, uint32_t ready) const {
        if (!buttonReleased || (uint32_t)(nowMs - startedMs_) >= 3000)
            return Cancelled;
        return (ready & AllReady) == AllReady ? Ready : Waiting;
    }

  private:
    uint32_t startedMs_ = 0;
};
