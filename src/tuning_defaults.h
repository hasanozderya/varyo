#pragma once

#include <stdint.h>

// These tuning values are fixed at build time.
namespace VarioTuning {
constexpr float OUTPUT_LPF_TAU_S = 0.08f;           // 0.14 -> 0.08: Ses geçişini yumuşatır, lag eklemez
constexpr float COMP_FILTER_ALPHA = 0.980f;         // Yönelim (tilt) dönüşlerinde dengeli
constexpr float BARO_PRESSURE_LPF_TAU_S = 0.04f;    // 0.15 -> 0.04: BMP388 IIR=7 üzerine çifte lag bindirmez

constexpr float KF_ACCEL_VAR = 0.16f;               // Ölçülen optimal aralık (0.14f - 0.20f)
constexpr float KF_ACCEL_BIAS_VAR = 1.0e-4f;        // Uzun termiklerde ivme bias kaymasını önler
constexpr float KF_BARO_VAR = 0.60f;                // Statik & dinamik testlerde doğrulanan değer
constexpr float KF_ADAPT_FACTOR = 0.5f;
constexpr float KF_BIAS_LIMIT_MPS2 = 0.15f;         // 0.25 -> 0.15: Kestirilen gerçek bias ±0.01 m/s²

constexpr float CLIMB_DEADBAND_MPS = 0.16f;         // Maks. statik gürültü (±0.118 m/s) üstü güvenli eşik
constexpr float CLIMB_MAX_MPS = 5.0f;
constexpr float SINK_ALARM_MPS = -2.20f;

constexpr bool USE_BARO_REGRESSION_OUTPUT = false;  // Kalman Fusion aktif kalmalı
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
