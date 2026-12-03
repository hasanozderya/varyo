"""Run the production math/protocol/audio/settings modules without flashing a board."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
source_root = root / "src"
test_root = Path(__file__).resolve().parent
subprocess.run([sys.executable, str(test_root / "imu_axis_log_schema_check.py")], check=True)
subprocess.run([sys.executable, str(test_root / "calibrate_accel_checks.py")], check=True)
subprocess.run([sys.executable, str(test_root / "core_separation_checks.py")], check=True)
subprocess.run([sys.executable, str(test_root / "vario_telemetry_rate_check.py")], check=True)
subprocess.run([sys.executable, str(test_root / "pressure_analysis_checks.py")], check=True)
subprocess.run([sys.executable, str(test_root / "pressure_serial_checks.py")], check=True)
subprocess.run([sys.executable, str(test_root / "pressure_analyzer_ui_check.py")],
               check=True,
               env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
cjson_override = os.environ.get("CJSON_SOURCE_DIR")
cjson_candidates = ([Path(cjson_override)] if cjson_override else
    list((Path.home() / ".platformio/packages").glob("framework-espidf*/components/json/cJSON")))
cjson = next((p for p in cjson_candidates if (p / "cJSON.c").is_file() and (p / "cJSON.h").is_file()), None)
if cjson is None:
    raise SystemExit("Real cJSON sources not found. Set CJSON_SOURCE_DIR to the directory containing cJSON.c and cJSON.h.")
sources = [source_root / name for name in (
    "sensor_fusion.cpp", "shared_state.cpp", "ble_protocol.cpp", "ble_commands.cpp",
    "buzzer.cpp", "audio_pcm.cpp", "generated/voice_prompts.cpp", "tunables.cpp",
    "flight_state.cpp", "xctrack_protocol.cpp", "trend_buffer.cpp", "debug_log.cpp",
    "display.cpp", "vario/flight_session_controller.cpp", "remote_id.cpp", "remote_id_store.cpp",
    "vendor/opendroneid/opendroneid.c"
)]
sources.append(cjson / "cJSON.c")
with tempfile.TemporaryDirectory(prefix="vario-cpp-checks-") as directory:
    out = Path(directory)
    test = out / "firmware_checks.cpp"
    shutil.copyfile(test_root / "firmware_checks.cpp.in", test)
    sources.append(test)
    xc_test = out / "xctrack_checks.cpp"
    shutil.copyfile(test_root / "xctrack_checks.cpp.in", xc_test)
    sources.append(xc_test)
    stability_test = out / "stability_checks.cpp"
    shutil.copyfile(test_root / "stability_checks.cpp.in", stability_test)
    sources.append(stability_test)
    sensor_test = out / "sensor_selection_checks.cpp"
    shutil.copyfile(test_root / "sensor_selection_checks.cpp.in", sensor_test)
    sources.append(sensor_test)
    command_test = out / "command_checks.cpp"
    shutil.copyfile(test_root / "command_checks.cpp.in", command_test)
    sources.append(command_test)
    remote_test = out / "remote_id_checks.cpp"
    shutil.copyfile(test_root / "remote_id_checks.cpp.in", remote_test)
    sources.append(remote_test)
    display_test = out / "display_selection_checks.cpp"
    shutil.copyfile(test_root / "display_selection_checks.cpp.in", display_test)
    sources.append(display_test)
    display_default_test = out / "display_default_checks.cpp"
    shutil.copyfile(test_root / "display_default_checks.cpp.in", display_default_test)
    sources.append(display_default_test)

    fusion_test = out / "imu_fusion_checks.cpp"
    shutil.copyfile(test_root / "imu_fusion_checks.cpp.in", fusion_test)
    fusion_executable = out / ("imu_fusion_checks.exe" if os.name == "nt" else "imu_fusion_checks")

    if os.name == "nt":
        vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
        vs = Path(subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires",
            "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip())
        vc = sorted((vs / "VC/Tools/MSVC").iterdir())[-1]
        kits = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10"
        sdk = sorted((kits / "Include").iterdir())[-1].name
        binary = vc / "bin/Hostx64/x64"
        env = os.environ.copy()
        env["PATH"] = str(binary) + os.pathsep + env["PATH"]
        includes = [test_root / "stubs", source_root, cjson, vc / "include"] + [kits / "Include" / sdk / x for x in ("ucrt", "shared", "um")]
        libs = [vc / "lib/x64"] + [kits / "Lib" / sdk / x / "x64" for x in ("ucrt", "um")]
    else:
        binary = None
        env = None
        includes = [test_root / "stubs", source_root, cjson]
        libs = []

    for name in ("power_button_checks", "power_sequence_checks", "audio_pcm_checks"):
        test = test_root / (name + ".cpp")
        executable = out / (name + (".exe" if os.name == "nt" else ""))
        extra_sources = ([source_root / "audio_pcm.cpp", source_root / "buzzer.cpp",
                          source_root / "generated/voice_prompts.cpp"]
                         if name == "audio_pcm_checks" else [])
        if os.name == "nt":
            command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17",
                       *["/I" + str(p) for p in includes], str(test), *map(str, extra_sources),
                       "/Fo" + str(out) + "\\", "/Fe" + str(executable), "/link"]
            command += ["/LIBPATH:" + str(p) for p in libs]
        else:
            command = ["c++", "-std=c++17", "-Wall", "-Wextra",
                       "-I" + str(test_root / "stubs"), "-I" + str(source_root),
                       str(test), *map(str, extra_sources), "-o", str(executable)]
        subprocess.run(command, cwd=out, env=env, check=True)
        subprocess.run([str(executable)], cwd=out, check=True)

    if os.name == "nt":
        fusion_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                          "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"]
        fusion_command += ["/I" + str(p) for p in includes]
        fusion_command += [str(source_root / "imus/ImuFusion.cpp"), str(fusion_test)]
        fusion_command += ["/Fo" + str(out) + "\\", "/Fe" + str(fusion_executable), "/link"]
        fusion_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        fusion_command = ["c++", "-std=c++17", "-Wall", "-Wextra",
                          "-I" + str(source_root), "-I" + str(test_root / "stubs"),
                          str(source_root / "imus/ImuFusion.cpp"),
                          str(fusion_test), "-o", str(fusion_executable)]
    subprocess.run(fusion_command, cwd=out, env=env, check=True)
    subprocess.run([str(fusion_executable)], cwd=out, check=True)

    imu_test = out / "bmi160_checks.cpp"
    shutil.copyfile(test_root / "bmi160_checks.cpp.in", imu_test)
    imu_executable = out / ("bmi160_checks.exe" if os.name == "nt" else "bmi160_checks")
    imu_includes = [test_root / "imu_stubs"] + includes
    if os.name == "nt":
        imu_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                       "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"]
        imu_command += ["/I" + str(p) for p in imu_includes]
        imu_command += [str(source_root / "imus/bmi160.cpp"), str(imu_test)]
        imu_command += ["/Fo" + str(out) + "\\", "/Fe" + str(imu_executable), "/link"]
        imu_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        imu_command = ["c++", "-std=c++17", "-Wall", "-Wextra"]
        imu_command += ["-I" + str(p) for p in imu_includes]
        imu_command += [str(source_root / "imus/bmi160.cpp"), str(imu_test),
                        "-o", str(imu_executable)]
    subprocess.run(imu_command, cwd=out, env=env, check=True)
    subprocess.run([str(imu_executable)], cwd=out, check=True)

    calibration_test = out / "imu_calibration_checks.cpp"
    shutil.copyfile(test_root / "imu_calibration_checks.cpp.in", calibration_test)
    calibration_executable = out / ("imu_calibration_checks.exe" if os.name == "nt" else "imu_calibration_checks")
    calibration_includes = [test_root / "imu_stubs"] + includes
    if os.name == "nt":
        calibration_dir = out / "imu-calibration-objects"
        calibration_dir.mkdir()
        calibration_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                               "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"]
        calibration_command += ["/I" + str(p) for p in calibration_includes]
        calibration_command += [str(source_root / "imus/imu.cpp"),
                                str(source_root / "imus/bmi160.cpp"),
                                str(source_root / "debug_log.cpp"), str(calibration_test)]
        calibration_command += ["/Fo" + str(calibration_dir) + "\\",
                                "/Fe" + str(calibration_executable), "/link"]
        calibration_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        calibration_command = ["c++", "-std=c++17", "-Wall", "-Wextra"]
        calibration_command += ["-I" + str(p) for p in calibration_includes]
        calibration_command += [str(source_root / "imus/imu.cpp"),
                                str(source_root / "imus/bmi160.cpp"),
                                str(source_root / "debug_log.cpp"), str(calibration_test),
                                "-o", str(calibration_executable)]
    subprocess.run(calibration_command, cwd=out, env=env, check=True)
    subprocess.run([str(calibration_executable)], cwd=out, check=True)
    if "--stop-after-imu" in sys.argv:
        raise SystemExit(0)

    tunables_test = out / "tunables_ram_checks.cpp"
    shutil.copyfile(test_root / "tunables_ram_checks.cpp.in", tunables_test)
    tunables_executable = out / ("tunables_ram_checks.exe" if os.name == "nt" else "tunables_ram_checks")
    if os.name == "nt":
        tunables_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                            "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"]
        tunables_command += ["/I" + str(p) for p in includes]
        tunables_command += [str(source_root / "tunables.cpp"), str(source_root / "debug_log.cpp"),
                             str(tunables_test)]
        tunables_command += ["/Fo" + str(out) + "\\", "/Fe" + str(tunables_executable), "/link"]
        tunables_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        tunables_command = ["c++", "-std=c++17", "-Wall", "-Wextra",
                            *["-I" + str(p) for p in includes]]
        tunables_command += [str(source_root / "tunables.cpp"), str(source_root / "debug_log.cpp"),
                             str(tunables_test),
                             "-o", str(tunables_executable)]
    subprocess.run(tunables_command, cwd=out, env=env, check=True)
    subprocess.run([str(tunables_executable)], cwd=out, check=True)

    bmp_test = out / "bmp3xx_checks.cpp"
    shutil.copyfile(test_root / "bmp3xx_checks.cpp.in", bmp_test)
    bmp_executable = out / ("bmp3xx_checks.exe" if os.name == "nt" else "bmp3xx_checks")
    bmp_includes = [test_root / "bmp3xx_stubs"] + includes
    if os.name == "nt":
        bmp_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                       "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"]
        bmp_command += ["/I" + str(p) for p in bmp_includes]
        bmp_command += [str(source_root / "barometers/bmp3xx_barometer.cpp"), str(bmp_test)]
        bmp_command += ["/Fo" + str(out) + "\\", "/Fe" + str(bmp_executable), "/link"]
        bmp_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        bmp_command = ["c++", "-std=c++17", "-Wall", "-Wextra"]
        bmp_command += ["-I" + str(p) for p in bmp_includes]
        bmp_command += [str(source_root / "barometers/bmp3xx_barometer.cpp"),
                        str(bmp_test), "-o", str(bmp_executable)]
    subprocess.run(bmp_command, cwd=out, env=env, check=True)
    subprocess.run([str(bmp_executable)], cwd=out, check=True)

    ili_display_test = out / "display_ili9341_checks.cpp"
    shutil.copyfile(test_root / "display_ili9341_checks.cpp.in", ili_display_test)
    ili_display_executable = out / ("display_ili9341_checks.exe" if os.name == "nt" else "display_ili9341_checks")
    if os.name == "nt":
        ili_display_dir = out / "ili-display-objects"
        ili_display_dir.mkdir()
        ili_display_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                               "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS", "/DVARIO_DISPLAY_TYPE=1"]
        ili_display_command += ["/I" + str(p) for p in includes]
        ili_display_command += [str(source_root / "display.cpp"), str(ili_display_test)]
        ili_display_command += ["/Fo" + str(ili_display_dir) + "\\", "/Fe" + str(ili_display_executable), "/link"]
        ili_display_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        ili_display_command = ["c++", "-std=c++17", "-Wall", "-Wextra", "-DVARIO_DISPLAY_TYPE=1",
                               "-I" + str(test_root / "stubs"), "-I" + str(source_root)]
        ili_display_command += [str(source_root / "display.cpp"), str(ili_display_test),
                                "-o", str(ili_display_executable)]
    subprocess.run(ili_display_command, cwd=out, env=env, check=True)
    subprocess.run([str(ili_display_executable)], cwd=out, check=True)

    for gps_flag in ("1", "0"):
        gps_variant = out / f"gps_selection_checks_{gps_flag}.cpp"
        shutil.copyfile(test_root / "gps_selection_checks.cpp.in", gps_variant)
        gps_executable = out / ("gps_selection_checks.exe" if os.name == "nt" else "gps_selection_checks")
        if os.name == "nt":
            gps_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                           "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS", "/DVARIO_ENABLE_GPS=" + gps_flag]
            gps_command += ["/I" + str(p) for p in includes]
            gps_command += [str(gps_variant)]
            gps_command += ["/Fo" + str(out) + "\\", "/Fe" + str(gps_executable), "/link"]
            gps_command += ["/LIBPATH:" + str(p) for p in libs]
        else:
            gps_command = ["c++", "-std=c++17", "-Wall", "-Wextra", "-DVARIO_ENABLE_GPS=" + gps_flag,
                           "-I" + str(test_root / "stubs"), "-I" + str(source_root), "-I" + str(cjson),
                           str(gps_variant), "-o", str(gps_executable)]
        subprocess.run(gps_command, cwd=out, env=env, check=True)
        subprocess.run([str(gps_executable)], cwd=out, check=True)

    if os.name == "nt":
        executable = out / "firmware_checks.exe"
        command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"]
        command += ["/I" + str(p) for p in includes] + [str(p) for p in sources]
        command += ["/Fo" + str(out) + "\\", "/Fe" + str(executable), "/link"] + ["/LIBPATH:" + str(p) for p in libs]
    else:
        executable = out / "firmware_checks"
        command = ["c++", "-std=c++17", "-Wall", "-Wextra", "-I" + str(test_root / "stubs"), "-I" + str(source_root), "-I" + str(cjson)]
        command += [str(p) for p in sources] + ["-o", str(executable)]
    subprocess.run(command, cwd=out, env=env, check=True)
    subprocess.run([str(executable)], cwd=out, check=True)

    display_test = out / "display_st7565_checks.cpp"
    shutil.copyfile(test_root / "display_st7565_checks.cpp.in", display_test)
    display_executable = out / ("display_st7565_checks.exe" if os.name == "nt" else "display_st7565_checks")
    if os.name == "nt":
        display_dir = out / "display-objects"
        display_dir.mkdir()
        display_command = [str(binary / "cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/W4",
                           "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS", "/DVARIO_DISPLAY_TYPE=2"]
        display_command += ["/I" + str(p) for p in includes]
        display_command += [str(source_root / "display.cpp"), str(display_test)]
        display_command += ["/Fo" + str(display_dir) + "\\", "/Fe" + str(display_executable), "/link"]
        display_command += ["/LIBPATH:" + str(p) for p in libs]
    else:
        display_command = ["c++", "-std=c++17", "-Wall", "-Wextra", "-DVARIO_DISPLAY_TYPE=2",
                           "-I" + str(test_root / "stubs"), "-I" + str(source_root)]
        display_command += [str(source_root / "display.cpp"), str(display_test), "-o", str(display_executable)]
    subprocess.run(display_command, cwd=out, env=env, check=True)
    subprocess.run([str(display_executable)], cwd=out, check=True)
