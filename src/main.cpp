#include "audio_output.h"
#include "ble_task.h"
#include "config.h"
#include "debug_log.h"
#include "gps_ui_task.h"
#include "i2c_bus.h"
#include "imus/imu.h"
#include "maintenance_task.h"
#include "power_control.h"
#include "remote_id_store.h"
#include "shared_state.h"
#include "tunables.h"
#include "vario_task.h"

#include <Arduino.h>
#include <time.h>

// Task priorities: all kept well below the range ESP-IDF system tasks
// use internally, but the vario task has a clear edge over UI/BLE so
// GPS/OLED/BLE work can
// never starve the real-time sensor-fusion+audio loop.
namespace {
constexpr UBaseType_t VARIO_TASK_PRIORITY = 5;
constexpr UBaseType_t UI_TASK_PRIORITY = 2;
constexpr UBaseType_t BLE_TASK_PRIORITY = 1;
// Stack sizes are in BYTES (ESP-IDF's xTaskCreate convention, which
// Arduino-ESP32's xTaskCreatePinnedToCore inherits — NOT words as in
// vanilla FreeRTOS).
constexpr uint32_t VARIO_TASK_STACK = 4096;
constexpr uint32_t UI_TASK_STACK = 8192; // TinyGPS++ + U8g2 + snprintf headroom
constexpr uint32_t BLE_TASK_STACK = 8192;
} // namespace

void setup() {
    Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
    // Native USB-CDC: host baglantisi beklenmedik sekilde kesilirse
    // (host FIFO'yu bosaltmayi birakirsa) Serial.print()/write()'in
    // suresiz bloklamasini engelle. DebugLog artik Serial'e sadece
    // ble_task'tan (dusuk oncelikli, non-blocking kontrolluyle)
    // yaziyor olsa da, bu Core 1'i (UI/GPS ile paylasilan) her ihtimale
    // karsi tam korur. Arduino-ESP32 core v2.0.14+ / v3.x'te mevcut.
    Serial.setTxTimeoutMs(0);
#endif
    // Start sensors immediately; opening in flight must not wait for USB.

    setenv("TZ", "UTC0", 1);
    tzset();
    I2CBus::begin();
    SharedState::init();
    TunablesStore::init();
    RemoteIdStore::init();
    DebugLog::init();
    if (TunablesStore::strongSinkDisabledOnLoad())
        DebugLog::log("Audio: strong sink alarm disabled; incompatible with fixed sink threshold\n");
    PowerControl::begin();
    Imu::initStorage();
    if (!AudioOutput::begin())
        DebugLog::log("Audio: task allocation failed; no speaker output\n");

    const BaseType_t varioCreated =
        xTaskCreatePinnedToCore(varioTaskFunc, "VarioTask", VARIO_TASK_STACK, nullptr,
                                VARIO_TASK_PRIORITY, nullptr, 0 /* Core 0 */);
    if (varioCreated != pdPASS)
        abort();
    const BaseType_t uiCreated = xTaskCreatePinnedToCore(
        uiTaskFunc, "UiTask", UI_TASK_STACK, nullptr, UI_TASK_PRIORITY, nullptr, 1 /* Core 1 */);
    if (uiCreated != pdPASS)
        abort();
    const BaseType_t maintenanceCreated =
        xTaskCreatePinnedToCore(maintenanceTaskFunc, "Maintenance", 8192, nullptr, 1, nullptr, 1);
    if (maintenanceCreated != pdPASS)
        abort();
    const BaseType_t bleCreated =
        xTaskCreatePinnedToCore(bleTaskFunc, "BleTask", BLE_TASK_STACK, nullptr, BLE_TASK_PRIORITY,
                                nullptr, 1 /* Core 1 */);
    if (bleCreated != pdPASS)
        abort();
}

void loop() {
    // All real work happens in the pinned tasks above — put
    // Arduino's own loop task to sleep indefinitely instead of
    // busy-polling an empty loop.
    vTaskDelay(portMAX_DELAY);
}
