"""Guide a six-face BMX160 accelerometer calibration from @IMU_AXIS data."""

import argparse
import math
import statistics
import sys
import time

COUNTS_PER_G = 8192.0
BAUD_RATE = 115200
SAMPLES_PER_FACE = 75
MIN_CAPTURE_SAMPLES = 50
MAX_AXIS_STDDEV_COUNTS = 30.0
MIN_FACE_SPAN_G = 1.5
MAX_FACE_SPAN_G = 2.5
CAPTURE_TIMEOUT_S = 20.0
MAX_ATTEMPTS = 3

FACES = (
    ("+X", "Sol kenari asagi koyun; +X ekseni tavana baksin."),
    ("-X", "Sag kenari asagi koyun; -X ekseni tavana baksin."),
    ("+Y", "On kenari asagi koyun; +Y ekseni tavana baksin."),
    ("-Y", "Arka kenari asagi koyun; -Y ekseni tavana baksin."),
    ("+Z", "Cihazi normal konumda, +Z ekseni tavana bakacak sekilde koyun."),
    ("-Z", "Cihazi ters cevirin; -Z ekseni tavana baksin."),
)


def parse_axis_record(line):
    fields = line.strip().split(",")
    if not fields or fields[0] != "@IMU_AXIS":
        return None

    values = {}
    for field in fields[2:]:
        if "=" in field:
            name, value = field.split("=", 1)
            values[name] = value
    if values.get("sample_ok") != "1":
        return None

    try:
        counts = tuple(int(values["raw_cnt_" + axis]) for axis in "xyz")
    except (KeyError, ValueError):
        return None
    if any(value < -32768 or value > 32767 for value in counts):
        return None
    return counts


def summarize_face_samples(samples):
    if len(samples) < MIN_CAPTURE_SAMPLES:
        raise ValueError(
            "Yetersiz gecerli ornek: {} (en az {}).".format(
                len(samples), MIN_CAPTURE_SAMPLES
            )
        )
    if any(len(sample) != 3 for sample in samples):
        raise ValueError("Her ornek uc ham eksen sayimi icermeli.")

    means = tuple(
        statistics.fmean(sample[index] for sample in samples)
        for index in range(3)
    )
    deviations = tuple(
        statistics.pstdev(sample[index] for sample in samples)
        for index in range(3)
    )
    if max(deviations) > MAX_AXIS_STDDEV_COUNTS:
        raise ValueError(
            "Cihaz hareket ediyor veya titresimli (eksensel stddev: "
            "{:.1f}, {:.1f}, {:.1f} count).".format(*deviations)
        )

    magnitude = math.sqrt(sum(value * value for value in means))
    if not 0.70 * COUNTS_PER_G <= magnitude <= 1.30 * COUNTS_PER_G:
        raise ValueError(
            "Olcum normu {:.0f} count; beklenen yaklasik 1g.".format(magnitude)
        )
    return means


def calculate_calibration(face_means):
    expected_faces = {sign + axis for axis in "XYZ" for sign in "+-"}
    missing_faces = sorted(expected_faces.difference(face_means))
    if missing_faces:
        raise ValueError("Eksik yuz olcumleri: " + ", ".join(missing_faces))

    validated_faces = {}
    for face in expected_faces:
        try:
            values = tuple(float(value) for value in face_means[face])
        except (TypeError, ValueError):
            raise ValueError(
                "{} yuz olcumu uc sayisal deger icermeli.".format(face)
            )
        if len(values) != 3 or any(not math.isfinite(value) for value in values):
            raise ValueError(
                "{} yuz olcumu uc sonlu eksen degeri icermeli.".format(face)
            )
        validated_faces[face] = values

    offsets = []
    scales = []
    for index, axis in enumerate("XYZ"):
        positive = validated_faces["+" + axis][index]
        negative = validated_faces["-" + axis][index]

        span = positive - negative
        span_g = span / COUNTS_PER_G
        if not MIN_FACE_SPAN_G <= span_g <= MAX_FACE_SPAN_G:
            raise ValueError(
                "{} ekseni karsilikli yuz farki {:.2f}g; "
                "yuzleri ve eksen yonlerini kontrol edin.".format(axis, span_g)
            )

        offsets.append((positive + negative) / (2.0 * COUNTS_PER_G))
        scales.append((2.0 * COUNTS_PER_G) / span)
    return tuple(offsets), tuple(scales)


def collect_face(port):
    samples = []
    deadline = time.monotonic() + CAPTURE_TIMEOUT_S
    while len(samples) < SAMPLES_PER_FACE and time.monotonic() < deadline:
        line = port.readline().decode("utf-8", errors="replace")
        counts = parse_axis_record(line)
        if counts is not None:
            samples.append(counts)
    if len(samples) < SAMPLES_PER_FACE:
        raise TimeoutError(
            "Sure doldu; yalnizca {} gecerli @IMU_AXIS ornegi alindi. "
            "DEBUG_AXIS ve seri baglantisini kontrol edin.".format(len(samples))
        )
    return summarize_face_samples(samples)


def capture_face(port, face, instruction):
    for attempt in range(1, MAX_ATTEMPTS + 1):
        input(
            "\n{} yukari: {} Sabit tutup Enter'a basin "
            "(deneme {}/{}). ".format(face, instruction, attempt, MAX_ATTEMPTS)
        )
        port.reset_input_buffer()
        time.sleep(0.3)
        port.reset_input_buffer()
        print("Kararli ornekler toplaniyor...")
        try:
            means = collect_face(port)
        except (TimeoutError, ValueError) as error:
            print("Olcum kabul edilmedi: {}".format(error), file=sys.stderr)
            if attempt == MAX_ATTEMPTS:
                raise
            print("Cihazi sabitleyip ayni yuz icin tekrar deneyin.")
            continue

        print(
            "{} ortalama ham sayimlar: X={:.1f}, Y={:.1f}, Z={:.1f}".format(
                face, *means
            )
        )
        return means
    raise RuntimeError("{} yuzu icin olcum alinamadi.".format(face))


def print_calibration(offsets, scales, inverted_axes=(False, False, False)):
    body_offsets = (-offsets[1], -offsets[0], offsets[2])
    body_offsets = tuple(-value if inverted else value
                         for value, inverted in zip(body_offsets, inverted_axes))
    body_scales = (scales[1], scales[0], scales[2])
    print("\nImuFusionConfig icine kopyalayin (fusion eksenleri):")
    print("INVERT_AX/AY/AZ: {}/{}/{}".format(*(int(value) for value in inverted_axes)))
    print(
        "float accelOffsetG[3] = {{{:.6f}f, {:.6f}f, {:.6f}f}};".format(
            *body_offsets
        )
    )
    print(
        "float accelScale[3] = {{{:.6f}f, {:.6f}f, {:.6f}f}};".format(
            *body_scales
        )
    )
    print("Bunlar yalnizca ivmeolcer XYZ kalibrasyonudur; NVS'ye yazilmaz.")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="Seri port, or. COM5")
    parser.add_argument("--invert-ax", action="store_true", help="Firmware'de INVERT_AX=1 ise")
    parser.add_argument("--invert-ay", action="store_true", help="Firmware'de INVERT_AY=1 ise")
    parser.add_argument("--invert-az", action="store_true", help="Firmware'de INVERT_AZ=1 ise")
    args = parser.parse_args(argv)

    try:
        import serial
    except ImportError:
        print(
            "pyserial bulunamadi. Scripti PlatformIO Python ortami ile calistirin.",
            file=sys.stderr,
        )
        return 2

    port = serial.Serial(port=None, baudrate=BAUD_RATE, timeout=1)
    port.dtr = False
    port.rts = False
    port.port = args.port
    try:
        port.open()
    except serial.SerialException as error:
        print("Seri port acilamadi: {}".format(error), file=sys.stderr)
        return 2

    try:
        print(
            "BMX160 +/-4g kalibrasyonu: {} count/g, 115200 baud.".format(
                int(COUNTS_PER_G)
            )
        )
        print("Eksen referansi: +X sag, +Y arka, +Z yukari.")
        print("Firmware INVERT_AX/AY/AZ degerleri: {}/{}/{} (eslestigini dogrulayin).".format(
            int(args.invert_ax), int(args.invert_ay), int(args.invert_az)
        ))
        print(
            "Cihazi duz ve sert bir zeminde, belirtilen alti yuz konumunda "
            "hareketsiz tutun."
        )
        face_means = {}
        for face, instruction in FACES:
            face_means[face] = capture_face(port, face, instruction)
        offsets, scales = calculate_calibration(face_means)
        print_calibration(offsets, scales, (args.invert_ax, args.invert_ay, args.invert_az))
        return 0
    except KeyboardInterrupt:
        print("\nKalibrasyon kullanici tarafindan iptal edildi.", file=sys.stderr)
        return 130
    except (ValueError, TimeoutError, RuntimeError, serial.SerialException) as error:
        print("Kalibrasyon basarisiz: {}".format(error), file=sys.stderr)
        return 1
    finally:
        port.close()


if __name__ == "__main__":
    raise SystemExit(main())
