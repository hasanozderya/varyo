#include "maintenance_task.h"

#include "debug_log.h"
#include "imus/imu.h"
#include "power_control.h"
#include "power_sequence.h"
#include "shared_state.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

void maintenanceTaskFunc(void*) {
    uint32_t lastLogMs = 0;
    uint32_t lastBiasWarningMs = 0;
    for (;;) {
        Imu::serviceStorage();
        if (PowerControl::requested()) {
            Imu::serviceStorage();
            PowerControl::acknowledge(PowerSequence::StorageReady);
            PowerControl::waitForCancellation();
        }
        const uint32_t nowMs = millis();
        if ((uint32_t)(nowMs - lastLogMs) >= 1000) {
            lastLogMs = nowMs;
            const VarioState s = SharedState::readFresh(nowMs);
            if (s.imuFusionActive && fabsf(s.kalmanAccelBias) >= 0.45f &&
                (lastBiasWarningMs == 0 || (uint32_t)(nowMs - lastBiasWarningMs) >= 10000)) {
                lastBiasWarningMs = nowMs;
                DebugLog::logf("[vario-warning] accel bias near limit: %.3f m/s2; inspect "
                               "calibration, mounting and vibration\n",
                               s.kalmanAccelBias);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
