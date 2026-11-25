"""Run the production math/protocol/audio/settings modules without flashing a board."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source_root = root / "src"
test_root = Path(__file__).resolve().parent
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
