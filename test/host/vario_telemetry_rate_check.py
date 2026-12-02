import re
from pathlib import Path


root = Path(__file__).resolve().parents[2]
runtime_config = (root / "src" / "runtime_config.h").read_text(encoding="utf-8")

match = re.search(r"SERIAL_CSV_HZ\s*=\s*(\d+)", runtime_config)
if match is None:
    raise SystemExit("SERIAL_CSV_HZ is missing")

telemetry_hz = int(match.group(1))
task_match = re.search(r"VARIO_TASK_HZ\s*=\s*(\d+)", runtime_config)
if task_match is None:
    raise SystemExit("VARIO_TASK_HZ is missing")

task_hz = int(task_match.group(1))
assert telemetry_hz > 0, "SERIAL_CSV_HZ must be positive"
assert telemetry_hz <= task_hz, "SERIAL_CSV_HZ must not exceed VARIO_TASK_HZ"
assert telemetry_hz == 50, f"expected 50 Hz telemetry, got {telemetry_hz} Hz"
print("PASS: diagnostic telemetry is 50 Hz within the 100 Hz task rate")
