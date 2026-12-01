#include "bmi160.h"

bool Bmi160Driver::prepareSleep() {
    if (!ImuI2C::write(0x7E, 0x10, Timing::I2C_MUTEX_TIMEOUT))
        return false;
    delay(5);
    if (!ImuI2C::write(0x7E, 0x14, Timing::I2C_MUTEX_TIMEOUT))
        return false;
    delay(5);
#if VARIO_IMU_TYPE == IMU_BMX160
    if (!ImuI2C::write(0x7E, 0x18, Timing::I2C_MUTEX_TIMEOUT))
        return false;
    delay(5);
#endif
    return true;
}

bool Bmi160Driver::begin() {
    if (!I2CBus::ping(I2CAddr::IMU, 0))
        return false;
    startRecovery();
    for (int i = 0; i < 60; ++i) {
        if (serviceRecovery())
            return true;
        delay(5);
    }
    return false;
}
void Bmi160Driver::startRecovery() {
    recoveryStep_ = 0;
}
bool Bmi160Driver::serviceRecovery() {
    if (!recoveryStep_) {
        if (!I2CBus::ping(I2CAddr::IMU, 0))
            return false;
        // Soft-reset (0xB6) sirasinda cip aninda resetlendigi icin NACK donebilir;
        // adimi ilerletip 100 ms sonra Chip ID ile dogrulamak daha guvenlidir.
        ImuI2C::write(0x7E, 0xB6);
        recoveryMs_ = millis();
        recoveryStep_ = 1;
        return false;
    }
    if (recoveryStep_ == 1) {
        if ((uint32_t)(millis() - recoveryMs_) < 100)
            return false;
        uint8_t id = 0;
        if (!ImuI2C::readByte(0x00, id) || (id != 0xD1 && id != 0xD8)) {
            recoveryStep_ = 0;
            return false;
        }
        // 1. ONCE ivmeolceri NORMAL guc moduna al
        if (!ImuI2C::write(0x7E, 0x11)) {
            recoveryStep_ = 0;
            return false;
        }
        recoveryMs_ = millis();
        recoveryStep_ = 2;
        return false;
    }
    if (recoveryStep_ == 2) {
        if ((uint32_t)(millis() - recoveryMs_) < 10)  // ACC uyanma suresi
            return false;
        // 2. Jiroskopu NORMAL guc moduna al
        if (!ImuI2C::write(0x7E, 0x15)) {
            recoveryStep_ = 0;
            return false;
        }
        recoveryMs_ = millis();
        recoveryStep_ = 3;
        return false;
    }
    if (recoveryStep_ == 3) {
        if ((uint32_t)(millis() - recoveryMs_) < 85)  // GYR uyanma suresi
            return false;

        // 3. Sensorler NORMAL moddayken aralik ve ODR register'larini yaz
        if (!ImuI2C::write(0x40, 0x28) || !ImuI2C::write(0x41, 0x05) ||
            !ImuI2C::write(0x42, 0x29) || !ImuI2C::write(0x43, 0x02)) {
            recoveryStep_ = 0;
            return false;
        }
        delay(2);

        // 4. ACC_RANGE (0x41) ve GYR_RANGE (0x43) geri okuyarak dogrula
        uint8_t accRange = 0, gyrRange = 0;
        if (!ImuI2C::readByte(0x41, accRange) || (accRange & 0x0F) != 0x05 ||
            !ImuI2C::readByte(0x43, gyrRange) || (gyrRange & 0x07) != 0x02) {
            recoveryStep_ = 0;
            return false;
        }
        recoveryStep_ = 4;
    }
    return recoveryStep_ == 4;
}

bool Bmi160Driver::read(ImuHardwareSample& sample) {
    uint8_t status, b[12];
    if (!ImuI2C::readByte(0x1B, status) || (status & 0xC0) != 0xC0 ||
        !ImuI2C::read(0x0C, b, sizeof(b)))
        return false;

    int16_t g[3], a[3];
    for (int i = 0; i < 3; ++i) {
        g[i] = ImuI2C::little16(b + i * 2);
        a[i] = ImuI2C::little16(b + 6 + i * 2);
        sample.rawAccelCounts[i] = a[i];
        sample.gyroDps[i] = g[i] / 65.536f; // ±500 dps
        sample.accelG[i] = a[i] / 8192.0f;  // ±4 g (0x05)
    }
    sample.accelSaturated = ImuI2C::clipped(a[0], a[1], a[2]);
    sample.gyroSaturated = ImuI2C::clipped(g[0], g[1], g[2]);

    // Sıcaklığı 100 Hz yerine 5 Hz'de okuyarak I2C bus yükünü azalt
    static uint32_t lastTempMs = 0;
    static float cachedTempC = 23.0f;
    if ((uint32_t)(millis() - lastTempMs) >= 200) {
        uint8_t temp[2];
        if (ImuI2C::read(0x20, temp, 2)) {
            cachedTempC = 23.0f + ImuI2C::little16(temp) / 512.0f;
            lastTempMs = millis();
        }
    }
    sample.temperatureC = cachedTempC;
    return true;
}