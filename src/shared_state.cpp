#include "shared_state.h"

namespace {
portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
VarioState s_state;
GpsState s_gps;
GpsState s_phoneGps;
BleLinkState s_link;
} // namespace

void SharedState::init() {
    portENTER_CRITICAL(&s_mux);
    s_state = VarioState{};
    s_gps = GpsState{};
    s_phoneGps = GpsState{};
    s_link = BleLinkState{};
    portEXIT_CRITICAL(&s_mux);
}

void SharedState::writeLink(const BleLinkState& link) {
    portENTER_CRITICAL(&s_mux);
    s_link = link;
    portEXIT_CRITICAL(&s_mux);
}

BleLinkState SharedState::readLink() {
    portENTER_CRITICAL(&s_mux);
    const BleLinkState link = s_link;
    portEXIT_CRITICAL(&s_mux);
    return link;
}

VarioState SharedState::readFresh(uint32_t nowMs) {
    VarioState s = read();
    if (!s.sampleSequence || (uint32_t)(nowMs - s.updatedMs) >= 500) {
        s.outputReady = s.baroOk = s.imuOk = s.imuFusionActive = s.groundStable = false;
        s.audioReady = false;
    }
    if ((uint32_t)(nowMs - s.baroSampleMs) >= 500) {
        s.outputReady = s.baroOk = false;
        s.audioReady = false;
    }
    if ((uint32_t)(nowMs - s.imuSampleMs) >= 200) {
        s.imuOk = s.imuFusionActive = s.groundStable = false;
        s.audioReady = false;
    }
    return s;
}

void SharedState::writeGps(const GpsState& gps) {
    portENTER_CRITICAL(&s_mux);
    s_gps = gps;
    portEXIT_CRITICAL(&s_mux);
}

void SharedState::writePhoneGps(const GpsState& gps) {
    portENTER_CRITICAL(&s_mux);
    s_phoneGps = gps;
    portEXIT_CRITICAL(&s_mux);
}

GpsState SharedState::readGps(uint32_t nowMs) {
    GpsState hardwareGps, phoneGps;
    portENTER_CRITICAL(&s_mux);
    hardwareGps = s_gps;
    phoneGps = s_phoneGps;
    portEXIT_CRITICAL(&s_mux);
    hardwareGps.fix = hardwareGps.fix && (uint32_t)(nowMs - hardwareGps.fixMs) < 3000;
    hardwareGps.motionValid = hardwareGps.fix && hardwareGps.motionValid &&
                              (uint32_t)(nowMs - hardwareGps.motionMs) < 3000;
    hardwareGps.altitudeValid = hardwareGps.fix && hardwareGps.altitudeValid &&
                                (uint32_t)(nowMs - hardwareGps.altitudeMs) < 3000;
    hardwareGps.utcValid =
        hardwareGps.utcValid && (uint32_t)(nowMs - hardwareGps.utcSampleMs) < 3000;
    hardwareGps.geoidValid =
        hardwareGps.fix && hardwareGps.geoidValid && (uint32_t)(nowMs - hardwareGps.geoidMs) < 3000;
    if (hardwareGps.fix)
        return hardwareGps;

    phoneGps.fix = phoneGps.fix && (uint32_t)(nowMs - phoneGps.fixMs) < 5000;
    phoneGps.motionValid =
        phoneGps.fix && phoneGps.motionValid && (uint32_t)(nowMs - phoneGps.motionMs) < 5000;
    phoneGps.altitudeValid =
        phoneGps.fix && phoneGps.altitudeValid && (uint32_t)(nowMs - phoneGps.altitudeMs) < 5000;
    phoneGps.utcValid = phoneGps.utcValid && (uint32_t)(nowMs - phoneGps.utcSampleMs) < 5000;
    phoneGps.geoidValid =
        phoneGps.fix && phoneGps.geoidValid && (uint32_t)(nowMs - phoneGps.geoidMs) < 5000;
    return phoneGps;
}

void SharedState::write(const VarioState& s) {
    portENTER_CRITICAL(&s_mux);
    s_state = s;
    portEXIT_CRITICAL(&s_mux);
}

VarioState SharedState::read() {
    VarioState copy;
    portENTER_CRITICAL(&s_mux);
    copy = s_state;
    portEXIT_CRITICAL(&s_mux);
    return copy;
}
