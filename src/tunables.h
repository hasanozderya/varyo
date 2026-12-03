#pragma once
#include "tuning_defaults.h"

#include <Arduino.h>
#include <freertos/FreeRTOS.h>

// The fixed filter and audio thresholds come from tuning_defaults.h.
// Other settings are runtime-adjustable. Reads are protected by a spinlock.
struct FusionParams {
    float compFilterAlpha;
    float kfAccelVar;
    float kfAccelBiasVar;
    float kfBaroVar;
    float qnhHpa;
    float kAdaptFactor;
};

enum class PitchProfile : uint8_t { Bass = 0, Balanced = 1, Treble = 2 };
enum class ResponseCurve : uint8_t { Linear = 0, Logarithmic = 1 };

struct AudioParams {
    bool enabled = true;
    float climbDeadbandMps;
    float climbMaxMps;
    bool sinkAlarmEnabled = true;
    float sinkAlarmMps;
    int toneMinHz;
    int toneMaxHz;
    int sinkToneHz;
    float strongSinkMps = -5.0f;
    float hysteresisMps = 0.05f;
    int volume = 100;
    int periodMinMs = AudioTuning::BEEP_PERIOD_MIN_MS;
    int periodMaxMs = AudioTuning::BEEP_PERIOD_MAX_MS;
    bool weakLift = false;
    bool altitudeAlertEnabled = false;
    float altitudeLimitM = 2500.0f;
    float altitudeWarningMarginM = 100.0f;
    PitchProfile pitchProfile = PitchProfile::Balanced;
    ResponseCurve curveType = ResponseCurve::Logarithmic;
};

struct Tunables {
    FusionParams fusion;
    AudioParams audio;
};

namespace TunablesStore {
bool validFusion(const FusionParams& f);
bool validAudio(const AudioParams& a);
bool fixedTuning(const Tunables& settings);
void init(); // seed with compile-time defaults
Tunables read();
bool imuFusionEnabled();
bool setImuFusionEnabled(bool enabled);
bool write(const Tunables& settings);
bool write(const Tunables& settings, bool imuEnabled);
} // namespace TunablesStore
