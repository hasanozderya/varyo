import os
import sys
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PyQt6 import QtWidgets

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "tools"))

from vario_pressure_analyzer import AnalysisWorker, VarioPressureAnalyzer  # noqa: E402
from vario_pressure_analysis import VarioSample, analyze_pressure_window  # noqa: E402


def test_ui_smoke_and_worker():
    app = QtWidgets.QApplication.instance() or QtWidgets.QApplication([])
    window = VarioPressureAnalyzer(serial_reader_factory=lambda *_: None)
    samples = [
        VarioSample(timestamp_us=i * 20000, pressure_pa=1000.0 + i * 0.001,
                    temperature_c=20.0, baro_samples=i, raw_d1=0, raw_d2=0,
                    filtered_d2=0, earth_z_mps2=9.81, imu_sample_ok=True)
        for i in range(128)
    ]
    window.present_analysis(analyze_pressure_window(samples))
    assert window.analysis_ready_text != ""
    assert isinstance(window.analysis_worker, AnalysisWorker)
    window.close()
    app.processEvents()


if __name__ == "__main__":
    test_ui_smoke_and_worker()
    print("PASS: pressure analyzer UI offscreen smoke check")
