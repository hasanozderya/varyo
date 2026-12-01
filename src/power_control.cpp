#include "power_control.h"

#include "audio_output.h"
#include "debug_log.h"
#include "power_button.h"
#include "power_sequence.h"
#include "vario/sensor_supervisor.h"

#include <Arduino.h>
#include <BLEDevice.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <atomic>

namespace {
std::atomic<bool> sleepRequested{false};
std::atomic<uint32_t> acknowledgements{0};
PowerButton button;
PowerSequence sequence;
bool waiting = false;
RTC_DATA_ATTR uint8_t sensorSleepFailure = 0;

void cancel(const char* reason) {
    DebugLog::log(reason);
    sleepRequested = false;
    waiting = false;
}

#if VARIO_POWER_BUTTON_SUPPORTED
bool configureWake() {
    const gpio_num_t gpio = static_cast<gpio_num_t>(Pins::POWER_BUTTON);
    return rtc_gpio_init(gpio) == ESP_OK &&
           rtc_gpio_set_direction(gpio, RTC_GPIO_MODE_INPUT_ONLY) == ESP_OK &&
           rtc_gpio_pullup_en(gpio) == ESP_OK && rtc_gpio_pulldown_dis(gpio) == ESP_OK &&
           esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON) == ESP_OK &&
           esp_sleep_enable_ext1_wakeup(1ULL << Pins::POWER_BUTTON, ESP_EXT1_WAKEUP_ANY_LOW) ==
               ESP_OK;
}
#endif
} // namespace

void PowerControl::begin() {
#if VARIO_POWER_BUTTON_SUPPORTED
    if (sensorSleepFailure) {
        DebugLog::logf("Power: previous sensor sleep failed (barometer=%u imu=%u)\n",
                       (sensorSleepFailure & 1) != 0, (sensorSleepFailure & 2) != 0);
        sensorSleepFailure = 0;
    }
    rtc_gpio_deinit(static_cast<gpio_num_t>(Pins::POWER_BUTTON));
    pinMode(Pins::POWER_BUTTON, INPUT_PULLUP);
#else
    DebugLog::log("Power button disabled: unsupported sensor, display or GPS configuration\n");
#endif
}

bool PowerControl::requested() {
    return sleepRequested.load();
}

void PowerControl::acknowledge(uint32_t participant) {
    acknowledgements.fetch_or(participant);
}

void PowerControl::waitForCancellation() {
    while (requested())
        vTaskDelay(pdMS_TO_TICKS(10));
}

void PowerControl::service(uint32_t nowMs, SensorSupervisor& sensors) {
#if VARIO_POWER_BUTTON_SUPPORTED
    const bool pressed = digitalRead(Pins::POWER_BUTTON) == LOW;
    if (!waiting && button.update(nowMs, pressed)) {
        if (sensors.imu().calibrationStatus() == Imu::CalibrationStatus::Collecting) {
            sensors.imu().rejectCalibration();
            DebugLog::log("Power: interrupted IMU calibration\n");
        }
        acknowledgements = 0;
        sequence.start(nowMs);
        waiting = true;
        sleepRequested = true;
    }
    if (!waiting)
        return;

    const auto result = sequence.update(nowMs, !pressed, acknowledgements.load());
    if (result == PowerSequence::Cancelled) {
        cancel("Power: sleep cancelled (button or task timeout)\n");
        return;
    }
    if (result != PowerSequence::Ready)
        return;
    if (!configureWake()) {
        rtc_gpio_deinit(static_cast<gpio_num_t>(Pins::POWER_BUTTON));
        pinMode(Pins::POWER_BUTTON, INPUT_PULLUP);
        cancel("Power: wake configuration failed; sleep cancelled\n");
        return;
    }
    const bool barometerSleeping = sensors.barometer().prepareSleep();
    const bool imuSleeping = sensors.imu().prepareSleep();
    sensorSleepFailure = (barometerSleeping ? 0 : 1) | (imuSleeping ? 0 : 2);
    if (sensorSleepFailure)
        DebugLog::log("Power: sensor sleep failed; power consumption may be higher\n");
    AudioOutput::stopClip();
    AudioOutput::setTone(0, 0);
    delay(50);
    BLEDevice::deinit(false);
    esp_deep_sleep_start();
#else
    (void)nowMs;
    (void)sensors;
#endif
}
