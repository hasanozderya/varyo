import importlib.util
import math
from pathlib import Path
import sys

import numpy as np


root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "tools"))

from vario_pressure_analysis import (  # noqa: E402
    VarioSample,
    analyze_pressure_window,
    parse_vario_line,
)


def test_valid_and_invalid_parser():
    valid = (
        "@VARIO,1000000,0.020000,42,101325.0,23.4,100.000,0.100,"
        "99.900,0.110,0.120,9.806,1.2,-1.3,0.01,"
        "123456,654321,650000,0.50,0,0,0,1,0.01,0.02,1.00,0.001"
    )
    sample = parse_vario_line(valid)
    assert sample is not None
    assert sample.timestamp_us == 1000000
    assert math.isclose(sample.pressure_pa, 101325.0)
    assert parse_vario_line(valid.rsplit(",", 1)[0]) is None
    assert parse_vario_line("noise") is None
    assert parse_vario_line(valid.rsplit(",", 1)[0] + ",nan") is None
    assert parse_vario_line(valid.replace("101325.0", "inf")) is None


def test_timestamp_rollover():
    samples = []
    for i in range(32):
        timestamp_us = (0xFFFFFFF0 + i * 20000) & 0xffffffff
        samples.append(VarioSample(timestamp_us=timestamp_us, pressure_pa=1000.0,
                                   temperature_c=20.0, baro_samples=i, raw_d1=0,
                                   raw_d2=0, filtered_d2=0, earth_z_mps2=9.81,
                                   imu_sample_ok=True))
    analysis = analyze_pressure_window(samples)
    assert analysis.effective_hz > 0
    assert analysis.quality_status != "invalid"


def test_synthetic_4hz_peak_and_missing_gap():
    fs = 50.0
    samples = []
    for i in range(600):
        timestamp_us = i * 20000
        pressure = 1000.0 + 0.02 * i + 0.5 * np.sin(2 * np.pi * 4.0 * i / fs)
        samples.append(VarioSample(timestamp_us=timestamp_us, pressure_pa=float(pressure),
                                   temperature_c=20.0, baro_samples=i, raw_d1=0,
                                   raw_d2=0, filtered_d2=0, earth_z_mps2=9.81,
                                   imu_sample_ok=True))
    analysis = analyze_pressure_window(samples)
    assert analysis.dominant_frequency_hz is not None
    assert abs(analysis.dominant_frequency_hz - 4.0) <= 0.5

    gapped = list(samples)
    gapped.pop(300)
    gapped_analysis = analyze_pressure_window(gapped)
    assert gapped_analysis.has_timestamp_gaps
    assert any("gap" in warning.lower() for warning in gapped_analysis.warnings)


def test_short_flat_and_correlation_are_safe():
    short = [VarioSample(timestamp_us=i * 20000, pressure_pa=1000.0,
                         temperature_c=20.0, baro_samples=i, raw_d1=0,
                         raw_d2=0, filtered_d2=0, earth_z_mps2=9.81,
                         imu_sample_ok=True) for i in range(10)]
    flat = analyze_pressure_window(short)
    assert flat.quality_status == "insufficient"
    assert flat.dominant_frequency_hz is None


def test_jitter_and_nonfinite_auxiliary_data_are_unsupported():
    fs = 50.0
    samples = []
    for i in range(300):
        timestamp_us = int(i * 20000 + (12000 if i % 23 == 0 else 0))
        pressure = 1000.0 + 0.5 * np.sin(2 * np.pi * 3.0 * i / fs)
        samples.append(VarioSample(timestamp_us=timestamp_us, pressure_pa=float(pressure),
                                   temperature_c=float("nan") if i == 100 else 20.0,
                                   baro_samples=i, raw_d1=0, raw_d2=0,
                                   filtered_d2=0, earth_z_mps2=float("inf") if i == 100 else 9.81,
                                   imu_sample_ok=True))
    analysis = analyze_pressure_window(samples)
    assert analysis.quality_status != "usable"
    assert analysis.dominant_frequency_hz is None
    assert analysis.temperature_correlation is None
    assert analysis.imu_pressure_correlation is None
    assert any("jitter" in warning.lower() for warning in analysis.warnings)


if __name__ == "__main__":
    test_valid_and_invalid_parser()
    test_timestamp_rollover()
    test_synthetic_4hz_peak_and_missing_gap()
    test_short_flat_and_correlation_are_safe()
    test_jitter_and_nonfinite_auxiliary_data_are_unsupported()
    print("PASS: pressure parser and numerical analysis checks")
