from contextlib import redirect_stdout
from io import StringIO
import sys
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))

from calibrate_accel import (
    calculate_calibration,
    main as calibration_main,
    parse_axis_record,
    print_calibration,
    summarize_face_samples,
)


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def main():
    line = (
        "@IMU_AXIS,123,ready=1,sample_ok=1,ax=0.0,ay=0.0,az=1.0,"
        "gx=0.0,gy=0.0,gz=0.0,roll=0.0,pitch=0.0,world_raw=0.0,"
        "world_lpf=0.0,kp=0.8,corr=1,kalman_vario=0.0,"
        "raw_cnt_x=-200,raw_cnt_y=350,raw_cnt_z=8192"
    )
    check(parse_axis_record(line) == (-200, 350, 8192),
          "parse signed raw sensor counts from a valid sample")
    check(parse_axis_record(line.replace("sample_ok=1", "sample_ok=0")) is None,
          "ignore invalid IMU samples")
    check(parse_axis_record("@VARIO,123,100000.0") is None,
          "ignore unrelated serial lines")

    stable_samples = [(100, -200, 8150 + (index % 5) - 2) for index in range(75)]
    means = summarize_face_samples(stable_samples)
    check(abs(means[0] - 100) < 1e-9 and abs(means[1] + 200) < 1e-9,
          "average stable samples for one face")
    try:
        moving_samples = [(index % 2 * 100, 0, 8192) for index in range(75)]
        summarize_face_samples(moving_samples)
    except ValueError:
        pass
    else:
        raise AssertionError("reject a moving device during a capture window")

    face_means = {
        "+X": (8200.0, -400.0, 600.0),
        "-X": (-7800.0, -400.0, 600.0),
        "+Y": (200.0, 7800.0, 600.0),
        "-Y": (200.0, -8600.0, 600.0),
        "+Z": (200.0, -400.0, 9000.0),
        "-Z": (200.0, -400.0, -7800.0),
    }
    offsets, scales = calculate_calibration(face_means)
    expected_offsets = (200 / 8192, -400 / 8192, 600 / 8192)
    expected_scales = (16384 / 16000, 16384 / 16400, 16384 / 16800)
    check(all(abs(actual - expected) < 1e-6
              for actual, expected in zip(offsets, expected_offsets)),
          "calculate sensor-axis offsets from opposite-face midpoints")
    check(all(abs(actual - expected) < 1e-6
              for actual, expected in zip(scales, expected_scales)),
          "calculate per-axis scales from opposite-face spans")

    output = StringIO()
    with redirect_stdout(output):
        print_calibration(offsets, scales)
    check("float accelOffsetG[3] = {0.048828f, -0.024414f, 0.073242f};" in output.getvalue(),
          "printed offsets match the firmware body axes")
    check("float accelScale[3] = {0.999024f, 1.024000f, 0.975238f};" in output.getvalue(),
          "printed scales follow the mapped axes")

    output = StringIO()
    with redirect_stdout(output):
        print_calibration(offsets, scales, (True, False, True))
    check("float accelOffsetG[3] = {-0.048828f, -0.024414f, -0.073242f};" in output.getvalue(),
          "printed offsets account for configured body-axis inversions")
    check("float accelScale[3] = {0.999024f, 1.024000f, 0.975238f};" in output.getvalue(),
          "axis inversion does not change scale")

    class FakeSerial:
        def __init__(self, port, baudrate, timeout):
            pass

        def open(self):
            pass

        def close(self):
            pass

    output = StringIO()
    with patch.dict(sys.modules, {"serial": SimpleNamespace(Serial=FakeSerial)}), \
            patch("calibrate_accel.capture_face",
                  side_effect=lambda port, face, instruction: face_means[face]), \
            redirect_stdout(output):
        result = calibration_main(["--port", "COM5", "--invert-ax", "--invert-ay", "--invert-az"])
    check(result == 0 and
          "float accelOffsetG[3] = {-0.048828f, 0.024414f, -0.073242f};" in output.getvalue(),
          "CLI inversion flags affect the calibration copied into firmware")

    try:
        calculate_calibration({"+X": face_means["+X"]})
    except ValueError:
        pass
    else:
        raise AssertionError("reject calibration data missing opposing faces")

    malformed_faces = dict(face_means)
    malformed_faces["+Y"] = (200.0, 7800.0)
    try:
        calculate_calibration(malformed_faces)
    except ValueError:
        pass
    else:
        raise AssertionError("reject face measurements missing an axis")

    print("PASS: guided accelerometer calibration parsing and math checks")


if __name__ == "__main__":
    main()
