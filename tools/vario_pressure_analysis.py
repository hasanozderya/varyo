from __future__ import annotations

from dataclasses import dataclass
import math
from typing import Optional, Sequence

import numpy as np
from scipy import signal, stats


@dataclass
class VarioSample:
    timestamp_us: int
    pressure_pa: float
    temperature_c: float
    baro_samples: int
    raw_d1: int
    raw_d2: int
    filtered_d2: int
    earth_z_mps2: float
    imu_sample_ok: bool


@dataclass
class WindowAnalysis:
    effective_hz: float
    quality_status: str
    warnings: list[str]
    has_timestamp_gaps: bool
    jitter_ms: float
    dominant_frequency_hz: Optional[float]
    band_rms_pa: dict[str, float]
    pressure_std_pa: float
    pressure_peak_to_peak_pa: float
    temperature_correlation: Optional[float]
    imu_pressure_correlation: Optional[float]
    findings: list[str]
    spectrum_frequency_hz: Optional[np.ndarray] = None
    spectrum_psd_pa2_hz: Optional[np.ndarray] = None


def parse_vario_line(line: str) -> Optional[VarioSample]:
    if not line.startswith("@VARIO,"):
        return None
    values = line.strip().split(",")[1:]
    if len(values) != 26:
        return None
    try:
        parsed = [float(value) for value in values]
    except (TypeError, ValueError):
        return None
    if not all(math.isfinite(value) for value in parsed):
        return None
    try:
        return VarioSample(
            timestamp_us=int(parsed[0]),
            pressure_pa=parsed[3],
            temperature_c=parsed[4],
            baro_samples=int(parsed[2]),
            raw_d1=int(parsed[14]),
            raw_d2=int(parsed[15]),
            filtered_d2=int(parsed[16]),
            earth_z_mps2=parsed[10],
            imu_sample_ok=parsed[21] != 0,
        )
    except (IndexError, OverflowError, ValueError):
        return None


def _elapsed_seconds(samples: Sequence[VarioSample]) -> tuple[np.ndarray, bool]:
    elapsed = [0.0]
    has_gaps = False
    previous = samples[0].timestamp_us & 0xffffffff
    deltas = []
    for sample in samples[1:]:
        current = sample.timestamp_us & 0xffffffff
        delta_us = (current - previous) & 0xffffffff
        if delta_us == 0 or delta_us > 10_000_000:
            delta_us = 0
        if delta_us == 0:
            has_gaps = True
        elapsed.append(elapsed[-1] + delta_us * 1e-6)
        if delta_us:
            deltas.append(delta_us * 1e-6)
        previous = current
    return np.asarray(elapsed, dtype=float), has_gaps or len(deltas) != len(samples) - 1


def analyze_pressure_window(samples: Sequence[VarioSample]) -> WindowAnalysis:
    if len(samples) < 32:
        return WindowAnalysis(
            effective_hz=0.0,
            quality_status="insufficient",
            warnings=["Yeterli örnek yok; spektral analiz için en az 32 örnek gerekir."],
            has_timestamp_gaps=False,
            jitter_ms=0.0,
            dominant_frequency_hz=None,
            band_rms_pa={"ultralow": 0.0, "wind": 0.0, "high": 0.0},
            pressure_std_pa=0.0,
            pressure_peak_to_peak_pa=0.0,
            temperature_correlation=None,
            imu_pressure_correlation=None,
            findings=[],
        )

    times, has_gaps = _elapsed_seconds(samples)
    pressure = np.asarray([sample.pressure_pa for sample in samples], dtype=float)
    temperatures = np.asarray([sample.temperature_c for sample in samples], dtype=float)
    imu = np.asarray([sample.earth_z_mps2 for sample in samples], dtype=float)
    valid = np.isfinite(times) & np.isfinite(pressure)
    if len(np.unique(times[valid])) < 32 or not np.all(valid):
        return WindowAnalysis(
            effective_hz=0.0,
            quality_status="invalid",
            warnings=["Geçersiz veya tekrar eden zaman damgaları bulundu."],
            has_timestamp_gaps=True,
            jitter_ms=0.0,
            dominant_frequency_hz=None,
            band_rms_pa={"ultralow": 0.0, "wind": 0.0, "high": 0.0},
            pressure_std_pa=float(np.std(pressure)) if pressure.size else 0.0,
            pressure_peak_to_peak_pa=float(np.ptp(pressure)) if pressure.size else 0.0,
            temperature_correlation=None,
            imu_pressure_correlation=None,
            findings=[],
        )

    dt = np.diff(times)
    dt = dt[(dt > 0) & np.isfinite(dt)]
    if dt.size == 0:
        effective_hz = 0.0
    else:
        median_dt = float(np.median(dt))
        effective_hz = 1.0 / median_dt if median_dt > 0 else 0.0
    jitter_ms = float(np.std(dt * 1000.0)) if dt.size else 0.0
    if dt.size:
        median_dt = float(np.median(dt))
        has_gaps = has_gaps or bool(np.any(dt > max(median_dt * 1.5, median_dt + 0.010)))

    warnings = []
    if has_gaps:
        warnings.append("Timestamp gap tespit edildi; eksik örnekler frekans analizini desteklenmeyebilir.")
    if jitter_ms > 2.0:
        warnings.append(f"Timestamp jitter {jitter_ms:.2f} ms; frekans analizi güvenilir olmayabilir.")
    if effective_hz < 10:
        warnings.append("Efektif örnekleme 10 Hz altında; spektral analiz güvenilir değil.")

    slope, intercept = np.polyfit(times, pressure, 1)
    detrended = pressure - (intercept + slope * times)
    pressure_std = float(np.std(detrended))
    pressure_ptp = float(np.ptp(detrended))
    if pressure_std < 1e-8:
        quality_status = "insufficient"
        warnings.append("Basınç sinyali sabit; anlamlı spektrum yok.")
        dominant_frequency = None
    else:
        timing_usable = effective_hz >= 10 and not has_gaps and jitter_ms <= 2.0
        quality_status = "usable" if timing_usable else "limited"
        dominant_frequency = None

    band_rms = {"ultralow": 0.0, "wind": 0.0, "high": 0.0}
    nyquist = effective_hz / 2.0
    spectrum_frequency = None
    spectrum_psd = None
    if quality_status == "usable" and effective_hz > 3.2 and detrended.size >= 32:
        try:
            if 0.3 < nyquist:
                sos = signal.butter(2, [0.05 / nyquist, 0.3 / nyquist],
                                    btype="bandpass", output="sos")
                band = signal.sosfiltfilt(sos, detrended)
                band_rms["ultralow"] = float(np.std(band))
            if 1.5 < nyquist:
                sos = signal.butter(2, [0.3 / nyquist, 1.5 / nyquist],
                                    btype="bandpass", output="sos")
                band = signal.sosfiltfilt(sos, detrended)
                band_rms["wind"] = float(np.std(band))
                sos = signal.butter(2, 1.5 / nyquist, btype="highpass", output="sos")
                band = signal.sosfiltfilt(sos, detrended)
                band_rms["high"] = float(np.std(band))
        except (ValueError, RuntimeError):
            warnings.append("Bant ayrıştırma yapılamadı.")

    if quality_status == "usable" and detrended.size >= 128:
        nperseg = min(256, detrended.size)
        frequencies, psd = signal.welch(detrended, fs=effective_hz, nperseg=nperseg)
        spectrum_frequency = frequencies
        spectrum_psd = psd
        if frequencies.size > 1:
            idx = int(np.argmax(psd[1:]) + 1)
            dominant_frequency = float(frequencies[idx])
            warnings.append(
                f"En güçlü tepe {dominant_frequency:.2f} Hz; gerçek kök neden olarak kabul edilmemelidir."
            )

    temperature_correlation = None
    if np.all(np.isfinite(temperatures)) and np.std(temperatures) > 1e-6:
        temperature_correlation = float(np.corrcoef(detrended, temperatures - np.mean(temperatures))[0, 1])
        if not math.isfinite(temperature_correlation):
            temperature_correlation = None

    imu_correlation = None
    if np.all(np.isfinite(imu)) and np.std(imu) > 1e-6:
        imu_correlation = float(np.corrcoef(detrended, imu)[0, 1])
        if not math.isfinite(imu_correlation):
            imu_correlation = None

    findings = []
    if dominant_frequency is not None:
        findings.append(
            f"Periyodik spektral tepe: {dominant_frequency:.2f} Hz "
            f"(ölçülen efektif örnekleme {effective_hz:.2f} Hz)."
        )
    if band_rms["wind"] > 0:
        findings.append(f"0.3-1.5 Hz bant RMS: {band_rms['wind']:.3f} Pa.")
    if temperature_correlation is not None:
        findings.append(
            f"Sıcaklık-basınç korelasyonu: {temperature_correlation:+.2f} (nedensellik kanıtı değildir)."
        )
    if imu_correlation is not None:
        findings.append(
            f"İvme-basınç korelasyonu: {imu_correlation:+.2f} (nedensellik kanıtı değildir)."
        )

    return WindowAnalysis(
        effective_hz=effective_hz,
        quality_status=quality_status,
        warnings=warnings,
        has_timestamp_gaps=has_gaps,
        jitter_ms=jitter_ms,
        dominant_frequency_hz=dominant_frequency,
        band_rms_pa=band_rms,
        pressure_std_pa=pressure_std,
        pressure_peak_to_peak_pa=pressure_ptp,
        temperature_correlation=temperature_correlation,
        imu_pressure_correlation=imu_correlation,
        findings=findings,
        spectrum_frequency_hz=spectrum_frequency,
        spectrum_psd_pa2_hz=spectrum_psd,
    )
