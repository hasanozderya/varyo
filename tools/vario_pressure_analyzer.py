from __future__ import annotations

import csv
import datetime
import threading
from collections import deque
from pathlib import Path
from typing import Callable, Optional

import serial.tools.list_ports
import pyqtgraph as pg
from PyQt6 import QtCore, QtWidgets

from vario_pressure_analysis import VarioSample, analyze_pressure_window
from vario_pressure_serial import SerialReader


class AnalysisWorker(QtCore.QThread):
    analysis_ready = QtCore.pyqtSignal(object)

    def __init__(self):
        super().__init__()
        self._lock = threading.Lock()
        self._pending = None
        self._stop_requested = False

    def submit(self, samples) -> None:
        snapshot = tuple(samples)
        with self._lock:
            self._pending = snapshot

    def stop(self) -> None:
        self._stop_requested = True

    def run(self) -> None:
        self._stop_requested = False
        while not self._stop_requested:
            with self._lock:
                snapshot = self._pending
                self._pending = None
            if snapshot:
                self.analysis_ready.emit(analyze_pressure_window(snapshot))
            self.msleep(200)


class VarioPressureAnalyzer(QtWidgets.QMainWindow):
    def __init__(self, serial_reader_factory: Optional[Callable[..., SerialReader]] = None):
        super().__init__()
        self.setWindowTitle("Vario Basınç Dalgalanma Analizörü")
        self.resize(1400, 850)
        self.serial_reader_factory = serial_reader_factory or (
            lambda port, baud: SerialReader(port, baud)
        )
        self.serial_reader = None
        self.samples = deque(maxlen=20000)
        self.analysis_worker = AnalysisWorker()
        self.analysis_worker.analysis_ready.connect(self.present_analysis)
        self.analysis_worker.start()
        self.analysis_ready_text = ""

        central = QtWidgets.QWidget()
        self.setCentralWidget(central)
        layout = QtWidgets.QVBoxLayout(central)

        controls = QtWidgets.QHBoxLayout()
        controls.addWidget(QtWidgets.QLabel("Port"))
        self.port_combo = QtWidgets.QComboBox()
        self._refresh_ports()
        controls.addWidget(self.port_combo)
        refresh = QtWidgets.QPushButton("Yenile")
        refresh.clicked.connect(self._refresh_ports)
        controls.addWidget(refresh)
        controls.addWidget(QtWidgets.QLabel("Baud"))
        self.baud_combo = QtWidgets.QComboBox()
        self.baud_combo.addItems(["115200", "921600"])
        controls.addWidget(self.baud_combo)
        self.connect_button = QtWidgets.QPushButton("Bağlan")
        self.connect_button.clicked.connect(self.toggle_connection)
        controls.addWidget(self.connect_button)
        self.record_button = QtWidgets.QPushButton("CSV Kaydet")
        self.record_button.setCheckable(True)
        self.record_button.clicked.connect(self.toggle_recording)
        controls.addWidget(self.record_button)
        layout.addLayout(controls)

        self.status_label = QtWidgets.QLabel("Bağlantı bekleniyor")
        layout.addWidget(self.status_label)

        split = QtWidgets.QSplitter(QtCore.Qt.Orientation.Horizontal)
        plot_widget = pg.GraphicsLayoutWidget()
        self.pressure_plot = plot_widget.addPlot(title="Ham ve detrend edilmiş basınç")
        self.pressure_plot.showGrid(x=True, y=True, alpha=0.25)
        self.pressure_curve = self.pressure_plot.plot(pen=pg.mkPen("#00e5ff", width=1.5))
        plot_widget.nextRow()
        self.spectrum_plot = plot_widget.addPlot(title="Welch PSD")
        self.spectrum_plot.showGrid(x=True, y=True, alpha=0.25)
        self.spectrum_curve = self.spectrum_plot.plot(pen=pg.mkPen("#ea80fc", width=1.5))
        split.addWidget(plot_widget)

        self.results = QtWidgets.QTextEdit()
        self.results.setReadOnly(True)
        split.addWidget(self.results)
        split.setSizes([900, 500])
        layout.addWidget(split, 1)

        self.ui_timer = QtCore.QTimer(self)
        self.ui_timer.timeout.connect(self.update_ui)
        self.ui_timer.start(100)

        self.analysis_timer = QtCore.QTimer(self)
        self.analysis_timer.timeout.connect(self.submit_analysis)
        self.analysis_timer.start(1000)
        self.csv_file = None
        self.csv_writer = None

    def _refresh_ports(self):
        current = self.port_combo.currentText()
        self.port_combo.clear()
        ports = [port.device for port in serial.tools.list_ports.comports()]
        if not ports:
            ports = ["COM3"]
        self.port_combo.addItems(ports)
        if current in ports:
            self.port_combo.setCurrentText(current)

    def toggle_connection(self):
        if self.serial_reader is not None:
            self.serial_reader.stop()
            self.serial_reader = None
            self.connect_button.setText("Bağlan")
            self.status_label.setText("Bağlantı kesildi")
            return
        port = self.port_combo.currentText()
        baud = int(self.baud_combo.currentText())
        self.serial_reader = self.serial_reader_factory(port, baud)
        if isinstance(self.serial_reader, SerialReader):
            self.serial_reader.sample_received.connect(self.add_sample)
            self.serial_reader.connection_error.connect(
                lambda message: self._mark_disconnected(f"Bağlantı hatası: {message}")
            )
            self.serial_reader.finished_reading.connect(
                lambda: self._mark_disconnected("Seri okuma durdu")
            )
            self.serial_reader.start()
        self.connect_button.setText("Bağlantıyı Kes")
        self.status_label.setText(f"{port} üzerinden veri bekleniyor")

    def _mark_disconnected(self, message: str):
        self.serial_reader = None
        self.connect_button.setText("Bağlan")
        self.status_label.setText(message)

    def add_sample(self, sample: VarioSample):
        self.samples.append(sample)
        if self.csv_writer is not None:
            self.csv_writer.writerow([
                sample.timestamp_us, sample.pressure_pa, sample.temperature_c,
                sample.baro_samples, sample.raw_d1, sample.raw_d2,
                sample.filtered_d2, sample.earth_z_mps2, int(sample.imu_sample_ok),
            ])

    def submit_analysis(self):
        if len(self.samples) >= 32:
            self.analysis_worker.submit(self.samples)

    def present_analysis(self, analysis):
        if analysis.spectrum_frequency_hz is not None and analysis.spectrum_psd_pa2_hz is not None:
            self.spectrum_curve.setData(analysis.spectrum_frequency_hz,
                                        analysis.spectrum_psd_pa2_hz)
        else:
            self.spectrum_curve.setData([], [])
        warnings = "\n".join(f"- {warning}" for warning in analysis.warnings) or "- Uyarı yok"
        findings = "\n".join(f"- {finding}" for finding in analysis.findings) or "- Anlamlı bulgu yok"
        text = (
            f"Kalite: {analysis.quality_status}\n"
            f"Efektif örnekleme: {analysis.effective_hz:.2f} Hz\n"
            f"Jitter: {analysis.jitter_ms:.2f} ms\n"
            f"Timestamp gap: {'EVET' if analysis.has_timestamp_gaps else 'HAYIR'}\n"
            f"Basınç std: {analysis.pressure_std_pa:.3f} Pa\n"
            f"P-P: {analysis.pressure_peak_to_pp_pa if hasattr(analysis, 'pressure_peak_to_pp_pa') else analysis.pressure_peak_to_peak_pa:.3f} Pa\n\n"
            f"BULGULAR\n{findings}\n\nUYARILAR\n{warnings}\n\n"
            "Kontrollü doğrulama: sabit masa, sıcaklık ısınması, hava akışı izolesi ve "
            "sesli cihazları ayrı ayrı kapatarak karşılaştırmalı kayıt alın."
        )
        self.analysis_ready_text = text
        self.results.setPlainText(text)

    def update_ui(self):
        if not self.samples:
            return
        timestamps = []
        pressures = []
        previous = self.samples[0].timestamp_us & 0xffffffff
        elapsed = 0.0
        for index, sample in enumerate(self.samples):
            current = sample.timestamp_us & 0xffffffff
            if index:
                elapsed += ((current - previous) & 0xffffffff) * 1e-6
            timestamps.append(elapsed)
            pressures.append(sample.pressure_pa)
            previous = current
        if len(timestamps) > 1:
            self.pressure_curve.setData(timestamps, pressures)
            self.pressure_plot.setXRange(max(0.0, timestamps[-1] - 30.0),
                                         timestamps[-1], padding=0.01)
        self.status_label.setText(
            f"{len(self.samples)} örnek | son örnek: {timestamps[-1]:.1f} s"
        )

    def toggle_recording(self, checked):
        if checked:
            filename = datetime.datetime.now().strftime("vario_pressure_%Y%m%d_%H%M%S.csv")
            self.csv_file = open(filename, "w", newline="", encoding="utf-8")
            self.csv_writer = csv.writer(self.csv_file)
            self.csv_writer.writerow([
                "timestamp_us", "pressurePa", "temperatureC", "baroSamples",
                "rawD1", "rawD2", "filteredD2", "earthZ", "imuSampleOk",
            ])
            self.record_button.setText("Kaydı Durdur")
        else:
            if self.csv_file:
                self.csv_file.close()
            self.csv_file = None
            self.csv_writer = None
            self.record_button.setText("CSV Kaydet")

    def closeEvent(self, event):
        self.ui_timer.stop()
        self.analysis_timer.stop()
        self.analysis_worker.stop()
        self.analysis_worker.wait(2000)
        if self.serial_reader is not None:
            self.serial_reader.stop()
            self.serial_reader.wait(2000)
        if self.csv_file:
            self.csv_file.close()
        event.accept()


def main():
    app = QtWidgets.QApplication([])
    window = VarioPressureAnalyzer()
    window.show()
    raise SystemExit(app.exec())


if __name__ == "__main__":
    main()
