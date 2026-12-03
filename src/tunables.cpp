#include "tunables.h"

#include "config.h"
#include "debug_log.h"

#include <Preferences.h>
#include <freertos/semphr.h>
#include <math.h>
#include <stddef.h>

#include <atomic>
#include <string.h>

bool TunablesStore::validFusion(const FusionParams& f) {
    return isfinite(f.compFilterAlpha) && f.compFilterAlpha >= 0 && f.compFilterAlpha < 1 &&
           isfinite(f.kfAccelVar) && f.kfAccelVar > 0 && f.kfAccelVar <= 1000 &&
           isfinite(f.kfAccelBiasVar) && f.kfAccelBiasVar >= 0 && f.kfAccelBiasVar <= 10 &&
           isfinite(f.kfBaroVar) && f.kfBaroVar > 0 && f.kfBaroVar <= 1000 && isfinite(f.qnhHpa) &&
           f.qnhHpa >= 800 && f.qnhHpa <= 1100 && isfinite(f.kAdaptFactor) && f.kAdaptFactor >= 0 &&
           f.kAdaptFactor <= 10;
}

bool TunablesStore::validAudio(const AudioParams& a) {
    return isfinite(a.climbDeadbandMps) && a.climbDeadbandMps >= 0.10f &&
           a.climbDeadbandMps <= 0.50f && isfinite(a.climbMaxMps) &&
           a.climbMaxMps > a.climbDeadbandMps && a.climbMaxMps <= 20 && isfinite(a.sinkAlarmMps) &&
           (!a.sinkAlarmEnabled || (a.sinkAlarmMps >= -4.0f && a.sinkAlarmMps <= -1.0f)) &&
           a.toneMinHz >= 150 &&
           a.toneMaxHz >= a.toneMinHz && a.toneMaxHz <= 5000 && a.sinkToneHz >= 150 &&
           a.sinkToneHz <= 5000 && isfinite(a.strongSinkMps) &&
           (a.strongSinkMps == 0 || (a.strongSinkMps < a.sinkAlarmMps && a.strongSinkMps >= -25)) &&
           isfinite(a.hysteresisMps) && a.hysteresisMps >= 0 && a.hysteresisMps <= 0.3f &&
           a.volume >= 0 && a.volume <= 100 &&
           a.periodMinMs >= 100 && a.periodMinMs <= 250 &&
           a.periodMaxMs == 700 && a.periodMaxMs >= a.periodMinMs &&
           isfinite(a.altitudeLimitM) &&
           a.altitudeLimitM >= -500 && a.altitudeLimitM <= 9000 &&
           isfinite(a.altitudeWarningMarginM) && a.altitudeWarningMarginM >= 20 &&
           a.altitudeWarningMarginM <= 1000 &&
           (a.pitchProfile == PitchProfile::Bass ||
            a.pitchProfile == PitchProfile::Balanced ||
            a.pitchProfile == PitchProfile::Treble) &&
           (a.curveType == ResponseCurve::Linear ||
            a.curveType == ResponseCurve::Logarithmic);
}

bool TunablesStore::fixedTuning(const Tunables& t) {
    return t.fusion.compFilterAlpha == VarioTuning::COMP_FILTER_ALPHA &&
           t.fusion.kfAccelVar == VarioTuning::KF_ACCEL_VAR &&
           t.fusion.kfAccelBiasVar == VarioTuning::KF_ACCEL_BIAS_VAR &&
           t.fusion.kfBaroVar == VarioTuning::KF_BARO_VAR &&
           t.fusion.kAdaptFactor == VarioTuning::KF_ADAPT_FACTOR;
}

namespace {
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t writer = nullptr;
std::atomic<bool> imuFusionEnabled_{true};
Tunables current;

constexpr const char* QNH_NAMESPACE = "vario";
constexpr const char* QNH_KEY = "qnh";
constexpr const char* AUDIO_KEY = "audio_settings";
constexpr uint32_t AUDIO_RECORD_VERSION = 1;

struct AudioNvsRecord {
    uint32_t version;
    uint32_t enabled;
    float climbDeadbandMps;
    float climbMaxMps;
    uint32_t sinkAlarmEnabled;
    float sinkAlarmMps;
    int32_t toneMinHz;
    int32_t toneMaxHz;
    int32_t sinkToneHz;
    float strongSinkMps;
    float hysteresisMps;
    int32_t volume;
    int32_t periodMinMs;
    int32_t periodMaxMs;
    uint32_t weakLift;
    uint32_t altitudeAlertEnabled;
    float altitudeLimitM;
    float altitudeWarningMarginM;
    uint32_t pitchProfile;
    uint32_t curveType;
};

AudioNvsRecord encodeAudio(const AudioParams& a) {
    return {AUDIO_RECORD_VERSION,
            a.enabled ? 1u : 0u,
            a.climbDeadbandMps,
            a.climbMaxMps,
            a.sinkAlarmEnabled ? 1u : 0u,
            a.sinkAlarmMps,
            a.toneMinHz,
            a.toneMaxHz,
            a.sinkToneHz,
            a.strongSinkMps,
            a.hysteresisMps,
            a.volume,
            a.periodMinMs,
            a.periodMaxMs,
            a.weakLift ? 1u : 0u,
            a.altitudeAlertEnabled ? 1u : 0u,
            a.altitudeLimitM,
            a.altitudeWarningMarginM,
            (uint32_t)a.pitchProfile,
            (uint32_t)a.curveType};
}

bool decodeAudio(const AudioNvsRecord& r, AudioParams& a) {
    if (r.version != AUDIO_RECORD_VERSION ||
        r.enabled > 1 ||
        r.sinkAlarmEnabled > 1 ||
        r.weakLift > 1 ||
        r.altitudeAlertEnabled > 1 ||
        r.pitchProfile > (uint32_t)PitchProfile::Treble ||
        r.curveType > (uint32_t)ResponseCurve::Logarithmic)
        return false;
    a.enabled = r.enabled != 0;
    a.climbDeadbandMps = r.climbDeadbandMps;
    a.climbMaxMps = r.climbMaxMps;
    a.sinkAlarmEnabled = r.sinkAlarmEnabled != 0;
    a.sinkAlarmMps = r.sinkAlarmMps;
    a.toneMinHz = r.toneMinHz;
    a.toneMaxHz = r.toneMaxHz;
    a.sinkToneHz = r.sinkToneHz;
    a.strongSinkMps = r.strongSinkMps;
    a.hysteresisMps = r.hysteresisMps;
    a.volume = r.volume;
    a.periodMinMs = r.periodMinMs;
    a.periodMaxMs = r.periodMaxMs;
    a.weakLift = r.weakLift != 0;
    a.altitudeAlertEnabled = r.altitudeAlertEnabled != 0;
    a.altitudeLimitM = r.altitudeLimitM;
    a.altitudeWarningMarginM = r.altitudeWarningMarginM;
    a.pitchProfile = (PitchProfile)r.pitchProfile;
    a.curveType = (ResponseCurve)r.curveType;
    return true;
}

void publish(const Tunables& value) {
    portENTER_CRITICAL(&mux);
    current = value;
    portEXIT_CRITICAL(&mux);
}
} // namespace

void TunablesStore::init() {
    imuFusionEnabled_ = true;
    if (!writer)
        writer = xSemaphoreCreateMutex();
    configASSERT(writer);

    Tunables defaults;
    defaults.fusion = {VarioTuning::COMP_FILTER_ALPHA,
                       VarioTuning::KF_ACCEL_VAR,
                       VarioTuning::KF_ACCEL_BIAS_VAR,
                       VarioTuning::KF_BARO_VAR,
                       1013.25f,
                       VarioTuning::KF_ADAPT_FACTOR};
    defaults.audio = {};
    defaults.audio.enabled = true;
    defaults.audio.volume = 55;
    defaults.audio.climbDeadbandMps = VarioTuning::CLIMB_DEADBAND_MPS;
    defaults.audio.climbMaxMps = VarioTuning::CLIMB_MAX_MPS;
    defaults.audio.sinkAlarmEnabled = true;
    defaults.audio.sinkAlarmMps = VarioTuning::SINK_ALARM_MPS;
    defaults.audio.toneMinHz = AudioTuning::TONE_MIN_HZ;
    defaults.audio.toneMaxHz = AudioTuning::TONE_MAX_HZ;
    defaults.audio.sinkToneHz = AudioTuning::SINK_TONE_HZ;
    defaults.audio.strongSinkMps = -5.0f;
    defaults.audio.hysteresisMps = 0.05f;
    defaults.audio.periodMinMs = 130;
    defaults.audio.periodMaxMs = 700;
    defaults.audio.pitchProfile = PitchProfile::Balanced;
    defaults.audio.curveType = ResponseCurve::Logarithmic;
    Preferences prefs;
    if (prefs.begin(QNH_NAMESPACE, true)) {
        if (prefs.isKey(QNH_KEY)) {
            float savedQnh = 0;
            if (prefs.getBytesLength(QNH_KEY) == sizeof(savedQnh) &&
                prefs.getBytes(QNH_KEY, &savedQnh, sizeof(savedQnh)) == sizeof(savedQnh) &&
                isfinite(savedQnh) && savedQnh >= 800 && savedQnh <= 1100)
                defaults.fusion.qnhHpa = savedQnh;
            else
                DebugLog::log("QNH: invalid or unreadable NVS record; using default\n");
        }
        prefs.end();
    } else {
        DebugLog::log("QNH: NVS namespace missing or unavailable; using default\n");
    }
    if (prefs.begin(QNH_NAMESPACE, true)) {
        if (prefs.isKey(AUDIO_KEY)) {
            AudioNvsRecord saved{};
            if (prefs.getBytesLength(AUDIO_KEY) == sizeof(saved) &&
                prefs.getBytes(AUDIO_KEY, &saved, sizeof(saved)) == sizeof(saved)) {
                AudioParams loaded = defaults.audio;
                if (!decodeAudio(saved, loaded) || !validAudio(loaded))
                    DebugLog::log("Audio: invalid NVS record; using defaults\n");
                else
                    defaults.audio = loaded;
            } else {
                DebugLog::log("Audio: unreadable NVS record; using defaults\n");
            }
        }
        prefs.end();
    } else {
        DebugLog::log("Audio: NVS namespace missing or unavailable; using defaults\n");
    }
    publish(defaults);
}

Tunables TunablesStore::read() {
    portENTER_CRITICAL(&mux);
    const Tunables result = current;
    portEXIT_CRITICAL(&mux);
    return result;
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
    if (!fixedTuning(settings) || !validFusion(settings.fusion) || !validAudio(settings.audio))
        return false;
    if (!writer || xSemaphoreTake(writer, pdMS_TO_TICKS(1000)) != pdTRUE) {
        DebugLog::log("QNH: settings writer unavailable\n");
        return false;
    }
    const float previousQnh = read().fusion.qnhHpa;
    const bool qnhChanged = settings.fusion.qnhHpa != previousQnh;
    if (qnhChanged) {
        Preferences prefs;
        const float qnh = settings.fusion.qnhHpa;
        float verified = 0;
        const bool opened = prefs.begin(QNH_NAMESPACE, false);
        const bool saved = opened && prefs.putBytes(QNH_KEY, &qnh, sizeof(qnh)) == sizeof(qnh) &&
                           prefs.getBytesLength(QNH_KEY) == sizeof(verified) &&
                           prefs.getBytes(QNH_KEY, &verified, sizeof(verified)) == sizeof(verified) &&
                           verified == qnh;
        if (opened)
            prefs.end();
        if (!saved) {
            xSemaphoreGive(writer);
            DebugLog::log("QNH: NVS write or verification failed\n");
            return false;
        }
    }
    AudioNvsRecord nextAudio = encodeAudio(settings.audio);
    AudioNvsRecord currentAudio{};
    bool currentAvailable = false;
    {
        Preferences prefs;
        if (prefs.begin(QNH_NAMESPACE, true)) {
            if (prefs.isKey(AUDIO_KEY) &&
                prefs.getBytesLength(AUDIO_KEY) == sizeof(currentAudio) &&
                prefs.getBytes(AUDIO_KEY, &currentAudio, sizeof(currentAudio)) == sizeof(currentAudio))
                currentAvailable = true;
            prefs.end();
        }
    }
    if (!currentAvailable ||
        memcmp(&nextAudio, &currentAudio, sizeof(nextAudio)) != 0) {
        Preferences prefs;
        AudioNvsRecord verified{};
        const bool opened = prefs.begin(QNH_NAMESPACE, false);
        const bool saved =
            opened && prefs.putBytes(AUDIO_KEY, &nextAudio, sizeof(nextAudio)) == sizeof(nextAudio) &&
            prefs.getBytesLength(AUDIO_KEY) == sizeof(verified) &&
            prefs.getBytes(AUDIO_KEY, &verified, sizeof(verified)) == sizeof(verified) &&
            memcmp(&nextAudio, &verified, sizeof(verified)) == 0;
        if (opened)
            prefs.end();
        if (!saved) {
            if (qnhChanged) {
                Preferences rollback;
                float rollbackVerified = 0;
                const bool rollbackOpened = rollback.begin(QNH_NAMESPACE, false);
                const bool rollbackSaved =
                    rollbackOpened &&
                    rollback.putBytes(QNH_KEY, &previousQnh, sizeof(previousQnh)) == sizeof(previousQnh) &&
                    rollback.getBytesLength(QNH_KEY) == sizeof(rollbackVerified) &&
                    rollback.getBytes(QNH_KEY, &rollbackVerified, sizeof(rollbackVerified)) == sizeof(rollbackVerified) &&
                    rollbackVerified == previousQnh;
                if (rollbackOpened)
                    rollback.end();
                if (!rollbackSaved)
                    DebugLog::log("Settings: QNH rollback verification failed\n");
            }
            xSemaphoreGive(writer);
            DebugLog::log("Audio: NVS write or verification failed\n");
            return false;
        }
    }
    publish(settings);
    imuFusionEnabled_ = imuEnabled;
    xSemaphoreGive(writer);
    return true;
}