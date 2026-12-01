#pragma once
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

struct AudioParams {
    float climbDeadbandMps;
    float climbMaxMps;
    float sinkAlarmMps;
    int toneMinHz;
    int toneMaxHz;
    int sinkToneHz;
    float strongSinkMps = -5.0f;
    float hysteresisMps = 0.05f;
    int volume = 100;
    int periodMinMs = 120;
    int periodMaxMs = 700;
    bool weakLift = false;
    bool altitudeAlertEnabled = false;
    float altitudeLimitM = 2500.0f;
    float altitudeWarningMarginM = 100.0f;
};

struct Tunables {
    FusionParams fusion;
    AudioParams audio;
};

namespace TunablesStore {
bool validFusion(const FusionParams& f);
bool validAudio(const AudioParams& a);
bool fixedTuning(const Tunables& settings);
bool strongSinkDisabledOnLoad();
bool storageReady();
void init(); // seed with compile-time defaults
Tunables read();
bool imuFusionEnabled();
bool setImuFusionEnabled(bool enabled);
bool write(const Tunables& settings);
bool write(const Tunables& settings, bool imuEnabled);
} // namespace TunablesStore
