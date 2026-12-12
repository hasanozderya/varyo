#include "ImuFusion.h"

#include <math.h>

namespace {
constexpr float G_MPS2 = 9.80665f;
constexpr float PI = 3.14159265358979323846f;
constexpr float STARTUP_GYRO_LIMIT_RAD_S = 1.5f * PI / 180.0f;

float magnitude3(float x, float y, float z) {
    return sqrtf(x * x + y * y + z * z);
}

float finiteOrZero(float value) {
    return isfinite(value) ? value : 0.0f;
}
} // namespace

ImuFusion::ImuFusion(const ImuFusionConfig& config) : config_(config) {
    resetCalibration();
}

void ImuFusion::reset() {
    resetCalibration();
}

void ImuFusion::resetCalibration() {
    ready_ = false;
    stationary_ = false;
    calibrationElapsedS_ = 0;
    calibrationSamples_ = 0;
    for (unsigned i = 0; i < 3; ++i) {
        accelSumG_[i] = 0;
        gyroSumRadS_[i] = 0;
        gyroSumSqRadS_[i] = 0;
        gyroBiasRadS_[i] = 0;
    }
    gravityBaselineMps2_ = 0;
    rawWorldAccelMps2_ = 0;
    worldAccelMps2_ = 0;
    activeProportionalGain_ = 0;
    accelCorrectionActive_ = false;
    q_[0] = 1;
    q_[1] = q_[2] = q_[3] = 0;
}

ImuFusionAxes ImuFusion::correctAxes(float axG, float ayG, float azG, float gxRadS, float gyRadS,
                                     float gzRadS) const {
    // 1. Eksenleri cihaz gövdesine hizala (X: Burun/İleri, Y: Sağ, Z: Yukarı)
    float bodyAx = -ayG;     // Burun aşağıda pitch (-), burun yukarıda pitch (+)
    float bodyAy = -axG;     // Sağa yatırınca roll (+), sola yatırınca roll (-)
    float bodyAz = azG;      // Dikey eksen (+1g yukarı)

    float bodyGx = gyRadS;   // Sağa yatışta roll (+) hızıyla eşleşir
    float bodyGy = gxRadS;   // Burun aşağı inişte pitch (-) hızıyla eşleşir
    float bodyGz = -gzRadS;  // Yatay dönüşte sağ-el kuralı

    // 2. Yapılandırmadaki invert bayraklarını uygula
    if (config_.invertAx) bodyAx = -bodyAx;
    if (config_.invertAy) bodyAy = -bodyAy;
    if (config_.invertAz) bodyAz = -bodyAz;
    if (config_.invertGx) bodyGx = -bodyGx;
    if (config_.invertGy) bodyGy = -bodyGy;
    if (config_.invertGz) bodyGz = -bodyGz;

    // 3. Python Mod 2 scriptinin @IMU_AXIS çıktısından hesapladığı offset ve scale'i EN SON uygula
    ImuFusionAxes axes;
    axes.axG = (bodyAx - config_.accelOffsetG[0]) * config_.accelScale[0];
    axes.ayG = (bodyAy - config_.accelOffsetG[1]) * config_.accelScale[1];
    axes.azG = (bodyAz - config_.accelOffsetG[2]) * config_.accelScale[2];
    axes.gxRadS = bodyGx;
    axes.gyRadS = bodyGy;
    axes.gzRadS = bodyGz;
    return axes;
}

bool ImuFusion::collectStartupSample(const ImuFusionAxes& axes, float dt) {
    const float accelNorm = magnitude3(axes.axG, axes.ayG, axes.azG);
    const float gyroRate = magnitude3(axes.gxRadS, axes.gyRadS, axes.gzRadS);
    stationary_ = isfinite(accelNorm) &&
                  fabsf(accelNorm - 1.0f) <= config_.startupAccelToleranceG && isfinite(gyroRate) &&
                  gyroRate <= config_.startupGyroToleranceRadS;
    if (stationary_ && calibrationSamples_) {
        const float inverseSamples = 1.0f / (float)calibrationSamples_;
        const float meanX = accelSumG_[0] * inverseSamples;
        const float meanY = accelSumG_[1] * inverseSamples;
        const float meanZ = accelSumG_[2] * inverseSamples;
        stationary_ = fmaxf(fmaxf(fabsf(axes.axG - meanX), fabsf(axes.ayG - meanY)),
                            fabsf(axes.azG - meanZ)) <= config_.startupDirectionToleranceG;
    }
    if (!stationary_) {
        resetCalibration();
        return false;
    }

    accelSumG_[0] += axes.axG;
    accelSumG_[1] += axes.ayG;
    accelSumG_[2] += axes.azG;
    gyroSumRadS_[0] += axes.gxRadS;
    gyroSumRadS_[1] += axes.gyRadS;
    gyroSumRadS_[2] += axes.gzRadS;
    gyroSumSqRadS_[0] += axes.gxRadS * axes.gxRadS;
    gyroSumSqRadS_[1] += axes.gyRadS * axes.gyRadS;
    gyroSumSqRadS_[2] += axes.gzRadS * axes.gzRadS;
    calibrationElapsedS_ += dt;
    ++calibrationSamples_;
    if (calibrationElapsedS_ + 1e-4f < config_.startupDurationS || !calibrationSamples_)
        return false;

    if ((float)calibrationSamples_ < config_.startupDurationS * 25.0f) {
        resetCalibration();
        return false;
    }
    const float inverseSamples = 1.0f / (float)calibrationSamples_;
    float gyroVariance = 0;
    float gyroMeanSquared = 0;
    for (unsigned i = 0; i < 3; ++i) {
        const float mean = gyroSumRadS_[i] * inverseSamples;
        gyroMeanSquared += mean * mean;
        gyroVariance += fmaxf(0.0f, gyroSumSqRadS_[i] * inverseSamples - mean * mean);
    }
    const float limitSquared = STARTUP_GYRO_LIMIT_RAD_S * STARTUP_GYRO_LIMIT_RAD_S;
    if (gyroVariance >= limitSquared || gyroMeanSquared >= limitSquared) {
        resetCalibration();
        return false;
    }
    const float ax = accelSumG_[0] * inverseSamples;
    const float ay = accelSumG_[1] * inverseSamples;
    const float az = accelSumG_[2] * inverseSamples;
    for (unsigned i = 0; i < 3; ++i)
        gyroBiasRadS_[i] = gyroSumRadS_[i] * inverseSamples;
    gravityBaselineMps2_ = magnitude3(ax, ay, az) * G_MPS2;
    initializeQuaternion(ax, ay, az);
    ready_ = true;
    worldAccelMps2_ = 0;
    return true;
}

bool ImuFusion::update(float axG, float ayG, float azG, float gxRadS, float gyRadS, float gzRadS,
                       float dt) {
    return updateSample(axG, ayG, azG, gxRadS, gyRadS, gzRadS, dt).ready;
}

ImuFusionSample ImuFusion::rejectSample() {
    activeProportionalGain_ = 0;
    accelCorrectionActive_ = false;
    ImuFusionSample result{};
    result.ready = ready_;
    result.calibrationStationary = stationary_;
    result.pitchRad = pitchRad();
    result.rollRad = rollRad();
    result.rawWorldAccelMps2 = rawWorldAccelMps2_;
    result.worldAccelMps2 = worldAccelMps2_;
    return result;
}

ImuFusionSample ImuFusion::updateSample(float axG, float ayG, float azG, float gxRadS, float gyRadS,
                                        float gzRadS, float dt) {
    ImuFusionSample result{};
    const ImuFusionAxes axes = correctAxes(axG, ayG, azG, gxRadS, gyRadS, gzRadS);
    if (!isfinite(dt) || dt <= 0.0f || dt > 0.2f || !isfinite(axes.axG) || !isfinite(axes.ayG) ||
        !isfinite(axes.azG) || !isfinite(axes.gxRadS) || !isfinite(axes.gyRadS) ||
        !isfinite(axes.gzRadS)) {
        if (!ready_)
            resetCalibration();
        accelCorrectionActive_ = false;
        activeProportionalGain_ = 0;
        return result;
    }
    if (!ready_) {
        result.ready = collectStartupSample(axes, dt);
        result.calibrationStationary = stationary_;
        result.pitchRad = pitchRad();
        result.rollRad = rollRad();
        result.rawWorldAccelMps2 = rawWorldAccelMps2_;
        result.worldAccelMps2 = worldAccelMps2_;
        return result;
    }

    const float gx = axes.gxRadS - gyroBiasRadS_[0];
    const float gy = axes.gyRadS - gyroBiasRadS_[1];
    const float gz = axes.gzRadS - gyroBiasRadS_[2];
    const float accelNormG = magnitude3(axes.axG, axes.ayG, axes.azG);
    const float accelMps2 = accelNormG * G_MPS2;
    const float deviation = gravityBaselineMps2_ > 0
                                ? fabsf(accelMps2 - gravityBaselineMps2_) / gravityBaselineMps2_
                                : 1.0f;
    float trust = 0.0f;
    if (deviation < config_.accelTrustDeviation && accelNormG > 0.2f) {
        trust = 1.0f - fmaxf(0.0f, deviation - config_.accelTrustTaperStart) /
                           (config_.accelTrustDeviation - config_.accelTrustTaperStart);
        trust = fmaxf(0.0f, fminf(1.0f, trust));
    }
    activeProportionalGain_ = config_.proportionalGain * trust;
    accelCorrectionActive_ = activeProportionalGain_ > 0.0f;

    const float gxBody = 2.0f * (q_[1] * q_[3] - q_[0] * q_[2]);
    const float gyBody = 2.0f * (q_[0] * q_[1] + q_[2] * q_[3]);
    const float gzBody = 1.0f - 2.0f * (q_[1] * q_[1] + q_[2] * q_[2]);
    float ex = 0, ey = 0, ez = 0;
    if (accelCorrectionActive_) {
        const float invNorm = 1.0f / accelNormG;
        const float mx = axes.axG * invNorm;
        const float my = axes.ayG * invNorm;
        const float mz = axes.azG * invNorm;
        ex = my * gzBody - mz * gyBody;
        ey = mz * gxBody - mx * gzBody;
        ez = mx * gyBody - my * gxBody;
    }
    integrateQuaternion(gx + activeProportionalGain_ * ex, gy + activeProportionalGain_ * ey,
                        gz + activeProportionalGain_ * ez, dt);

    rawWorldAccelMps2_ =
        bodyGravityProjection(axes.axG * G_MPS2, axes.ayG * G_MPS2, axes.azG * G_MPS2) -
        gravityBaselineMps2_;
    rawWorldAccelMps2_ = finiteOrZero(rawWorldAccelMps2_);
    const float alpha = config_.lowpassCutoffHz > 0.0f
                            ? 1.0f - expf(-2.0f * PI * config_.lowpassCutoffHz * dt)
                            : 1.0f;
    worldAccelMps2_ += alpha * (rawWorldAccelMps2_ - worldAccelMps2_);
    result.ready = ready_;
    result.calibrationStationary = stationary_;
    result.accelerometerCorrectionActive = accelCorrectionActive_;
    result.proportionalGain = activeProportionalGain_;
    result.pitchRad = pitchRad();
    result.rollRad = rollRad();
    result.rawWorldAccelMps2 = rawWorldAccelMps2_;
    result.worldAccelMps2 = worldAccelMps2_;
    return result;
}

void ImuFusion::initializeQuaternion(float axG, float ayG, float azG) {
    const float halfPitch = 0.5f * atan2f(-axG, sqrtf(ayG * ayG + azG * azG));
    const float halfRoll = 0.5f * atan2f(ayG, azG);
    q_[0] = cosf(halfRoll) * cosf(halfPitch);
    q_[1] = sinf(halfRoll) * cosf(halfPitch);
    q_[2] = cosf(halfRoll) * sinf(halfPitch);
    q_[3] = -sinf(halfRoll) * sinf(halfPitch);
}

void ImuFusion::integrateQuaternion(float gxRadS, float gyRadS, float gzRadS, float dt) {
    const float rate = magnitude3(gxRadS, gyRadS, gzRadS);
    const float half = 0.5f * rate * dt;
    const float k = rate > 1e-6f ? sinf(half) / rate : 0.5f * dt;
    const float w = cosf(half);
    const float a = gxRadS * k;
    const float b = gyRadS * k;
    const float c = gzRadS * k;
    const float n0 = q_[0] * w - q_[1] * a - q_[2] * b - q_[3] * c;
    const float n1 = q_[0] * a + q_[1] * w + q_[2] * c - q_[3] * b;
    const float n2 = q_[0] * b - q_[1] * c + q_[2] * w + q_[3] * a;
    const float n3 = q_[0] * c + q_[1] * b - q_[2] * a + q_[3] * w;
    const float norm = magnitude3(n1, n2, n3);
    const float quaternionNorm = sqrtf(n0 * n0 + norm * norm);
    if (!isfinite(quaternionNorm) || quaternionNorm < 0.1f)
        return;
    q_[0] = n0 / quaternionNorm;
    q_[1] = n1 / quaternionNorm;
    q_[2] = n2 / quaternionNorm;
    q_[3] = n3 / quaternionNorm;
}

float ImuFusion::bodyGravityProjection(float axMps2, float ayMps2, float azMps2) const {
    const float gxBody = 2.0f * (q_[1] * q_[3] - q_[0] * q_[2]);
    const float gyBody = 2.0f * (q_[2] * q_[3] + q_[0] * q_[1]);
    const float gzBody = q_[0] * q_[0] - q_[1] * q_[1] - q_[2] * q_[2] + q_[3] * q_[3];
    return gxBody * axMps2 + gyBody * ayMps2 + gzBody * azMps2;
}

float ImuFusion::pitchRad() const {
    return asinf(fmaxf(-1.0f, fminf(1.0f, 2.0f * (q_[0] * q_[2] - q_[3] * q_[1]))));
}

float ImuFusion::rollRad() const {
    return atan2f(2.0f * (q_[0] * q_[1] + q_[2] * q_[3]),
                  1.0f - 2.0f * (q_[1] * q_[1] + q_[2] * q_[2]));
}
