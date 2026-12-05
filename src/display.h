#pragma once
#include "config.h"
#include "shared_state.h"

#include <stdint.h>

class Display {
  public:
    bool begin();
#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
    void setSleep(bool sleeping);
#endif
    void render(const VarioState& state, const GpsState& gps);
    void service();

  private:
    bool available_ = false;
    uint8_t nextChunk_ = 16;
    bool firstFrame_ = true;
#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
    uint8_t lastBuffer_[1024] = {0};
    uint32_t lastTransferMs_ = 0;
#endif
    char lastHeader_[48] = {0};
    char lastClimb_[16] = {0};
    char lastAlt_[20] = {0};
    char lastGps_[20] = {0};
    char lastSpeed_[20] = {0};
    char lastCourse_[20] = {0};
    char lastBt_[12] = {0};
    char lastStatus_[40] = {0};
    float lastVarioValue_ = 0;
    uint32_t lastGaugeUpdate_ = 0;

    void drawVarioGauge(float varioMps);
    void drawAltitudeBar(float altitudeM);
};
