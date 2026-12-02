from __future__ import annotations

from PyQt6 import QtCore
import serial

from vario_pressure_analysis import VarioSample, parse_vario_line


class SerialReader(QtCore.QThread):
    sample_received = QtCore.pyqtSignal(object)
    connection_error = QtCore.pyqtSignal(str)
    finished_reading = QtCore.pyqtSignal()

    def __init__(self, port_name: str, baud_rate: int = 115200):
        super().__init__()
        self.port_name = port_name
        self.baud_rate = baud_rate
        self.endpoint = None
        self._stop_requested = False
        self._rx_buffer = bytearray()

    def _open_endpoint(self) -> bool:
        try:
            self.endpoint = serial.Serial(
                port=self.port_name,
                baudrate=self.baud_rate,
                timeout=0.05,
            )
            return True
        except serial.SerialException as exc:
            self.connection_error.emit(str(exc))
            return False

    def _close_endpoint(self) -> None:
        if self.endpoint is not None:
            try:
                self.endpoint.close()
            except (AttributeError, serial.SerialException):
                pass
        self.endpoint = None

    def _read_available(self) -> None:
        if self.endpoint is None:
            return
        try:
            waiting = max(1, min(int(getattr(self.endpoint, "in_waiting", 0)), 4096))
            data = self.endpoint.read(waiting)
        except (AttributeError, serial.SerialException, OSError) as exc:
            self.connection_error.emit(str(exc))
            self._close_endpoint()
            return
        if len(self._rx_buffer) + len(data) > 65536:
            self._rx_buffer.clear()
        self._rx_buffer.extend(data)
        while b"\n" in self._rx_buffer:
            line, _, remaining = self._rx_buffer.partition(b"\n")
            self._rx_buffer = bytearray(remaining)
            try:
                text = line.decode("ascii", errors="ignore").strip()
            except UnicodeDecodeError:
                continue
            sample = parse_vario_line(text)
            if sample is not None:
                self.sample_received.emit(sample)

    def stop(self) -> None:
        self._stop_requested = True

    def run(self) -> None:
        self._stop_requested = False
        if not self._open_endpoint():
            self.finished_reading.emit()
            return
        while not self._stop_requested:
            self._read_available()
            if self.endpoint is None:
                break
            self.msleep(10)
        self._close_endpoint()
        self.finished_reading.emit()
