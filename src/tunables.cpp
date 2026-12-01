#include "tunables.h"

#include "config.h"

#include <freertos/semphr.h>
#include <math.h>
#include <Preferences.h>
#include <stddef.h>
#include <string.h>

#include <atomic>

bool TunablesStore::validFusion(const FusionParams& f) {
    return isfinite(f.compFilterAlpha) && f.compFilterAlpha >= 0 && f.compFilterAlpha < 1 &&
           isfinite(f.kfAccelVar) && f.kfAccelVar > 0 && f.kfAccelVar <= 1000 &&
           isfinite(f.kfAccelBiasVar) && f.kfAccelBiasVar >= 0 && f.kfAccelBiasVar <= 10 &&
           isfinite(f.kfBaroVar) && f.kfBaroVar > 0 && f.kfBaroVar <= 1000 && isfinite(f.qnhHpa) &&
           f.qnhHpa >= 800 && f.qnhHpa <= 1100 && isfinite(f.kAdaptFactor) && f.kAdaptFactor >= 0 &&
           f.kAdaptFactor <= 10;
}

bool TunablesStore::validAudio(const AudioParams& a) {
    return isfinite(a.climbDeadbandMps) && a.climbDeadbandMps >= 0 && isfinite(a.climbMaxMps) &&
           a.climbMaxMps > a.climbDeadbandMps && a.climbMaxMps <= 20 && isfinite(a.sinkAlarmMps) &&
           a.sinkAlarmMps < 0 && a.sinkAlarmMps >= -20 && a.toneMinHz >= 150 &&
           a.toneMaxHz >= a.toneMinHz && a.toneMaxHz <= 5000 && a.sinkToneHz >= 150 &&
           a.sinkToneHz <= 5000 && isfinite(a.strongSinkMps) &&
           (a.strongSinkMps == 0 || (a.strongSinkMps < a.sinkAlarmMps && a.strongSinkMps >= -25)) &&
           isfinite(a.hysteresisMps) && a.hysteresisMps >= 0 && a.hysteresisMps <= 0.3f &&
           a.volume >= 0 && a.volume <= 100 && a.periodMinMs >= 60 &&
           a.periodMaxMs >= a.periodMinMs && a.periodMaxMs <= 2000 && isfinite(a.altitudeLimitM) &&
           a.altitudeLimitM >= -500 && a.altitudeLimitM <= 9000 &&
           isfinite(a.altitudeWarningMarginM) && a.altitudeWarningMarginM >= 20 &&
           a.altitudeWarningMarginM <= 1000;
}

bool TunablesStore::fixedTuning(const Tunables& t) {
    return t.fusion.compFilterAlpha == VarioTuning::COMP_FILTER_ALPHA &&
           t.fusion.kfAccelVar == VarioTuning::KF_ACCEL_VAR &&
           t.fusion.kfAccelBiasVar == VarioTuning::KF_ACCEL_BIAS_VAR &&
           t.fusion.kfBaroVar == VarioTuning::KF_BARO_VAR &&
           t.fusion.kAdaptFactor == VarioTuning::KF_ADAPT_FACTOR &&
           t.audio.climbDeadbandMps == VarioTuning::CLIMB_DEADBAND_MPS &&
           t.audio.climbMaxMps == VarioTuning::CLIMB_MAX_MPS &&
           t.audio.sinkAlarmMps == VarioTuning::SINK_ALARM_MPS;
}

namespace {
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t writer = nullptr;
Preferences prefs;
bool available = false;
bool strongSinkAdjusted = false;
std::atomic<bool> lastPersistOk{false};
std::atomic<bool> imuFusionEnabled_{true};
Tunables current;

struct Saved {
    Tunables value;
    uint32_t checksum;
};
static_assert(sizeof(Saved) == 84, "settings on-device layout changed");

template <typename Record> uint32_t checksum(const Record& saved) {
    uint32_t h = 2166136261u;
    const auto* p = reinterpret_cast<const uint8_t*>(&saved);
    for (size_t i = 0; i < offsetof(Record, checksum); ++i)
        h = (h ^ p[i]) * 16777619u;
    return h;
}

bool persist(const Tunables& value, bool imuEnabled) {
    Saved saved{};
    saved.value = value;
    saved.checksum = checksum(saved);
    Saved readback{};
    const uint8_t imuFlag = imuEnabled ? 1 : 0;
    uint8_t imuFlagReadback = 0xff;
    const bool ok = available &&
                    prefs.putBytes("settings", &saved, sizeof(saved)) == sizeof(saved) &&
                    prefs.getBytesLength("settings") == sizeof(saved) &&
                    prefs.getBytes("settings", &readback, sizeof(readback)) == sizeof(readback) &&
                    memcmp(&saved, &readback, sizeof(saved)) == 0 &&
                    prefs.putBytes("f_imuOn", &imuFlag, sizeof(imuFlag)) == sizeof(imuFlag) &&
                    prefs.getBytesLength("f_imuOn") == sizeof(imuFlag) &&
                    prefs.getBytes("f_imuOn", &imuFlagReadback, sizeof(imuFlagReadback)) ==
                        sizeof(imuFlagReadback) &&
                    imuFlagReadback == imuFlag;
    lastPersistOk = ok;
    return ok;
}

void publish(const Tunables& value) {
    portENTER_CRITICAL(&mux);
    current = value;
    portEXIT_CRITICAL(&mux);
}
} // namespace

void TunablesStore::init() {
    writer = xSemaphoreCreateMutex();
    configASSERT(writer != nullptr);
    available = prefs.begin("vario", false);
    lastPersistOk = false;
    strongSinkAdjusted = false;
    imuFusionEnabled_ = true;

    current.fusion = {VarioTuning::COMP_FILTER_ALPHA,
                      VarioTuning::KF_ACCEL_VAR,
                      VarioTuning::KF_ACCEL_BIAS_VAR,
                      VarioTuning::KF_BARO_VAR,
                      1013.25f,
                      VarioTuning::KF_ADAPT_FACTOR};
    current.audio = {VarioTuning::CLIMB_DEADBAND_MPS, VarioTuning::CLIMB_MAX_MPS,
                     VarioTuning::SINK_ALARM_MPS,     AudioTuning::TONE_MIN_HZ,
                     AudioTuning::TONE_MAX_HZ,        AudioTuning::SINK_TONE_HZ};

    if (available) {
        persist(current, imuFusionEnabled_.load());
    }
}

Tunables TunablesStore::read() {
    portENTER_CRITICAL(&mux);
    const Tunables result = current;
    portEXIT_CRITICAL(&mux);
    return result;
}

bool TunablesStore::storageReady() {
    return available && lastPersistOk;
}

bool TunablesStore::strongSinkDisabledOnLoad() {
    return strongSinkAdjusted;
}

bool TunablesStore::imuFusionEnabled() {
    return imuFusionEnabled_.load();
}

bool TunablesStore::setImuFusionEnabled(bool enabled) {
    return write(read(), enabled);
}

bool TunablesStore::write(const Tunables& settings) {
    return write(settings, imuFusionEnabled_.load());
}

bool TunablesStore::write(const Tunables& settings, bool imuEnabled) {
    if (!fixedTuning(settings) || !validFusion(settings.fusion) || !validAudio(settings.audio) || !writer ||
        xSemaphoreTake(writer, pdMS_TO_TICKS(1000)) != pdTRUE)
        return false;
    const bool ok = persist(settings, imuEnabled);
    if (ok) {
        publish(settings);
        imuFusionEnabled_ = imuEnabled;
    }
    xSemaphoreGive(writer);
    return ok;
}