#include "imu.h"

#include "../debug_log.h"

#include <freertos/queue.h>
#include <math.h>
#include <Preferences.h>
#include <string.h>

namespace {
struct SavedCalibration {
    uint32_t version, sensorType;
    float gyroDps[3], temperatureC;
};
struct SavedCalibrationV4 {
    uint32_t version, sensorType;
    float gyroDps[3], accelBiasG, temperatureC;
};
struct SaveJob {
    uint32_t ticket;
    SavedCalibration data;
    float accelBiasG;
    bool success;
};
QueueHandle_t saveJobs = nullptr, saveResults = nullptr;
constexpr uint32_t CALIBRATION_VERSION = 5;
constexpr uint32_t LEGACY_CALIBRATION_VERSION = 4;
constexpr uint32_t CALIBRATION_MS = 3000;
constexpr int MIN_CALIBRATION_SAMPLES = 150;
void calibrationKey(uint32_t sensorType, char key[12]) {
    snprintf(key, 12, "sensor_%lu", (unsigned long)sensorType);
}
} // namespace

void Imu::initStorage() {
    saveJobs = xQueueCreate(1, sizeof(SaveJob));
    saveResults = xQueueCreate(1, sizeof(SaveJob));
    configASSERT(saveJobs && saveResults);

    Preferences prefs;
    if (!prefs.begin("imu_cal", false)) {
        DebugLog::log("IMU: cannot open calibration storage for cleanup\n");
        return;
    }
    for (uint32_t sensor = IMU_MPU6050; sensor <= IMU_BMX160; ++sensor) {
        if (sensor == VARIO_IMU_TYPE)
            continue;
        char key[12];
        calibrationKey(sensor, key);
        if (prefs.isKey(key) && !prefs.remove(key))
            DebugLog::logf("IMU: failed to remove old calibration %s\n", key);
    }
    prefs.end();
}

void Imu::serviceStorage() {
    SaveJob job{};
    if (!saveJobs || xQueueReceive(saveJobs, &job, 0) != pdTRUE)
        return;
    Preferences prefs;
    char key[12];
    calibrationKey(job.data.sensorType, key);
    job.success = prefs.begin("imu_cal", false) &&
                  prefs.putBytes(key, &job.data, sizeof(job.data)) == sizeof(job.data);
    prefs.end();
    xQueueOverwrite(saveResults, &job);
}

bool Imu::begin() {
    loadCalibration();
    return driver_.begin();
}

void Imu::startRecovery() {
    if (calibrating())
        rejectCalibration();
    driver_.startRecovery();
}

bool Imu::serviceRecovery() {
    return driver_.serviceRecovery();
}

void Imu::rejectCalibration() {
    ++saveTicket_;
    calibrationStatus_ = CalibrationStatus::Rejected;
}

void Imu::loadCalibration() {
    calibrationValid_ = false;
    memset(gyroBiasDps_, 0, sizeof(gyroBiasDps_));
    accelBiasG_ = 0;
    SavedCalibration saved{};
    SavedCalibrationV4 legacy{};
    float loadedGyroDps[3] = {};
    float loadedTemperatureC = 0;
    uint32_t loadedVersion = 0, loadedSensorType = 0;
    bool loaded = false;
    Preferences prefs;
    if (!prefs.begin("imu_cal", true))
        return;
    char key[12];
    calibrationKey(VARIO_IMU_TYPE, key);
    const size_t size = prefs.getBytesLength(key);
    if (size == sizeof(saved) && prefs.getBytes(key, &saved, sizeof(saved)) == sizeof(saved)) {
        loaded = true;
        loadedVersion = saved.version;
        loadedSensorType = saved.sensorType;
        memcpy(loadedGyroDps, saved.gyroDps, sizeof(loadedGyroDps));
        loadedTemperatureC = saved.temperatureC;
    } else if (size == sizeof(legacy) &&
               prefs.getBytes(key, &legacy, sizeof(legacy)) == sizeof(legacy)) {
        loaded = true;
        loadedVersion = legacy.version;
        loadedSensorType = legacy.sensorType;
        memcpy(loadedGyroDps, legacy.gyroDps, sizeof(loadedGyroDps));
        loadedTemperatureC = legacy.temperatureC;
    }
    prefs.end();
    if (!loaded ||
        (loadedVersion != CALIBRATION_VERSION && loadedVersion != LEGACY_CALIBRATION_VERSION) ||
        loadedSensorType != VARIO_IMU_TYPE || !isfinite(loadedTemperatureC) ||
        loadedTemperatureC < -40 || loadedTemperatureC > 85)
        return;
    for (float bias : loadedGyroDps)
        if (!isfinite(bias) || fabsf(bias) > 20)
            return;
    memcpy(gyroBiasDps_, loadedGyroDps, sizeof(gyroBiasDps_));
    calibrationTemperatureC_ = loadedTemperatureC;
    calibrationValid_ = true;
}

bool Imu::calibrationTemperatureOk() const {
    return calibrationValid_ && isfinite(temperatureC_) &&
           fabsf(temperatureC_ - calibrationTemperatureC_) <= 10.0f;
}

void Imu::startGroundCalibration() {
    if (calibrating())
        return;
    memset(calSum_, 0, sizeof(calSum_));
    memset(calSumSq_, 0, sizeof(calSumSq_));
    calibSamples_ = 0;
    calibrationStartMs_ = millis();
    calibrationStatus_ = CalibrationStatus::Collecting;
}

void Imu::collectCalibration(const ImuHardwareSample& sample) {
    if (calibrationStatus_ != CalibrationStatus::Collecting)
        return;
    const float values[7] = {sample.gyroDps[0],  sample.gyroDps[1], sample.gyroDps[2],
                             sample.accelG[0],   sample.accelG[1],  sample.accelG[2],
                             sample.temperatureC};
    for (int i = 0; i < 7; ++i) {
        calSum_[i] += values[i];
        calSumSq_[i] += (double)values[i] * values[i];
    }
    ++calibSamples_;
}

void Imu::serviceGroundCalibration() {
    SaveJob result{};
    if (saveResults && xQueueReceive(saveResults, &result, 0) == pdTRUE &&
        result.ticket == saveTicket_ && calibrationStatus_ == CalibrationStatus::Saving) {
        if (result.success) {
            memcpy(gyroBiasDps_, result.data.gyroDps, sizeof(gyroBiasDps_));
            accelBiasG_ = result.accelBiasG;
            calibrationTemperatureC_ = result.data.temperatureC;
            calibrationValid_ = true;
            calibrationStatus_ = CalibrationStatus::Saved;
        } else
            calibrationStatus_ = CalibrationStatus::SaveFailed;
    }
    if (calibrationStatus_ != CalibrationStatus::Collecting ||
        (uint32_t)(millis() - calibrationStartMs_) < CALIBRATION_MS)
        return;
    calibrationStatus_ = CalibrationStatus::Rejected;
    if (calibSamples_ < MIN_CALIBRATION_SAMPLES)
        return;
    double mean[7], variance[7];
    for (int i = 0; i < 7; ++i) {
        mean[i] = calSum_[i] / calibSamples_;
        variance[i] = fmax(0.0, calSumSq_[i] / calibSamples_ - mean[i] * mean[i]);
    }
    for (int i = 0; i < 3; ++i)
        if (fabs(mean[i]) > 20 || variance[i] > 0.25 || variance[i + 3] > 0.000064)
            return;
    accelCalibMeanG_ = (float)sqrt(mean[3] * mean[3] + mean[4] * mean[4] + mean[5] * mean[5]);
    accelCalibStdG_ = (float)sqrt(variance[3] + variance[4] + variance[5]);
    if (accelCalibMeanG_ < 0.85f || accelCalibMeanG_ > 1.15f || mean[6] < -40 || mean[6] > 85)
        return;
    const float residual = accelCalibMeanG_ - 1.0f;
    if (fabsf(residual) >= 0.15f)
        return;
    SavedCalibration saved{CALIBRATION_VERSION,
                           VARIO_IMU_TYPE,
                           {(float)mean[0], (float)mean[1], (float)mean[2]},
                           (float)mean[6]};
    const SaveJob job{++saveTicket_, saved, residual, false};
    calibrationStatus_ = saveJobs && xQueueSend(saveJobs, &job, 0) == pdTRUE
                             ? CalibrationStatus::Saving
                             : CalibrationStatus::SaveFailed;
}

bool Imu::read(float& axG, float& ayG, float& azG, float& gxRad, float& gyRad, float& gzRad) {
    ImuHardwareSample sample{};
    if (!driver_.read(sample)) {
        ++runtimeReadMisses_;
        return false;
    }
    temperatureC_ = sample.temperatureC;
    accelSaturated_ = sample.accelSaturated;
    gyroSaturated_ = sample.gyroSaturated;
    for (int i = 0; i < 3; ++i)
        rawAccelCounts_[i] = sample.rawAccelCounts[i];
    if (accelSaturated_ || gyroSaturated_) {
        if (calibrating())
            rejectCalibration();
    } else
        collectCalibration(sample);
    axG = sample.accelG[0];
    ayG = sample.accelG[1];
    azG = sample.accelG[2];
    gxRad = (sample.gyroDps[0] - gyroBiasDps_[0]) * DEG_TO_RAD;
    gyRad = (sample.gyroDps[1] - gyroBiasDps_[1]) * DEG_TO_RAD;
    gzRad = (sample.gyroDps[2] - gyroBiasDps_[2]) * DEG_TO_RAD;
    return true;
}
