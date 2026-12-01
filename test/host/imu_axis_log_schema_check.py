from pathlib import Path
import re


source_path = Path(__file__).resolve().parents[2] / "src" / "vario_task.cpp"
source = source_path.read_text(encoding="utf-8")
start = source.index('"@IMU_AXIS,')
end = source.index(");", start) + len(");")
axis_log_call = source[start:end]

assert "ready=%u,sample_ok=%u," in axis_log_call, (
    "@IMU_AXIS must identify successful samples separately from fusion readiness"
)
assert re.search(
    r"estimate\.imuStartupReady\s*\?\s*1u\s*:\s*0u\s*,\s*"
    r"estimate\.lastImuSampleOk\s*\?\s*1u\s*:\s*0u\s*,",
    axis_log_call,
), "@IMU_AXIS sample_ok must use lastImuSampleOk immediately after ready"
assert "kalman_vario=%.4f,raw_cnt_x=%d,raw_cnt_y=%d,raw_cnt_z=%d\\n" in axis_log_call, (
    "@IMU_AXIS must append signed-decimal raw counts after all existing fields"
)
assert re.search(
    r"estimate\.kalmanVarioMps\s*,\s*"
    r"estimate\.rawAccelCounts\[0\]\s*,\s*"
    r"estimate\.rawAccelCounts\[1\]\s*,\s*"
    r"estimate\.rawAccelCounts\[2\]\);",
    axis_log_call,
), "@IMU_AXIS raw count fields must use the matching sensor-axis estimates"

print("PASS: @IMU_AXIS logs sample_ok and appended signed raw-count fields")
