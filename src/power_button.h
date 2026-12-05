#pragma once

#include <stdint.h>

class PowerButton {
  public:
    bool update(uint32_t nowMs, bool pressed) {
        if (pressed != rawPressed_) {
            rawPressed_ = pressed;
            changedMs_ = nowMs;
            if (!pressed && tracking_)
                longPress_ = (uint32_t)(nowMs - pressMs_) >= 3000;
        }
        if ((uint32_t)(nowMs - changedMs_) < 50)
            return false;
        if (pressed) {
            if (armed_ && !tracking_) {
                tracking_ = true;
                pressMs_ = changedMs_;
                armed_ = false;
            }
            return false;
        }
        const bool trigger = tracking_ && longPress_;
        tracking_ = false;
        longPress_ = false;
        armed_ = true;
        return trigger;
    }

  private:
    uint32_t changedMs_ = 0;
    uint32_t pressMs_ = 0;
    bool rawPressed_ = false;
    bool armed_ = false;
    bool tracking_ = false;
    bool longPress_ = false;
};
