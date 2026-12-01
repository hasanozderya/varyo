#pragma once
#include <stdint.h>
class BLEAdvertising;
class BLECharacteristic;
class BLEServer;
namespace RemoteIdRadio {
void begin(BLEAdvertising* advertising);
void service(bool connected, uint32_t nowMs);
// One 20-byte frame per loop; failed submissions retry without advancing.
void notify(BLEServer* server, BLECharacteristic* characteristic, bool enabled, uint32_t nowMs);
void controlFrame(uint32_t nowMs, uint8_t out[20]);
const char* sessionIdentity();
} // namespace RemoteIdRadio
