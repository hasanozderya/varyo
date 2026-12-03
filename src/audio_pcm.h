#pragma once
#include "tuning_defaults.h"

#include <stddef.h>
#include <stdint.h>

struct AudioToneRequest {
    uint32_t frequency = 0;
    int volume = 0;
    uint32_t updatedMs = 0;
    uint32_t periodMs = 0;
    uint32_t onDurationMs = 0;
    bool isSinkAlarm = false;
    bool fresh(uint32_t nowMs) const {
        return (uint32_t)(nowMs - updatedMs) < 200;
    }
    uint32_t effectiveFrequency(uint32_t nowMs) const {
        return fresh(nowMs) && volume > 0 && frequency >= 150 && frequency <= 5000 ? frequency : 0;
    }
};

// Pure mono PCM generator, also exercised by host tests.
class AudioPcm {
  public:
    static constexpr uint32_t SAMPLE_RATE = AudioTuning::I2S_SAMPLE_RATE_HZ;
    AudioPcm();
    void render(int16_t* mono, size_t frames, uint32_t frequency, int volume);
    void render(int16_t* mono, size_t frames, const AudioToneRequest& request, uint32_t nowMs);

  private:
    float sine_[257];
    float phase_ = 0, amplitude_ = 0, volume_ = 0;
    uint32_t frequency_ = 700;
    uint32_t cycleSampleCounter_ = 0;
    bool periodic_ = false, sinkAlarm_ = false;
};

struct AudioClipRequest {
    const int16_t* samples = nullptr;
    size_t sampleCount = 0;
    int volume = 0;
    uint32_t generation = 0, startedMs = 0;
};

// Clips require the same live producer heartbeat as vario tones.
class AudioClipPcm {
  public:
    bool render(int16_t* mono, size_t frames, const AudioClipRequest& clip,
                const AudioToneRequest& tone, uint32_t nowMs);

  private:
    uint32_t generation_ = 0;
    const int16_t* samples_ = nullptr;
    size_t count_ = 0, position_ = 0;
    int volume_ = 0;
};
