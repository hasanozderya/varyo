#include "remote_id_radio.h"

#include "ble_protocol.h"
#include "remote_id_store.h"

#include <BLEAdvertising.h>
#include <BLECharacteristic.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <esp_random.h>
#include <freertos/queue.h>
#include <stdio.h>
#include <string.h>

#include <atomic>
#if defined(CONFIG_NIMBLE_ENABLED)
    #include <host/ble_gap.h>
    #include <host/ble_hs.h>
#endif

namespace {
struct Received {
    uint8_t address[6], addressType, length;
    int8_t rssi;
    uint32_t ms;
    uint8_t data[255];
};
QueueHandle_t incoming = nullptr;
std::atomic<uint32_t> dropped{0};
RemoteId::Tracker tracker;
RemoteIdStore::Status status;
BLEAdvertising* advertiser = nullptr;
BLEAdvertisementData discoveryData, discoveryResponse;
uint8_t sessionId[20]{};
char identity[40]{};
uint32_t lastScanAttempt = 0, lastPublish = 0, lastAdvert = 0;
uint32_t lastBroadcastMs = 0;
bool hasBroadcast = false;
bool scanAttempted = false, advertised = false, previousConnected = false, broadcastingSlot = false;
uint8_t lastPhase = 255, counters[3]{};
uint8_t ownAddress[6]{};

#if defined(CONFIG_NIMBLE_ENABLED)
int scanEvent(ble_gap_event* event, void*) {
    if (event->type != BLE_GAP_EVENT_DISC || !incoming)
        return 0;
    const auto& d = event->disc;
    if (!memcmp(d.addr.val, ownAddress, 6) || !d.data || d.length_data < 31)
        return 0;
    bool rid = false;
    for (size_t offset = 0; offset < d.length_data;) {
        const size_t n = d.data[offset];
        if (!n || n > d.length_data - offset - 1)
            break;
        if (n >= 30 && d.data[offset + 1] == 0x16 && d.data[offset + 2] == 0xFA &&
            d.data[offset + 3] == 0xFF && d.data[offset + 4] == 0x0D) {
            rid = true;
            break;
        }
        offset += n + 1;
    }
    if (!rid)
        return 0;
    Received packet{};
    memcpy(packet.address, d.addr.val, 6);
    packet.addressType = d.addr.type;
    packet.rssi = d.rssi;
    packet.length = d.length_data;
    packet.ms = millis();
    memcpy(packet.data, d.data, d.length_data);
    if (xQueueSend(incoming, &packet, 0) != pdTRUE)
        ++dropped;
    return 0;
}
#endif
bool setDiscovery(bool online) {
    advertiser->stop();
    if (online)
        return true;
    advertiser->setAdvertisementType(BLE_GAP_CONN_MODE_UND);
    advertiser->setScanResponse(true);
    return advertiser->setAdvertisementData(discoveryData) &&
           advertiser->setScanResponseData(discoveryResponse) && advertiser->start();
}
bool send(BLEServer* server, BLECharacteristic* characteristic, const uint8_t packet[20]) {
#if defined(CONFIG_NIMBLE_ENABLED)
    os_mbuf* mbuf = ble_hs_mbuf_from_flat(packet, 20);
    return mbuf &&
           ble_gatts_notify_custom(server->getConnId(), characteristic->getHandle(), mbuf) == 0;
#else
    return esp_ble_gatts_send_indicate(server->getGattsIf(), server->getConnId(),
                                       characteristic->getHandle(), 20,
                                       const_cast<uint8_t*>(packet), false) == ESP_OK;
#endif
}
} // namespace
void RemoteIdRadio::begin(BLEAdvertising* adv) {
    advertiser = adv;
    incoming = xQueueCreate(8, sizeof(Received));
    configASSERT(incoming != nullptr);
    // Private/experimental namespace 225, followed by a per-boot session ID.
    sessionId[0] = 225;
    esp_fill_random(sessionId + 1, 19);
    strcpy(identity, "EXP-");
    for (size_t i = 1; i < 7; ++i)
        snprintf(identity + 4 + (i - 1) * 2, 3, "%02X", sessionId[i]);
    strncpy(status.identity, identity, sizeof(status.identity) - 1);
    discoveryData.setFlags(0x06);
    discoveryData.setCompleteServices(BLEUUID(BleProtocol::SERVICE_UUID));
    discoveryResponse.setName("Vario-BLE");
#if defined(CONFIG_NIMBLE_ENABLED)
    ble_hs_id_copy_addr(BLE_ADDR_PUBLIC, ownAddress, nullptr);
#endif
    setDiscovery(false);
    advertised = true;
}
const char* RemoteIdRadio::sessionIdentity() {
    return identity;
}
void RemoteIdRadio::service(bool online, uint32_t now) {
    const auto settings = RemoteIdStore::settings();
    const auto gps = SharedState::readGps(now);
    const auto vario = SharedState::readFresh(now);
    status.gpsReady = gps.fix;
#if defined(CONFIG_NIMBLE_ENABLED)
    if (!settings.receive) {
        if (ble_gap_disc_active())
            ble_gap_disc_cancel();
        status.scanError = 0;
        tracker.clear();
        xQueueReset(incoming);
        scanAttempted = false;
    } else if (!ble_gap_disc_active() &&
               (!scanAttempted || (uint32_t)(now - lastScanAttempt) >= 2000)) {
        lastScanAttempt = now;
        scanAttempted = true;
        ble_gap_disc_params params{};
        params.passive = 1;
        params.filter_duplicates = 0;
        params.itvl = 160;
        params.window = 80;
        uint8_t addressType = BLE_OWN_ADDR_PUBLIC;
        int rc = ble_hs_id_infer_auto(0, &addressType);
        if (!rc)
            rc = ble_gap_disc(addressType, BLE_HS_FOREVER, &params, scanEvent, nullptr);
        status.scanError = rc;
    }
    status.scanning = settings.receive && ble_gap_disc_active();
#else
    status.scanning = false;
    status.scanError = settings.receive ? -1 : 0;
#endif
    Received packet;
    // Bound callback work and BLE-task decoding. Old queue entries never become fresh targets.
    for (int i = 0; i < 4 && xQueueReceive(incoming, &packet, 0) == pdTRUE; ++i) {
        if (settings.receive && (uint32_t)(now - packet.ms) < 1000 &&
            tracker.ingest(packet.address, packet.addressType, packet.rssi, packet.data,
                           packet.length, packet.ms,
                           gps.utcValid ? gps.utcSeconds + (now - gps.utcSampleMs) / 1000 -
                                              (now - packet.ms) / 1000
                                        : 0))
            ++status.packets;
    }
    tracker.expire(now);
    status.dropped = dropped;
    const bool shouldBroadcast = settings.transmit && gps.fix;
    const uint8_t phase = (uint8_t)((now / 250) % 4);
    const bool needChange =
        !advertised || previousConnected != online ||
        (shouldBroadcast && (phase != lastPhase || (!status.broadcasting && broadcastingSlot))) ||
        (!shouldBroadcast && broadcastingSlot);
    if (needChange && (uint32_t)(now - lastAdvert) >= 50) {
        lastAdvert = now;
        previousConnected = online;
        advertised = true;
        lastPhase = phase;
        if (!shouldBroadcast || (!online && phase == 0)) {
            const bool ok = setDiscovery(online);
            broadcastingSlot = false;
            status.broadcastError = ok ? 0 : -1;
        } else {
            const uint8_t kind = phase == 1 ? 0 : phase == 3 ? 2 : 1;
            uint8_t bytes[31];
            const bool encoded = RemoteId::advertisement(
                kind, counters[kind]++, sessionId, settings.aircraftType, gps, vario, now, bytes);
            advertiser->stop();
            advertiser->setScanResponse(false);
            advertiser->setAdvertisementType(BLE_GAP_CONN_MODE_NON);
            BLEAdvertisementData data;
            if (encoded)
                data.addData((char*)bytes, sizeof(bytes));
            const bool ok =
                encoded && advertiser->setAdvertisementData(data) && advertiser->start();
            if (ok) {
                lastBroadcastMs = now;
                hasBroadcast = true;
            }
            broadcastingSlot = true;
            status.broadcastError = ok ? 0 : -1;
        }
    }
#if defined(CONFIG_NIMBLE_ENABLED)
    status.broadcasting = shouldBroadcast && hasBroadcast && !status.broadcastError &&
                          (uint32_t)(now - lastBroadcastMs) < 1500;
    // Preserve discoverability after controller reset or failed submission.
    if (!ble_gap_adv_active() && (!online || shouldBroadcast))
        advertised = false;
#else
    status.broadcasting = false;
#endif
    if ((uint32_t)(now - lastPublish) >= 200) {
        lastPublish = now;
        status.targets = status.nearby = 0;
        status.nearestM = -1;
        status.updatedMs = now;
        for (size_t i = 0; i < RemoteId::MAX_TARGETS; ++i)
            if (const auto* t = tracker.at(i, now)) {
                if (RemoteId::validPosition(*t, now)) {
                    ++status.targets;
                    if (gps.fix) {
                        const double d = RemoteId::distanceM(gps.latitude, gps.longitude,
                                                             t->latitude, t->longitude);
                        if (status.nearestM < 0 || d < status.nearestM)
                            status.nearestM = (float)d;
                    }
                }
                double horizontal;
                float vertical;
                if (RemoteId::nearby(*t, gps, vario, settings, now, horizontal, vertical))
                    ++status.nearby;
            }
        RemoteIdStore::publish(tracker, status, now);
    }
}
void RemoteIdRadio::controlFrame(uint32_t now, uint8_t out[20]) {
    memset(out, 0, 20);
    out[0] = 1;
    out[1] = 255;
    const auto s = RemoteIdStore::settings();
    const auto st = RemoteIdStore::status();
    out[6] = (s.receive ? 1 : 0) | (st.scanning ? 2 : 0) | (s.transmit ? 4 : 0) |
             (st.broadcasting ? 8 : 0) | (st.gpsReady ? 16 : 0) | (st.storageOk ? 32 : 0) |
             (s.proximityAlerts ? 64 : 0);
    out[7] = st.targets;
    out[8] = st.nearby;
    out[9] = s.aircraftType;
    const uint32_t stamp = now;
    memcpy(out + 10, &stamp, 4);
    out[14] = st.scanError ? 1 : 0;
    out[15] = st.broadcastError ? 1 : 0;
    out[16] = (uint8_t)s.distanceM;
    out[17] = (uint8_t)(s.distanceM >> 8);
    out[18] = (uint8_t)s.verticalM;
    out[19] = (uint8_t)(s.verticalM >> 8);
}
void RemoteIdRadio::notify(BLEServer* server, BLECharacteristic* characteristic, bool enabled,
                           uint32_t now) {
    static bool previouslyEnabled = false;
    static uint32_t controlMs = 0, sweepMs = 0;
    static uint16_t sequence = 0;
    static uint8_t slot = 0, fragment = 0, record[RemoteId::RECORD_BYTES];
    if (!enabled) {
        previouslyEnabled = false;
        slot = fragment = 0;
        return;
    }
    uint8_t frame[20];
    if (!previouslyEnabled || (uint32_t)(now - controlMs) >= 1000) {
        controlFrame(now, frame);
        characteristic->setValue(frame, 20);
        if (send(server, characteristic, frame)) {
            controlMs = now;
            previouslyEnabled = true;
        }
        return;
    }
    if (!RemoteIdStore::settings().receive) {
        slot = fragment = 0;
        return;
    }
    if (slot == 0 && fragment == 0 && (uint32_t)(now - sweepMs) < 1000)
        return;
    if (fragment == 0) {
        RemoteId::Target target;
        while (slot < RemoteId::MAX_TARGETS &&
               (!RemoteIdStore::target(slot, now, target) || !RemoteId::validPosition(target, now)))
            ++slot;
        if (slot >= RemoteId::MAX_TARGETS) {
            slot = 0;
            sweepMs = now;
            return;
        }
        RemoteId::encodeRecord(target, now, record);
        ++sequence;
    }
    RemoteId::encodeFrame(record, slot, sequence, fragment, frame);
    if (send(server, characteristic, frame) && ++fragment == RemoteId::FRAGMENTS) {
        fragment = 0;
        ++slot;
    }
}
