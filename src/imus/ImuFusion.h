#pragma once

#include <stdint.h>

#ifndef INVERT_AX
    #define INVERT_AX 0
#endif
#ifndef INVERT_AY
    #define INVERT_AY 0
#endif
#ifndef INVERT_AZ
    #define INVERT_AZ 0
#endif
#ifndef INVERT_GX
    #define INVERT_GX 0
#endif
#ifndef INVERT_GY
    #define INVERT_GY 0
#endif
#ifndef INVERT_GZ
    #define INVERT_GZ 0
#endif

struct ImuFusionConfig {
    float startupDurationS = 1.0f;
    float startupAccelToleranceG = 0.08f;
    float startupDirectionToleranceG = 0.06f;
    float startupGyroToleranceRadS = 0.08f;
    float proportionalGain = 1.6f;       // 0.8f -> 1.6f: Manevra sonrası ufka hızlı kilitlenir, W_raw sızıntısını önler
    float accelTrustDeviation = 0.18f;   // Yüksek-G dönüşlerde ivme düzeltmesini keser
    float accelTrustTaperStart = 0.07f;  // Normal eğim ve titreşimde yumuşak geçiş sağlar
    float lowpassCutoffHz = 6.0f;        // Faz gecikmesi düşük temiz ivme çıkışı
    bool invertAx = INVERT_AX != 0;
    bool invertAy = INVERT_AY != 0;
    bool invertAz = INVERT_AZ != 0;
    bool invertGx = INVERT_GX != 0;
    bool invertGy = INVERT_GY != 0;
    bool invertGz = INVERT_GZ != 0;
    float accelOffsetG[3] = {-0.027248f, -0.057768f, -0.022909f};
    float accelScale[3] = {1.003640f, 0.995824f, 1.003458f};
};

struct ImuFusionAxes {
    float axG = 0, ayG = 0, azG = 0;
    float gxRadS = 0, gyRadS = 0, gzRadS = 0;
};

struct ImuFusionSample {
    bool ready = false;
    bool calibrationStationary = false;
    bool accelerometerCorrectionActive = false;
    float proportionalGain = 0;
    float pitchRad = 0, rollRad = 0;
    float rawWorldAccelMps2 = 0;
    float worldAccelMps2 = 0;
};

class ImuFusion {
  public:
    explicit ImuFusion(const ImuFusionConfig& config = ImuFusionConfig{});

    bool update(float axG, float ayG, float azG, float gxRadS, float gyRadS, float gzRadS,
                float dt);
    ImuFusionSample updateSample(float axG, float ayG, float azG, float gxRadS, float gyRadS,
                                 float gzRadS, float dt);
    ImuFusionSample rejectSample();
    ImuFusionAxes correctAxes(float axG, float ayG, float azG, float gxRadS, float gyRadS,
                              float gzRadS) const;
    void reset();

    bool ready() const {
        return ready_;
    }
    bool calibrationStationary() const {
        return stationary_;
    }
    float gravityBaselineMps2() const {
        return gravityBaselineMps2_;
    }
    float pitchRad() const;
    float rollRad() const;
    float worldAccelMps2() const {
        return worldAccelMps2_;
    }
    float rawWorldAccelMps2() const {
        return rawWorldAccelMps2_;
    }
    const float* gyroBiasRadS() const {
        return gyroBiasRadS_;
    }
    const float* startupResidualGyroBiasRadS() const {
        return gyroBiasRadS_;
    }
    float proportionalGain() const {
        return activeProportionalGain_;
    }
    bool accelerometerCorrectionActive() const {
        return accelCorrectionActive_;
    }
    const float* quaternion() const {
        return q_;
    }

  private:
    void resetCalibration();
    bool collectStartupSample(const ImuFusionAxes& axes, float dt);
    void initializeQuaternion(float axG, float ayG, float azG);
    void integrateQuaternion(float gxRadS, float gyRadS, float gzRadS, float dt);
    float bodyGravityProjection(float axMps2, float ayMps2, float azMps2) const;

    ImuFusionConfig config_{};
    bool ready_ = false;
    bool stationary_ = false;
    bool accelCorrectionActive_ = false;
    float calibrationElapsedS_ = 0;
    uint32_t calibrationSamples_ = 0;
    float accelSumG_[3] = {};
    float gyroSumRadS_[3] = {};
    float gyroSumSqRadS_[3] = {};
    float gyroBiasRadS_[3] = {};
    float gravityBaselineMps2_ = 0;
    float activeProportionalGain_ = 0;
    float rawWorldAccelMps2_ = 0;
    float worldAccelMps2_ = 0;
    float q_[4] = {1.0f, 0.0f, 0.0f, 0.0f};
};
