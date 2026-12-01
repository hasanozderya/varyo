#pragma once
#include "shared_state.h"

#include <stddef.h>
#include <stdint.h>

// BLE legacy OpenDroneID transport. All untrusted data is length checked before
// calling the upstream codec. No allocations and no radio operations here.
namespace RemoteId {
constexpr size_t MAX_TARGETS = 16, MESSAGE_BYTES = 25, AD_BYTES = 31;
constexpr uint32_t POSITION_TTL_MS = 10000, TARGET_TTL_MS = 30000;
constexpr size_t RECORD_BYTES = 70, FRAME_BYTES = 20, FRAGMENTS = 5;
struct Settings {
    bool receive = true;
    bool transmit = false;
    uint8_t aircraftType = 6; // Glider; never silently advertise as a multirotor.
    bool proximityAlerts = true;
    uint16_t distanceM = 500, verticalM = 100;
};
struct Target {
    bool used = false, identified = false, location = false;
    uint8_t address[6]{}, addressType = 0, idType = 0, aircraftType = 0, status = 0;
    uint8_t id[20]{};
    int8_t rssi = -127;
    double latitude = 0, longitude = 0;
    float baroM = -1000, geoM = -1000, heightM = -1000;
    float speedMps = 255, direction = 361, verticalMps = 63;
    float timestamp = 65535;
    uint8_t heightReference = 0;
    uint32_t seenMs = 0, locationMs = 0;
};
class Tracker {
  public:
    bool ingest(const uint8_t address[6], uint8_t addressType, int8_t rssi, const uint8_t* ad,
                size_t length, uint32_t nowMs, uint32_t utcSeconds = 0);
    void expire(uint32_t nowMs);
    void clear();
    const Target* at(size_t slot, uint32_t nowMs) const;

  private:
    Target targets_[MAX_TARGETS]{};
    bool message(Target& candidate, const uint8_t* data, size_t length, uint32_t nowMs,
                 uint32_t utcSeconds);
};
bool validSettings(const Settings& settings);
bool validPosition(const Target& target, uint32_t nowMs);
float pressureAltitude(float pressurePa);
double distanceM(double lat1, double lon1, double lat2, double lon2);
// Returns false if either altitude is unknown. Uses the SAME pressure reference.
bool nearby(const Target& target, const GpsState& gps, const VarioState& vario,
            const Settings& settings, uint32_t nowMs, double& horizontal, float& vertical);
// UTC, position and altitude validity are independent. No stale fix is emitted.
bool advertisement(uint8_t kind, uint8_t counter, const uint8_t sessionId[20], uint8_t aircraftType,
                   const GpsState& gps, const VarioState& vario, uint32_t nowMs,
                   uint8_t out[AD_BYTES]);
void encodeRecord(const Target& target, uint32_t nowMs, uint8_t out[RECORD_BYTES]);
void encodeFrame(const uint8_t record[RECORD_BYTES], uint8_t slot, uint16_t sequence,
                 uint8_t fragment, uint8_t out[FRAME_BYTES]);
} // namespace RemoteId
