#include "remote_id_store.h"

#include <freertos/semphr.h>
#include <Preferences.h>
#include <string.h>

namespace {
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t writer = nullptr;
Preferences prefs;
bool available = false;
RemoteId::Settings current;
RemoteIdStore::Status currentStatus;
RemoteId::Target targets[RemoteId::MAX_TARGETS];
// Explicit bytes avoid padding, native bool representations and migration hazards.
void record(const RemoteId::Settings& s, uint8_t out[12]) {
    memset(out, 0, 12);
    out[0] = 1;
    out[1] = s.receive;
    out[2] = s.transmit;
    out[3] = s.aircraftType;
    out[4] = s.proximityAlerts;
    out[5] = (uint8_t)s.distanceM;
    out[6] = (uint8_t)(s.distanceM >> 8);
    out[7] = (uint8_t)s.verticalM;
    out[8] = (uint8_t)(s.verticalM >> 8);
    uint8_t crc = 0xA5;
    for (size_t i = 0; i < 11; ++i)
        crc = (uint8_t)((crc * 33) ^ out[i]);
    out[11] = crc;
}
bool persist(const RemoteId::Settings& s) {
    // Publishing is explicitly armed for this boot only. A reset or failed
    // verification cannot silently start broadcasting our position.
    auto saved = s;
    saved.transmit = false;
    uint8_t bytes[12], readback[12]{};
    record(saved, bytes);
    return available && prefs.putBytes("remoteId", bytes, 12) == 12 &&
           prefs.getBytesLength("remoteId") == 12 &&
           prefs.getBytes("remoteId", readback, 12) == 12 && !memcmp(bytes, readback, 12);
}
} // namespace
void RemoteIdStore::init() {
    writer = xSemaphoreCreateMutex();
    configASSERT(writer != nullptr);
    available = prefs.begin("vario", false);
    current = RemoteId::Settings{};
    currentStatus = {};
    for (auto& t : targets)
        t = RemoteId::Target{};
    uint8_t saved[12]{};
    bool loaded = false;
    if (available && prefs.getBytesLength("remoteId") == 12 &&
        prefs.getBytes("remoteId", saved, 12) == 12 && saved[0] == 1 && saved[1] <= 1 &&
        saved[2] <= 1 && saved[4] <= 1 && saved[9] == 0 && saved[10] == 0) {
        RemoteId::Settings s;
        s.receive = saved[1];
        s.transmit = saved[2];
        s.aircraftType = saved[3];
        s.proximityAlerts = saved[4];
        s.distanceM = (uint16_t)(saved[5] | (saved[6] << 8));
        s.verticalM = (uint16_t)(saved[7] | (saved[8] << 8));
        uint8_t checked[12];
        record(s, checked);
        if (RemoteId::validSettings(s) && !memcmp(saved, checked, 12)) {
            current = s;
            loaded = true;
        }
    }
    currentStatus.storageOk = loaded || persist(current);
    current.transmit = false;
}
RemoteId::Settings RemoteIdStore::settings() {
    portENTER_CRITICAL(&mux);
    auto s = current;
    portEXIT_CRITICAL(&mux);
    return s;
}
bool RemoteIdStore::write(const RemoteId::Settings& s) {
    if (!RemoteId::validSettings(s) || !writer ||
        xSemaphoreTake(writer, pdMS_TO_TICKS(1000)) != pdTRUE)
        return false;
    const bool ok = persist(s);
    portENTER_CRITICAL(&mux);
    currentStatus.storageOk = ok;
    if (ok)
        current = s;
    portEXIT_CRITICAL(&mux);
    xSemaphoreGive(writer);
    return ok;
}
RemoteIdStore::Status RemoteIdStore::status() {
    portENTER_CRITICAL(&mux);
    auto s = currentStatus;
    portEXIT_CRITICAL(&mux);
    return s;
}
void RemoteIdStore::publish(const RemoteId::Tracker& tracker, const Status& s, uint32_t now) {
    // Called on the BLE task; only copy into the short cross-core critical section.
    for (size_t i = 0; i < RemoteId::MAX_TARGETS; ++i) {
        const auto* t = tracker.at(i, now);
        portENTER_CRITICAL(&mux);
        targets[i] = t ? *t : RemoteId::Target{};
        portEXIT_CRITICAL(&mux);
    }
    portENTER_CRITICAL(&mux);
    const bool storageOk = currentStatus.storageOk;
    currentStatus = s;
    currentStatus.storageOk = storageOk;
    portEXIT_CRITICAL(&mux);
}
bool RemoteIdStore::target(size_t slot, uint32_t now, RemoteId::Target& out) {
    if (slot >= RemoteId::MAX_TARGETS)
        return false;
    portENTER_CRITICAL(&mux);
    out = targets[slot];
    portEXIT_CRITICAL(&mux);
    return out.used && (uint32_t)(now - out.seenMs) < RemoteId::TARGET_TTL_MS;
}
