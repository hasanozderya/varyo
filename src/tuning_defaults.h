#pragma once

#include <stdint.h>

// These tuning values are fixed at build time.
namespace VarioTuning {
constexpr float OUTPUT_LPF_TAU_S = 0.14f;           // Ses çıkışında ani tıkırtıları yumuşatır
constexpr float COMP_FILTER_ALPHA = 0.980f;         // 0.992 -> 0.980: Baro gecikmesini şişirmeden denge sağlar
constexpr float BARO_PRESSURE_LPF_TAU_S = 0.15f;    // BMP388 basınç gürültüsünü ön süzer

constexpr float KF_ACCEL_VAR = 0.55f;               // 2.50f -> 0.55f: Anlık dikey ivme tepkisini geri kazandırır (eski 0.30'dan biraz daha sakin)
constexpr float KF_ACCEL_BIAS_VAR = 1.5e-4f;        // 1e-3f -> 1.5e-4f: Gerçek tırmanış ivmesini bias sanıp yutmasını engeller
constexpr float KF_BARO_VAR = 0.50f;                // BMP388 için dengeli
constexpr float KF_ADAPT_FACTOR = 0.5f;
constexpr float KF_BIAS_LIMIT_MPS2 = 0.25f;         // 0.35 -> 0.25: Kalibrasyon sonrası kalan maksimum bias zaten ±0.09 m/s²

constexpr float CLIMB_DEADBAND_MPS = 0.15f;         // Zayıf termik başlangıcı için ideal eşik
constexpr float CLIMB_MAX_MPS = 5.0f;
constexpr float SINK_ALARM_MPS = -2.20f;

constexpr bool USE_BARO_REGRESSION_OUTPUT = false;
constexpr uint32_t BARO_REGRESSION_WINDOW_MS = 5000;
constexpr uint8_t BARO_REGRESSION_MIN_SAMPLES = 25;
constexpr float KF_BARO_VAR_FLOOR = 1e-4f;
} // namespace VarioTuning

namespace AudioTuning {
constexpr int TONE_MIN_HZ = 700;
constexpr int TONE_MAX_HZ = 2200;
constexpr int SINK_TONE_HZ = 450;
constexpr uint32_t BEEP_PERIOD_MAX_MS = 700;
constexpr uint32_t BEEP_PERIOD_MIN_MS = 120;
constexpr float BEEP_DUTY_FRACTION = 0.45f;
} // namespace AudioTuning
