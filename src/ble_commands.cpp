#include "ble_commands.h"

#include "audio_output.h"
#include "ble_protocol.h"
#include "config.h"
#include "debug_log.h"
#include "firmware_info.h"
#include "flight_state.h"
#include "remote_id_store.h"
#include "shared_state.h"
#include "trend_buffer.h"
#include "tunables.h"
#include "vario_task.h"

#include <cJSON.h>
#include <esp_system.h>
#include <math.h>
#include <string.h>

#include <memory>

namespace {
bool shallowJson(const char* text) {
    if (!text)
        return false;
    unsigned depth = 0;
    size_t length = 0;
    bool quoted = false, escaped = false;
    for (const char* p = text; *p; ++p) {
        if (++length >= BleProtocol::MAX_COMMAND)
            return false;
        if (quoted) {
            if (escaped)
                escaped = false;
            else if (*p == '\\')
                escaped = true;
            else if (*p == '"')
                quoted = false;
        } else if (*p == '"')
            quoted = true;
        else if (*p == '{' || *p == '[') {
            if (++depth > 4)
                return false;
        } else if (*p == '}' || *p == ']') {
            if (!depth)
                return false;
            --depth;
        }
    }
    return !quoted && depth == 0;
}
using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;
Json own(cJSON* p) {
    return Json(p, cJSON_Delete);
}
String print(cJSON* object) {
    char* text = cJSON_PrintUnformatted(object);
    if (!text)
        return "{\"id\":null,\"ok\":false,\"error\":\"out_of_memory\"}";
    String result(text);
    cJSON_free(text);
    return result;
}
bool number(cJSON* object, const char* key, double& value) {
    cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
    if (!cJSON_IsNumber(item) || !isfinite(item->valuedouble))
        return false;
    value = item->valuedouble;
    return true;
}
bool integer(cJSON* object, const char* key, double& value, double min, double max) {
    return number(object, key, value) && value >= min && value <= max && floor(value) == value;
}
bool allowed(cJSON* object, const char* keys) {
    if (!cJSON_IsObject(object))
        return false;
    for (cJSON* p = object->child; p; p = p->next) {
        if (!p->string || strlen(p->string) > 40 || strchr(p->string, '|'))
            return false;
        char token[44];
        snprintf(token, sizeof(token), "|%s|", p->string);
        if (!strstr(keys, token))
            return false;
        for (cJSON* q = p->next; q; q = q->next)
            if (q->string && strcmp(p->string, q->string) == 0)
                return false;
    }
    return true;
}
bool patchFloat(cJSON* params, const char* key, float& value) {
    if (!cJSON_HasObjectItem(params, key))
        return true;
    double n;
    if (!number(params, key, n) || !isfinite((float)n))
        return false;
    value = (float)n;
    return true;
}
bool patchTone(cJSON* params, const char* key, int& value) {
    if (!cJSON_HasObjectItem(params, key))
        return true;
    double n;
    if (!integer(params, key, n, 150, 5000))
        return false;
    value = (int)n;
    return true;
}
bool patchInt(cJSON* params, const char* key, int& value, int lo, int hi) {
    if (!cJSON_HasObjectItem(params, key))
        return true;
    double n;
    if (!integer(params, key, n, lo, hi))
        return false;
    value = (int)n;
    return true;
}
bool patchBool(cJSON* params, const char* key, bool& value) {
    if (!cJSON_HasObjectItem(params, key))
        return true;
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(params, key);
    if (!cJSON_IsBool(item))
        return false;
    value = cJSON_IsTrue(item);
    return true;
}
bool patchPitchProfile(cJSON* params, PitchProfile& value) {
    if (!cJSON_HasObjectItem(params, "pitchProfile"))
        return true;
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(params, "pitchProfile");
    if (!cJSON_IsString(item))
        return false;
    if (!strcmp(item->valuestring, "bass"))
        value = PitchProfile::Bass;
    else if (!strcmp(item->valuestring, "balanced"))
        value = PitchProfile::Balanced;
    else if (!strcmp(item->valuestring, "treble"))
        value = PitchProfile::Treble;
    else
        return false;
    return true;
}
bool patchResponseCurve(cJSON* params, ResponseCurve& value) {
    if (!cJSON_HasObjectItem(params, "curveType"))
        return true;
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(params, "curveType");
    if (!cJSON_IsString(item))
        return false;
    if (!strcmp(item->valuestring, "linear"))
        value = ResponseCurve::Linear;
    else if (!strcmp(item->valuestring, "logarithmic"))
        value = ResponseCurve::Logarithmic;
    else
        return false;
    return true;
}
void settings(cJSON* out) {
    const Tunables t = TunablesStore::read();
    cJSON* f = cJSON_AddObjectToObject(out, "fusion");
    cJSON_AddNumberToObject(f, "alpha", t.fusion.compFilterAlpha);
    cJSON_AddNumberToObject(f, "kfA", t.fusion.kfAccelVar);
    cJSON_AddNumberToObject(f, "kfAB", t.fusion.kfAccelBiasVar);
    cJSON_AddNumberToObject(f, "kfBaro", t.fusion.kfBaroVar);
    cJSON_AddNumberToObject(f, "kfBaroVar", t.fusion.kfBaroVar);
    cJSON_AddNumberToObject(f, "outputLpfTauS",
                            TunablesStore::filterOutputTau(t.fusion.filterMode));
    cJSON_AddNumberToObject(f, "qnh", t.fusion.qnhHpa);
    cJSON_AddNumberToObject(f, "kAdapt", t.fusion.kAdaptFactor);
    cJSON_AddBoolToObject(f, "imuEnabled", TunablesStore::imuFusionEnabled());
    cJSON* a = cJSON_AddObjectToObject(out, "audio");
    cJSON_AddBoolToObject(a, "enabled", t.audio.enabled);
    cJSON_AddNumberToObject(a, "deadband", t.audio.climbDeadbandMps);
    cJSON_AddNumberToObject(a, "sinkAlarm", t.audio.sinkAlarmMps);
    cJSON_AddNumberToObject(a, "volume", t.audio.volume);
    cJSON_AddNumberToObject(a, "periodMin", t.audio.periodMinMs);
    cJSON_AddBoolToObject(a, "sinkAlarmEnabled", t.audio.sinkAlarmEnabled);
    cJSON_AddStringToObject(a, "pitchProfile",
                            t.audio.pitchProfile == PitchProfile::Bass
                                ? "bass"
                                : t.audio.pitchProfile == PitchProfile::Treble
                                      ? "treble"
                                      : "balanced");
    cJSON_AddStringToObject(a, "curveType",
                            t.audio.curveType == ResponseCurve::Linear
                                ? "linear"
                                : "logarithmic");
}
void remoteSettings(cJSON* out) {
    const auto s = RemoteIdStore::settings();
    const auto st = RemoteIdStore::status();
    cJSON_AddBoolToObject(out, "receive", s.receive);
    cJSON_AddBoolToObject(out, "transmit", s.transmit);
    cJSON_AddNumberToObject(out, "aircraftType", s.aircraftType);
    cJSON_AddBoolToObject(out, "proximityAlerts", s.proximityAlerts);
    cJSON_AddNumberToObject(out, "distanceM", s.distanceM);
    cJSON_AddNumberToObject(out, "verticalM", s.verticalM);
    cJSON_AddBoolToObject(out, "scanning", st.scanning);
    cJSON_AddBoolToObject(out, "broadcasting", st.broadcasting);
    cJSON_AddBoolToObject(out, "gpsReady", st.gpsReady);
    cJSON_AddBoolToObject(out, "storageOk", st.storageOk);
    cJSON_AddNumberToObject(out, "scanError", st.scanError);
    cJSON_AddNumberToObject(out, "broadcastError", st.broadcastError);
    cJSON_AddNumberToObject(out, "packets", st.packets);
    cJSON_AddNumberToObject(out, "dropped", st.dropped);
    cJSON_AddNumberToObject(out, "targets", st.targets);
    cJSON_AddNumberToObject(out, "nearby", st.nearby);
    cJSON_AddStringToObject(out, "transport", "ble4_legacy");
    cJSON_AddBoolToObject(out, "experimentalBroadcast", true);
    cJSON_AddStringToObject(out, "identity", st.identity);
}
} // namespace

String executeBleCommand(const char* jsonLine) {
    auto root = own(shallowJson(jsonLine) ? cJSON_ParseWithOpts(jsonLine, nullptr, true) : nullptr);
    auto reply = own(cJSON_CreateObject());
    if (!reply)
        return "{\"id\":null,\"ok\":false,\"error\":\"out_of_memory\"}";
    double id = 0;
    const bool hasId = root && integer(root.get(), "id", id, 1, 2147483647);
    if (hasId)
        cJSON_AddNumberToObject(reply.get(), "id", id);
    else
        cJSON_AddNullToObject(reply.get(), "id");
    auto fail = [&](const char* error) {
        cJSON_AddBoolToObject(reply.get(), "ok", false);
        cJSON_AddStringToObject(reply.get(), "error", error);
        return print(reply.get());
    };
    if (!hasId || !allowed(root.get(), "|id||cmd||params|"))
        return fail("invalid_request");
    cJSON* command = cJSON_GetObjectItemCaseSensitive(root.get(), "cmd");
    if (!cJSON_IsString(command))
        return fail("invalid_command");
    auto empty = own(cJSON_CreateObject());
    cJSON* params = cJSON_GetObjectItemCaseSensitive(root.get(), "params");
    if (!params)
        params = empty.get();
    if (!cJSON_IsObject(params))
        return fail("invalid_params");
    auto result = own(cJSON_CreateObject());
    if (!result)
        return fail("out_of_memory");
    const char* cmd = command->valuestring;

    if (!strcmp(cmd, "status")) {
        if (!allowed(params, ""))
            return fail("unknown_param");
        const VarioState s = SharedState::readFresh(millis());
        cJSON_AddNumberToObject(result.get(), "protocol", 1);
        cJSON* capabilities = cJSON_AddObjectToObject(result.get(), "capabilities");
        cJSON_AddNumberToObject(capabilities, "telemetryBytes", BleProtocol::TELEMETRY_BYTES);
        cJSON_AddNumberToObject(capabilities, "maxCommandBytes", BleProtocol::MAX_COMMAND - 1);
        cJSON_AddBoolToObject(capabilities, "partialSettings", true);
        cJSON_AddBoolToObject(capabilities, "authenticatedCommands", true);
        cJSON_AddBoolToObject(capabilities, "airspaceOnDevice", false);
        cJSON_AddBoolToObject(capabilities, "landingGuidanceOnDevice", false);
        cJSON_AddBoolToObject(capabilities, "remoteIdReceive", true);
        cJSON_AddBoolToObject(capabilities, "remoteIdTransmit", true);
        cJSON_AddBoolToObject(capabilities, "phoneGps", true);
        cJSON_AddBoolToObject(capabilities, "remoteIdBle5Extended", false);
        cJSON_AddBoolToObject(capabilities, "remoteIdWifi", false);
        const auto audioStatus = AudioOutput::status();
        cJSON_AddBoolToObject(result.get(), "audioTaskRunning", audioStatus.taskRunning);
        cJSON_AddBoolToObject(result.get(), "audioReady", audioStatus.ready);
        cJSON_AddNumberToObject(result.get(), "audioLastError", audioStatus.lastError);
        cJSON_AddNumberToObject(result.get(), "audioFailures", audioStatus.failures);
        cJSON_AddBoolToObject(result.get(), "xcTrackCompatible", true);
        cJSON_AddStringToObject(result.get(), "firmware", FirmwareInfo::VERSION);
        cJSON_AddStringToObject(result.get(), "build", FirmwareInfo::BUILD);
        cJSON_AddNumberToObject(result.get(), "measurementMs", s.updatedMs);
        cJSON_AddNumberToObject(result.get(), "measurementSequence", s.sampleSequence);
        cJSON_AddBoolToObject(result.get(), "outputReady", s.outputReady);
        cJSON_AddBoolToObject(result.get(), "groundStable", s.groundStable);
        cJSON_AddNumberToObject(result.get(), "flightMode", s.flightMode);
        cJSON_AddNumberToObject(result.get(), "flightSession", s.flightSession);
        cJSON_AddNumberToObject(result.get(), "flightDurationMs", s.flightDurationMs);
        cJSON_AddNumberToObject(result.get(), "referenceRevision", s.referenceRevision);
        cJSON_AddNumberToObject(result.get(), "baroAgeMs", (uint32_t)(millis() - s.baroSampleMs));
        cJSON_AddNumberToObject(result.get(), "imuAgeMs", (uint32_t)(millis() - s.imuSampleMs));
        cJSON_AddNumberToObject(result.get(), "longTicks", s.longTicks);
        cJSON_AddNumberToObject(result.get(), "maxTickUs", s.maxTickUs);
        cJSON_AddNumberToObject(result.get(), "baroSamples", s.baroSamples);
        cJSON_AddNumberToObject(result.get(), "imuSamples", s.imuSamples);
        cJSON_AddNumberToObject(result.get(), "sensorRecoveries", s.sensorRecoveries);
        cJSON_AddNumberToObject(result.get(), "stackFreeBytes", s.stackFreeBytes);
        cJSON_AddNumberToObject(result.get(), "heapFreeBytes", ESP.getFreeHeap());
        cJSON_AddNumberToObject(result.get(), "heapMinimumBytes", ESP.getMinFreeHeap());
        cJSON_AddNumberToObject(result.get(), "resetReason", (int)esp_reset_reason());
        const GpsState gps = SharedState::readGps(millis());
        cJSON* g = cJSON_AddObjectToObject(result.get(), "gps");
        cJSON_AddBoolToObject(g, "fix", gps.fix);
        cJSON_AddBoolToObject(g, "motionValid", gps.motionValid);
        cJSON_AddBoolToObject(g, "altitudeValid", gps.altitudeValid);
        cJSON_AddNumberToObject(g, "latitude", gps.latitude);
        cJSON_AddNumberToObject(g, "longitude", gps.longitude);
        cJSON_AddNumberToObject(g, "altitude", gps.altitudeM);
        cJSON_AddNumberToObject(g, "speed", gps.speedMps);
        cJSON_AddNumberToObject(g, "course", gps.courseDeg);
        cJSON_AddNumberToObject(g, "hdop", gps.hdop);
        cJSON_AddNumberToObject(g, "satellites", gps.satellites);
        cJSON_AddNumberToObject(g, "ageMs", (uint32_t)(millis() - gps.fixMs));
        if (gps.utcValid)
            cJSON_AddNumberToObject(g, "utcSeconds", gps.utcSeconds);
        cJSON_AddNumberToObject(result.get(), "timeMs", millis());
        cJSON_AddNumberToObject(result.get(), "alt", s.altitudeM);
        cJSON_AddNumberToObject(result.get(), "vario", s.climbRateMps);
        cJSON_AddNumberToObject(result.get(), "pressure", s.pressurePa);
        cJSON_AddNumberToObject(result.get(), "baroAlt", s.baroAltitudeM);
        cJSON_AddNumberToObject(result.get(), "earthZAccel", s.earthZAccelMps2);
        cJSON_AddNumberToObject(result.get(), "kalmanBias", s.kalmanAccelBias);
        cJSON_AddNumberToObject(result.get(), "pitch", s.pitchDeg);
        cJSON_AddNumberToObject(result.get(), "roll", s.rollDeg);
        cJSON_AddBoolToObject(result.get(), "baroOk", s.baroOk);
        cJSON_AddBoolToObject(result.get(), "imuOk", s.imuOk);
        cJSON_AddBoolToObject(result.get(), "imuCalibrated", s.imuCalibrated);
        cJSON_AddBoolToObject(result.get(), "imuFusionActive", s.imuFusionActive);
        cJSON_AddNumberToObject(result.get(), "imuCalibrationStatus", s.imuCalibrationStatus);
    } else if (!strcmp(cmd, "phoneGps")) {
        if (!allowed(params, "|latitude||longitude||altitude||speed||course||utcSeconds|"))
            return fail("invalid_params");
        double latitude, longitude, altitude = NAN, speed = NAN, course = NAN, utcSeconds = 0;
        if (!number(params, "latitude", latitude) || !number(params, "longitude", longitude) ||
            latitude < -90 || latitude > 90 || longitude < -180 || longitude > 180)
            return fail("invalid_gps");
        if ((cJSON_HasObjectItem(params, "altitude") &&
             (!number(params, "altitude", altitude) || altitude < -500 || altitude > 90000)) ||
            (cJSON_HasObjectItem(params, "speed") &&
             (!number(params, "speed", speed) || speed < 0 || speed > 1000)) ||
            (cJSON_HasObjectItem(params, "course") &&
             (!number(params, "course", course) || course < 0 || course >= 360)) ||
            (cJSON_HasObjectItem(params, "utcSeconds") &&
             !integer(params, "utcSeconds", utcSeconds, 1704067200, 4102444799.0)))
            return fail("invalid_gps");

        const uint32_t nowMs = millis();
        GpsState gps;
        gps.fix = true;
        gps.latitude = latitude;
        gps.longitude = longitude;
        gps.fixMs = nowMs;
        gps.altitudeM = isfinite(altitude) ? (float)altitude : 0;
        gps.altitudeValid = isfinite(altitude);
        if (gps.altitudeValid)
            gps.altitudeMs = nowMs;
        gps.speedMps = isfinite(speed) ? (float)speed : 0;
        gps.courseDeg = isfinite(course) ? (float)course : 0;
        gps.motionValid = isfinite(speed) && isfinite(course);
        if (gps.motionValid)
            gps.motionMs = nowMs;
        gps.utcSeconds = (uint32_t)utcSeconds;
        gps.utcValid = utcSeconds > 0;
        if (gps.utcValid)
            gps.utcSampleMs = nowMs;
        SharedState::writePhoneGps(gps);
        cJSON_AddBoolToObject(result.get(), "accepted", true);
    } else if (!strcmp(cmd, "getRemoteId")) {
        if (!allowed(params, ""))
            return fail("unknown_param");
        remoteSettings(result.get());
    } else if (!strcmp(cmd, "setRemoteId")) {
        if (!params->child ||
            !allowed(params,
                     "|receive||transmit||aircraftType||proximityAlerts||distanceM||verticalM|"))
            return fail("invalid_params");
        auto s = RemoteIdStore::settings();
        double n;
        if (!patchBool(params, "receive", s.receive) ||
            !patchBool(params, "transmit", s.transmit) ||
            !patchBool(params, "proximityAlerts", s.proximityAlerts))
            return fail("invalid_settings");
        if (cJSON_HasObjectItem(params, "aircraftType")) {
            if (!integer(params, "aircraftType", n, 1, 15))
                return fail("invalid_settings");
            s.aircraftType = (uint8_t)n;
        }
        if (cJSON_HasObjectItem(params, "distanceM")) {
            if (!integer(params, "distanceM", n, 50, 5000))
                return fail("invalid_settings");
            s.distanceM = (uint16_t)n;
        }
        if (cJSON_HasObjectItem(params, "verticalM")) {
            if (!integer(params, "verticalM", n, 20, 1000))
                return fail("invalid_settings");
            s.verticalM = (uint16_t)n;
        }
        if (!RemoteIdStore::write(s))
            return fail("settings_save_failed");
        remoteSettings(result.get());
    } else if (!strcmp(cmd, "getSettings")) {
        if (!allowed(params, ""))
            return fail("unknown_param");
        settings(result.get());
    } else if (!strcmp(cmd, "setSettings")) {
        if (!allowed(params, "|fusion||audio|"))
            return fail("invalid_params");
        cJSON* fusion = cJSON_GetObjectItemCaseSensitive(params, "fusion");
        cJSON* audio = cJSON_GetObjectItemCaseSensitive(params, "audio");
        if ((!fusion && !audio) ||
            (fusion && (!cJSON_IsObject(fusion) || !fusion->child ||
                        !allowed(fusion, "|alpha||kfA||kfAB||kfBaro||kfBaroVar||outputLpfTauS||qnh||kAdapt||imuEnabled|"))) ||
            (audio && (!cJSON_IsObject(audio) || !audio->child ||
                       !allowed(audio, "|enabled||deadband||climbMax||sinkAlarmEnabled||sinkAlarm|"
                                       "|pitchProfile||curveType||toneMin||toneMax||sinkTone|"
                                       "|strongSink||hysteresis||volume||periodMin||periodMax||"
                                       "weakLift||altitudeAlert||altitudeLimit||altitudeMargin|"))))
            return fail("invalid_params");
        Tunables t = TunablesStore::read();
        bool imuEnabled = TunablesStore::imuFusionEnabled();
        const bool hasBaro = cJSON_HasObjectItem(fusion, "kfBaroVar");
        const bool hasTau = cJSON_HasObjectItem(fusion, "outputLpfTauS");
        if (hasBaro != hasTau)
            return fail("invalid_settings");
        float baro = t.fusion.kfBaroVar;
        float tau = TunablesStore::filterOutputTau(t.fusion.filterMode);
        float legacyBaro = t.fusion.kfBaroVar;
        if (!patchFloat(fusion, "kfBaro", legacyBaro) ||
            !patchFloat(fusion, "kfBaroVar", baro) ||
            !patchFloat(fusion, "outputLpfTauS", tau))
            return fail("invalid_settings");
        if (hasBaro) {
            if (!TunablesStore::filterModeFromValues(baro, tau, t.fusion.filterMode))
                return fail("invalid_settings");
            if (legacyBaro != t.fusion.kfBaroVar && legacyBaro != baro)
                return fail("fixed_settings");
            t.fusion.kfBaroVar = baro;
        } else {
            t.fusion.kfBaroVar = legacyBaro;
        }
        if (!patchFloat(fusion, "alpha", t.fusion.compFilterAlpha) ||
            !patchFloat(fusion, "kfA", t.fusion.kfAccelVar) ||
            !patchFloat(fusion, "kfAB", t.fusion.kfAccelBiasVar) ||
            !patchFloat(fusion, "qnh", t.fusion.qnhHpa) ||
            !patchFloat(fusion, "kAdapt", t.fusion.kAdaptFactor) ||
            !patchBool(fusion, "imuEnabled", imuEnabled) ||
            !patchBool(audio, "enabled", t.audio.enabled) ||
            !patchFloat(audio, "deadband", t.audio.climbDeadbandMps) ||
            !patchFloat(audio, "climbMax", t.audio.climbMaxMps) ||
            !patchBool(audio, "sinkAlarmEnabled", t.audio.sinkAlarmEnabled) ||
            !patchFloat(audio, "sinkAlarm", t.audio.sinkAlarmMps) ||
            !patchPitchProfile(audio, t.audio.pitchProfile) ||
            !patchResponseCurve(audio, t.audio.curveType) ||
            !patchTone(audio, "toneMin", t.audio.toneMinHz) ||
            !patchTone(audio, "toneMax", t.audio.toneMaxHz) ||
            !patchTone(audio, "sinkTone", t.audio.sinkToneHz) ||
            !patchFloat(audio, "strongSink", t.audio.strongSinkMps) ||
            !patchFloat(audio, "hysteresis", t.audio.hysteresisMps) ||
            !patchInt(audio, "volume", t.audio.volume, 0, 100) ||
            !patchInt(audio, "periodMin", t.audio.periodMinMs, 100, 250) ||
            !patchInt(audio, "periodMax", t.audio.periodMaxMs, 700, 700) ||
            !patchBool(audio, "weakLift", t.audio.weakLift) ||
            !patchBool(audio, "altitudeAlert", t.audio.altitudeAlertEnabled) ||
            !patchFloat(audio, "altitudeLimit", t.audio.altitudeLimitM) ||
            !patchFloat(audio, "altitudeMargin", t.audio.altitudeWarningMarginM))
            return fail("invalid_settings");
        if (!TunablesStore::fixedTuning(t))
            return fail("fixed_settings");
        if (!TunablesStore::validFusion(t.fusion) || !TunablesStore::validAudio(t.audio))
            return fail("invalid_settings");
        if (!TunablesStore::write(t, imuEnabled, hasBaro))
            return fail("settings_save_failed");
        settings(result.get());
    } else if (!strcmp(cmd, "calibrateAltitude")) {
        double altitude;
        if (!allowed(params, "|altitude|") || !number(params, "altitude", altitude) ||
            altitude < -500 || altitude > 9000)
            return fail("invalid_altitude");
        const VarioState s = SharedState::readFresh(millis());
        if (!s.baroOk || !isfinite(s.pressurePa) || s.pressurePa < 20000 || s.pressurePa > 120000)
            return fail("barometer_unavailable");
        const float qnh =
            s.pressurePa / (100.0f * powf(1.0f - (float)altitude / 44330.0f, 1.0f / 0.190295f));
        Tunables t = TunablesStore::read();
        t.fusion.qnhHpa = qnh;
        if (!TunablesStore::validFusion(t.fusion))
            return fail("invalid_qnh");
        if (!TunablesStore::write(t))
            return fail("settings_save_failed");
        cJSON_AddNumberToObject(result.get(), "qnh", qnh);
        cJSON_AddNumberToObject(result.get(), "altitude", altitude);
    } else if (!strcmp(cmd, "calibrateImu")) {
        if (!allowed(params, "|ground|") ||
            !cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(params, "ground")))
            return fail("ground_required");
        const VarioState s = SharedState::readFresh(millis());
        if (!s.imuOk)
            return fail("imu_unavailable");
        if (!s.groundStable)
            return fail("ground_not_stable");
        if ((s.imuCalibrationStatus == 1 || s.imuCalibrationStatus == 5) ||
            !requestGroundImuCalibration())
            return fail("calibration_busy");
        cJSON_AddBoolToObject(result.get(), "accepted", true);
    } else if (!strcmp(cmd, "startFlight")) {
        if (!allowed(params, ""))
            return fail("unknown_param");
        if (!SharedState::readFresh(millis()).outputReady)
            return fail("measurement_unavailable");
        FlightControl::requestStart();
        cJSON_AddBoolToObject(result.get(), "accepted", true);
    } else if (!strcmp(cmd, "stopFlight")) {
        if (!allowed(params, ""))
            return fail("unknown_param");
        FlightControl::requestStop();
        cJSON_AddBoolToObject(result.get(), "accepted", true);
    } else if (!strcmp(cmd, "getLog")) {
        if (!allowed(params, ""))
            return fail("unknown_param");
        const Tunables active = TunablesStore::read();
        const VarioState state = SharedState::readFresh(millis());
        const char* mode = active.fusion.filterMode == FilterMode::Sensitive
                               ? "sensitive"
                               : active.fusion.filterMode == FilterMode::Turbulence
                                     ? "turbulence"
                                     : "balanced";
        const char* pitch = active.audio.pitchProfile == PitchProfile::Bass
                                ? "bass"
                                : active.audio.pitchProfile == PitchProfile::Treble
                                      ? "treble"
                                      : "balanced";
        const char* curve =
            active.audio.curveType == ResponseCurve::Linear ? "linear" : "logarithmic";
        char current[1536];
        const int length = snprintf(
            current, sizeof(current),
            "=== GUNCEL AYARLAR (istek aninda) ===\n"
            "filterMode=%s COMP_FILTER_ALPHA=%.6f KF_ACCEL_VAR=%.6f "
            "KF_ACCEL_BIAS_VAR=%.8f KF_BARO_VAR=%.6f KF_ADAPT_FACTOR=%.6f\n"
            "OUTPUT_LPF_TAU_S=%.3f BARO_PRESSURE_LPF_TAU_S=%.3f "
            "BARO_REGRESSION_WINDOW_MS=%lu BARO_REGRESSION_MIN_SAMPLES=%u\n"
            "KF_BIAS_LIMIT_MPS2=%.6f KF_BARO_VAR_FLOOR=%.8f "
            "USE_BARO_REGRESSION_OUTPUT=%d qnh=%.6f imuEnabled=%d\n"
            "audio: enabled=%d volume=%d deadband=%.3f climbMax=%.3f "
            "sinkAlarmEnabled=%d sinkAlarm=%.3f\n"
            "audio: toneMin=%d toneMax=%d sinkTone=%d strongSink=%.3f hysteresis=%.3f "
            "periodMin=%d periodMax=%d\n"
            "audio: weakLift=%d altitudeAlert=%d altitudeLimit=%.3f altitudeMargin=%.3f "
            "pitchProfile=%s curveType=%s\n"
            "durum: baroOk=%d imuOk=%d imuCalibrated=%d imuFusionActive=%d "
            "outputReady=%d imuCalibrationStatus=%u measurementSequence=%lu\n"
            "\n=== GECMIS LOG (kayit anindaki degerler) ===\n",
            mode, active.fusion.compFilterAlpha, active.fusion.kfAccelVar,
            active.fusion.kfAccelBiasVar, active.fusion.kfBaroVar, active.fusion.kAdaptFactor,
            TunablesStore::filterOutputTau(active.fusion.filterMode),
            VarioTuning::BARO_PRESSURE_LPF_TAU_S,
            (unsigned long)VarioTuning::BARO_REGRESSION_WINDOW_MS,
            (unsigned)VarioTuning::BARO_REGRESSION_MIN_SAMPLES, VarioTuning::KF_BIAS_LIMIT_MPS2,
            VarioTuning::KF_BARO_VAR_FLOOR, (int)VarioTuning::USE_BARO_REGRESSION_OUTPUT,
            active.fusion.qnhHpa, (int)TunablesStore::imuFusionEnabled(), (int)active.audio.enabled,
            active.audio.volume, active.audio.climbDeadbandMps, active.audio.climbMaxMps,
            (int)active.audio.sinkAlarmEnabled, active.audio.sinkAlarmMps, active.audio.toneMinHz,
            active.audio.toneMaxHz, active.audio.sinkToneHz, active.audio.strongSinkMps,
            active.audio.hysteresisMps, active.audio.periodMinMs, active.audio.periodMaxMs,
            (int)active.audio.weakLift, (int)active.audio.altitudeAlertEnabled,
            active.audio.altitudeLimitM, active.audio.altitudeWarningMarginM, pitch, curve,
            (int)state.baroOk, (int)state.imuOk, (int)state.imuCalibrated,
            (int)state.imuFusionActive, (int)state.outputReady,
            (unsigned)state.imuCalibrationStatus, (unsigned long)state.sampleSequence);
        if (length < 0 || (size_t)length >= sizeof(current))
            return fail("log_snapshot_too_large");
        const String history = DebugLog::snapshot();
        String text = current;
        text += history;
        if (text.length() != (size_t)length + history.length())
            return fail("out_of_memory");
        if (!cJSON_AddStringToObject(result.get(), "text", text.c_str()))
            return fail("out_of_memory");
    } else if (!strcmp(cmd, "getTrend")) {
        if (!allowed(params, "|since||limit|"))
            return fail("unknown_param");
        double since = 0, limit = 30;
        if ((cJSON_HasObjectItem(params, "since") &&
             !integer(params, "since", since, 0, 4294967295.0)) ||
            (cJSON_HasObjectItem(params, "limit") && !integer(params, "limit", limit, 1, 100)))
            return fail("invalid_params");
        std::unique_ptr<TrendPoint[]> points(new (std::nothrow) TrendPoint[(size_t)limit]);
        if (!points)
            return fail("out_of_memory");
        bool more = false;
        const size_t n = TrendBuffer::page((uint32_t)since, points.get(), (size_t)limit, more);
        cJSON* list = cJSON_AddArrayToObject(result.get(), "points");
        uint32_t next = (uint32_t)since;
        for (size_t i = 0; i < n; ++i) {
            const TrendPoint& p = points[i];
            const double values[] = {(double)p.tMs, p.altitudeM, p.varioMps, p.pressurePa};
            cJSON_AddItemToArray(list, cJSON_CreateDoubleArray(values, 4));
            next = p.tMs;
        }
        cJSON_AddNumberToObject(result.get(), "nextSince", next);
        cJSON_AddBoolToObject(result.get(), "hasMore", more);
        cJSON_AddNumberToObject(result.get(), "capacity", (double)TrendBuffer::capacity());
    } else
        return fail("unknown_command");

    cJSON_AddBoolToObject(reply.get(), "ok", true);
    cJSON_AddItemToObject(reply.get(), "result", result.release());
    return print(reply.get());
}
