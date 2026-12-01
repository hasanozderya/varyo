#pragma once
#include "remote_id.h"
namespace RemoteIdStore {
struct Status {
    bool scanning = false, broadcasting = false, storageOk = false, gpsReady = false;
    int scanError = 0, broadcastError = 0;
    uint32_t packets = 0, dropped = 0, updatedMs = 0;
    uint8_t targets = 0, nearby = 0;
    float nearestM = -1;
    char identity[17]{};
};
void init();
RemoteId::Settings settings();
bool write(const RemoteId::Settings& value);
Status status();
void publish(const RemoteId::Tracker& tracker, const Status& status, uint32_t nowMs);
bool target(size_t slot, uint32_t nowMs, RemoteId::Target& out);
} // namespace RemoteIdStore
