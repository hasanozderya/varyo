import sys
from pathlib import Path

from PyQt6 import QtCore


root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "tools"))

import vario_pressure_serial as serial_module
from vario_pressure_serial import SerialReader


class FakeSerial:
    def __init__(self, chunks):
        self.chunks = list(chunks)
        self.in_waiting = 0
        self.closed = False
        self.write_called = False

    def read(self, count):
        if not self.chunks:
            return b""
        chunk = self.chunks.pop(0)
        self.in_waiting = len(chunk)
        return chunk

    def close(self):
        self.closed = True


def test_reader_reuses_parser_and_never_writes(monkeypatch):
    valid = (
        b"@VARIO,1000000,0.020000,42,101325.0,23.4,100.000,0.100,"
        b"99.900,0.110,0.120,9.806,1.2,-1.3,0.01,"
        b"123456,654321,650000,0.50,0,0,0,1,0.01,0.02,1.00,0.001\n"
    )
    fake = FakeSerial([valid, b"malformed\n", b""])
    monkeypatch.setattr(serial_module.serial, "Serial", lambda *args, **kwargs: fake)

    reader = SerialReader("COM3", 115200)
    emitted = []
    reader.sample_received.connect(emitted.append)
    reader._open_endpoint()
    reader._read_available()

    assert len(emitted) == 1
    assert not fake.write_called
    reader.stop()
    reader._close_endpoint()
    assert fake.closed


def test_disconnect_error(monkeypatch):
    class Disconnected:
        def __init__(self):
            self.closed = False

        def close(self):
            self.closed = True

    endpoint = Disconnected()

    def raise_serial(*args, **kwargs):
        raise serial_module.serial.SerialException("port unavailable")

    monkeypatch.setattr(serial_module.serial, "Serial", raise_serial)
    reader = SerialReader("COM404", 115200)
    errors = []
    reader.connection_error.connect(errors.append)
    reader._open_endpoint()
    assert len(errors) == 1
    assert "port unavailable" in errors[0]


def test_receive_buffer_is_bounded():
    reader = SerialReader("COM3", 115200)
    reader._rx_buffer = bytearray(b"x" * 70000)
    reader.endpoint = type("Endpoint", (), {"read": lambda self, count: b"", "close": lambda self: None})()
    reader._read_available()
    assert len(reader._rx_buffer) <= 65536


if __name__ == "__main__":
    class MonkeyPatch:
        def setattr(self, obj, name, value):
            setattr(obj, name, value)

    test_reader_reuses_parser_and_never_writes(MonkeyPatch())
    test_disconnect_error(MonkeyPatch())
    test_receive_buffer_is_bounded()
    print("PASS: serial reader checks")
