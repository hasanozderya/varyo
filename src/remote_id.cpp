#include "remote_id.h"

#include "vendor/opendroneid/opendroneid.h"

#include <math.h>
#include <string.h>

#include <algorithm>

namespace RemoteId {
bool validSettings(const Settings& s) {
    return s.aircraftType >= 1 && s.aircraftType <= 15 && s.distanceM >= 50 &&
           s.distanceM <= 5000 && s.verticalM >= 20 && s.verticalM <= 1000;
}
bool validPosition(const Target& t, uint32_t nowMs) {
    return t.used && t.location && (uint32_t)(nowMs - t.locationMs) < POSITION_TTL_MS;
}
float pressureAltitude(float p) {
    return isfinite(p) && p >= 20000 && p <= 120000
               ? 44330.0f * (1.0f - powf(p / 101325.0f, 0.190295f))
               : NAN;
}
double distanceM(double lat1, double lon1, double lat2, double lon2) {
    constexpr double radians = 0.017453292519943295;
    const double a = sin((lat2 - lat1) * radians / 2), b = sin((lon2 - lon1) * radians / 2);
    const double h = a * a + cos(lat1 * radians) * cos(lat2 * radians) * b * b;
    return 12742000.0 * asin(sqrt(std::min(1.0, std::max(0.0, h))));
}
bool nearby(const Target& t, const GpsState& g, const VarioState& v, const Settings& s,
            uint32_t now, double& horizontal, float& vertical) {
    horizontal = NAN;
    vertical = NAN;
    if (!s.receive || !s.proximityAlerts || !validPosition(t, now) || !g.fix ||
        (uint32_t)(now - g.fixMs) >= 3000 || !v.outputReady || !v.baroOk ||
        (uint32_t)(now - v.baroSampleMs) >= 500 || t.status == ODID_STATUS_GROUND)
        return false;
    const float ours = pressureAltitude(v.pressurePa);
    if (!isfinite(ours) || !isfinite(t.baroM) || t.baroM == INV_ALT)
        return false;
    horizontal = distanceM(g.latitude, g.longitude, t.latitude, t.longitude);
    vertical = t.baroM - ours;
    return horizontal <= s.distanceM && fabsf(vertical) <= s.verticalM;
}
void Tracker::clear() {
    for (auto& t : targets_)
        t = Target{};
}
void Tracker::expire(uint32_t now) {
    for (auto& t : targets_)
        if (t.used && (uint32_t)(now - t.seenMs) >= TARGET_TTL_MS)
            t = Target{};
}
const Target* Tracker::at(size_t slot, uint32_t now) const {
    if (slot >= MAX_TARGETS || !targets_[slot].used ||
        (uint32_t)(now - targets_[slot].seenMs) >= TARGET_TTL_MS)
        return nullptr;
    return &targets_[slot];
}
bool Tracker::message(Target& t, const uint8_t* data, size_t len, uint32_t now, uint32_t utc) {
    if (!data || len < MESSAGE_BYTES || (data[0] & 15) > ODID_PROTOCOL_VERSION)
        return false;
    if ((data[0] >> 4) == ODID_MESSAGETYPE_PACKED) {
        if (len < 3 || data[1] != MESSAGE_BYTES || data[2] == 0 ||
            data[2] > ODID_PACK_MAX_MESSAGES || len != 3 + (size_t)data[2] * MESSAGE_BYTES)
            return false;
        // Validate into a copy so a malformed trailing message cannot partly update a target.
        Target candidate = t;
        bool accepted = false;
        for (size_t i = 0; i < data[2]; ++i) {
            const uint8_t* msg = data + 3 + i * MESSAGE_BYTES;
            const uint8_t type = msg[0] >> 4;
            if (type == ODID_MESSAGETYPE_PACKED || type > ODID_MESSAGETYPE_OPERATOR_ID ||
                (msg[0] & 15) > ODID_PROTOCOL_VERSION)
                return false;
            const bool decoded = message(candidate, msg, MESSAGE_BYTES, now, utc);
            if (!decoded &&
                (type == ODID_MESSAGETYPE_BASIC_ID || type == ODID_MESSAGETYPE_LOCATION))
                return false;
            accepted |= decoded;
        }
        if (accepted)
            t = candidate;
        return accepted;
    }
    if (len != MESSAGE_BYTES)
        return false;
    // Aligned storage also avoids reading past a 25-byte advertisement.
    ODID_Message_encoded encoded{};
    memcpy(encoded.rawData, data, MESSAGE_BYTES);
    if ((data[0] >> 4) == ODID_MESSAGETYPE_BASIC_ID) {
        ODID_BasicID_data id{};
        if (decodeBasicIDMessage(&id, &encoded.basicId) != ODID_SUCCESS ||
            id.IDType == ODID_IDTYPE_NONE)
            return false;
        // Prefer serial IDs if a transmitter alternates two Basic ID messages.
        if (!t.identified || id.IDType == ODID_IDTYPE_SERIAL_NUMBER ||
            t.idType != ODID_IDTYPE_SERIAL_NUMBER) {
            memcpy(t.id, id.UASID, 20);
            t.idType = (uint8_t)id.IDType;
            t.aircraftType = (uint8_t)id.UAType;
            t.identified = true;
        }
        return true;
    }
    if ((data[0] >> 4) != ODID_MESSAGETYPE_LOCATION)
        return false;
    ODID_Location_data loc{};
    if (decodeLocationMessage(&loc, &encoded.location) != ODID_SUCCESS || !isfinite(loc.Latitude) ||
        !isfinite(loc.Longitude) || fabs(loc.Latitude) > 90 || fabs(loc.Longitude) > 180)
        return false;
    if (loc.Latitude == 0 && loc.Longitude == 0) {
        t.location = false;
        return true;
    }
    if (loc.TimeStamp != INV_TIMESTAMP && utc) {
        float delta = (float)(utc % 3600) - loc.TimeStamp;
        if (delta > 1800)
            delta -= 3600;
        if (delta < -1800)
            delta += 3600;
        if (delta >= 10 || delta < -5)
            return false;
    }
    const bool changedTime =
        !t.location || loc.TimeStamp == INV_TIMESTAMP || loc.TimeStamp != t.timestamp;
    t.latitude = loc.Latitude;
    t.longitude = loc.Longitude;
    t.baroM = loc.AltitudeBaro;
    t.geoM = loc.AltitudeGeo;
    t.heightM = loc.Height;
    t.heightReference = (uint8_t)loc.HeightType;
    t.speedMps = loc.SpeedHorizontal;
    t.direction = loc.Direction;
    t.verticalMps = loc.SpeedVertical;
    t.status = (uint8_t)loc.Status;
    t.timestamp = loc.TimeStamp;
    t.location = true;
    if (changedTime)
        t.locationMs = now;
    return true;
}
bool Tracker::ingest(const uint8_t address[6], uint8_t addressType, int8_t rssi, const uint8_t* ad,
                     size_t len, uint32_t now, uint32_t utc) {
    if (!ad || !address || len > 255)
        return false;
    // A full TLV pass precedes decoding, including unrelated trailing elements.
    const uint8_t* rid = nullptr;
    size_t ridLen = 0;
    for (size_t offset = 0; offset < len;) {
        const size_t n = ad[offset];
        if (n == 0)
            break;
        if (n > len - offset - 1)
            return false;
        if (n >= 5 && ad[offset + 1] == 0x16 && ad[offset + 2] == 0xFA && ad[offset + 3] == 0xFF &&
            ad[offset + 4] == 0x0D) {
            if (rid)
                return false; // Ambiguous duplicate service data.
            rid = ad + offset + 6;
            ridLen = n - 5;
        }
        offset += n + 1;
    }
    if (!rid || ridLen < MESSAGE_BYTES)
        return false;
    expire(now);
    Target* selected = nullptr;
    Target* unused = nullptr;
    Target* oldest = nullptr;
    for (auto& t : targets_) {
        if (t.used && t.addressType == addressType && !memcmp(t.address, address, 6))
            selected = &t;
        if (!t.used && !unused)
            unused = &t;
        if (t.used && (!oldest || (uint32_t)(now - t.seenMs) > (uint32_t)(now - oldest->seenMs)))
            oldest = &t;
    }
    Target candidate = selected ? *selected : Target{};
    if (!message(candidate, rid, ridLen, now, utc))
        return false;
    if (!selected)
        selected = unused ? unused : oldest;
    candidate.used = true;
    memcpy(candidate.address, address, 6);
    candidate.addressType = addressType;
    candidate.rssi = rssi;
    candidate.seenMs = now;
    *selected = candidate;
    return true;
}
bool advertisement(uint8_t kind, uint8_t counter, const uint8_t sessionId[20], uint8_t aircraftType,
                   const GpsState& gps, const VarioState& v, uint32_t now, uint8_t out[AD_BYTES]) {
    if (!out || !sessionId || !gps.fix || (uint32_t)(now - gps.fixMs) >= 3000 ||
        !isfinite(gps.latitude) || !isfinite(gps.longitude) || fabs(gps.latitude) > 90 ||
        fabs(gps.longitude) > 180 || (gps.latitude == 0 && gps.longitude == 0) ||
        aircraftType < 1 || aircraftType > 15 || kind > 2)
        return false;
    ODID_Message_encoded msg{};
    int rc = ODID_FAIL;
    if (kind == 0) {
        ODID_BasicID_data id{};
        odid_initBasicIDData(&id);
        id.IDType = ODID_IDTYPE_SPECIFIC_SESSION_ID;
        id.UAType = (ODID_uatype_t)aircraftType;
        memcpy(id.UASID, sessionId, 20);
        rc = encodeBasicIDMessage(&msg.basicId, &id);
    } else if (kind == 1) {
        ODID_Location_data loc{};
        odid_initLocationData(&loc);
        loc.Latitude = gps.latitude;
        loc.Longitude = gps.longitude;
        loc.Status = v.flightMode == 2                          ? ODID_STATUS_AIRBORNE
                     : (v.flightMode == 1 || v.flightMode == 3) ? ODID_STATUS_GROUND
                                                                : ODID_STATUS_UNDECLARED;
        if (gps.motionValid && (uint32_t)(now - gps.motionMs) < 3000 && isfinite(gps.speedMps) &&
            isfinite(gps.courseDeg) && gps.speedMps >= 0 && gps.courseDeg >= 0 &&
            gps.courseDeg < 360) {
            loc.SpeedHorizontal = std::min(gps.speedMps, MAX_SPEED_H);
            loc.Direction = gps.courseDeg;
        }
        if (v.baroOk && (uint32_t)(now - v.baroSampleMs) < 500) {
            const float altitude = pressureAltitude(v.pressurePa);
            if (isfinite(altitude))
                loc.AltitudeBaro = altitude;
        }
        // GGA altitude is MSL, NOT WGS84 ellipsoid height. Never substitute it.
        if (gps.geoidValid && gps.altitudeValid && (uint32_t)(now - gps.altitudeMs) < 3000 &&
            (uint32_t)(now - gps.geoidMs) < 3000 && isfinite(gps.altitudeM + gps.geoidSeparationM))
            loc.AltitudeGeo = gps.altitudeM + gps.geoidSeparationM;
        if (v.outputReady && (uint32_t)(now - v.updatedMs) < 500 && isfinite(v.climbRateMps))
            loc.SpeedVertical =
                std::min((float)MAX_SPEED_V, std::max((float)MIN_SPEED_V, v.climbRateMps));
        if (gps.utcValid && (uint32_t)(now - gps.utcSampleMs) < 3000)
            loc.TimeStamp = (float)((gps.utcSeconds + (now - gps.utcSampleMs) / 1000) % 3600);
        rc = encodeLocationMessage(&msg.location, &loc);
    } else {
        ODID_SelfID_data self{};
        odid_initSelfIDData(&self);
        strncpy(self.Desc,
                aircraftType == 6    ? "CREWED PARAGLIDER"
                : aircraftType == 11 ? "CREWED PARACHUTE VARIO"
                                     : "EXPERIMENTAL VARIO",
                ODID_STR_SIZE);
        rc = encodeSelfIDMessage(&msg.selfId, &self);
    }
    if (rc != ODID_SUCCESS)
        return false;
    const uint8_t header[] = {30, 0x16, 0xFA, 0xFF, 0x0D, counter};
    memcpy(out, header, sizeof(header));
    memcpy(out + 6, msg.rawData, MESSAGE_BYTES);
    return true;
}
static void u16(uint8_t* out, uint16_t n) {
    out[0] = (uint8_t)n;
    out[1] = (uint8_t)(n >> 8);
}
static void i32(uint8_t* out, int32_t n) {
    const uint32_t u = (uint32_t)n;
    for (size_t i = 0; i < 4; ++i)
        out[i] = (uint8_t)(u >> (8 * i));
}
static void f32(uint8_t* out, float f) {
    uint32_t n;
    memcpy(&n, &f, 4);
    i32(out, (int32_t)n);
}
void encodeRecord(const Target& t, uint32_t now, uint8_t out[RECORD_BYTES]) {
    memset(out, 0, RECORD_BYTES);
    memcpy(out, t.address, 6);
    out[6] = t.idType;
    out[7] = t.aircraftType;
    out[8] = t.status;
    out[9] = (uint8_t)t.rssi;
    u16(out + 10, (uint16_t)std::min((uint32_t)65535, now - t.seenMs));
    u16(out + 12, (uint16_t)std::min((uint32_t)65535, now - t.locationMs));
    out[14] = (t.identified ? 1 : 0) | (validPosition(t, now) ? 2 : 0);
    out[15] = t.heightReference;
    i32(out + 16, (int32_t)lround(t.latitude * 1e7));
    i32(out + 20, (int32_t)lround(t.longitude * 1e7));
    f32(out + 24, t.baroM);
    f32(out + 28, t.geoM);
    f32(out + 32, t.heightM);
    f32(out + 36, t.speedMps);
    f32(out + 40, t.direction);
    f32(out + 44, t.verticalMps);
    memcpy(out + 48, t.id, 20);
    out[68] = t.addressType;
}
void encodeFrame(const uint8_t record[RECORD_BYTES], uint8_t slot, uint16_t seq, uint8_t fragment,
                 uint8_t out[FRAME_BYTES]) {
    memset(out, 0, FRAME_BYTES);
    out[0] = 1;
    out[1] = slot;
    u16(out + 2, seq);
    out[4] = fragment;
    out[5] = FRAGMENTS;
    if (fragment < FRAGMENTS)
        memcpy(out + 6, record + (size_t)fragment * 14, 14);
}
} // namespace RemoteId
