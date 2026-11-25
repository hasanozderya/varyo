# Task 1: GPS Selection Host Check Report

## Scope
- Added `test/host/gps_selection_checks.cpp.in` exercising the compile-time contract for `VARIO_ENABLE_GPS` and GPS pins.
- Updated `test/host/display_selection_checks.cpp.in` ST7565 `Pins::SPI_*` assertions from `14/15` to `1/2/3` without changing the existing display checks.
- Extended `test/host/run_host_checks.py` to compile the GPS selection file with `-DVARIO_ENABLE_GPS=1` and `-DVARIO_ENABLE_GPS=0` on both Windows and non-Windows hosts.

## TDD validation (red before production implementation)
Command run:
`python test/host/run_host_checks.py`

Observed failure (exact compile evidence):
```
gps_selection_checks_1.cpp
C:\Users\ozder\AppData\Local\Temp\vario-cpp-checks-hc5z5scl\gps_selection_checks_1.cpp(15): error C2039: 'GPS_RX': bir 'Pins' üyesi değil
C:\Users\ozder\Documents\PlatformIO\Projects\varyo\src\hardware_config.h(112): note: 'Pins' bildirimine bakın
C:\Users\ozder\AppData\Local\Temp\vario-cpp-checks-hc5z5scl\gps_selection_checks_1.cpp(16): error C2039: 'GPS_TX': bir 'Pins' üyesi değil
C:\Users\ozder\Documents\PlatformIO\Projects\varyo\src\hardware_config.h(112): note: 'Pins' bildirimine bakın
```
This is the expected red state for Task 1: the host contract is in place, but the macro implementation is intentionally not yet provided.

## Non-goals for this task
- No production changes to `src/hardware_config.h`.
- No changes to `platformio.ini`.
- No implementation of the production GPS enable/disable macro; that remains for Task 2.

## Fix round 1: invalid disabled-membership test removed

### Corrected contract
- Removed the `GPS_RX_VALUE` / `GPS_TX_VALUE` aliases and their `defined()` checks from `test/host/gps_selection_checks.cpp.in`.
- Added a valid preprocessor visibility contract:
  - when `VARIO_ENABLE_GPS != 0`, require `VARIO_GPS_PINS_AVAILABLE` to be defined and assert `Pins::GPS_RX == 0` and `Pins::GPS_TX == 1`.
  - when `VARIO_ENABLE_GPS == 0`, require `VARIO_GPS_PINS_AVAILABLE` to be absent without referencing `Pins::GPS_RX` or `Pins::GPS_TX`.
- Kept the SPI assertions at `Pins::SPI_SCK == 1`, `Pins::SPI_MOSI == 2`, and `Pins::SPI_MISO == 3`.

### Validation command
`python test/host/run_host_checks.py`

### Output
```text
gps_selection_checks_1.cpp
C:\Users\ozder\AppData\Local\Temp\vario-cpp-checks-go1mivqt\gps_selection_checks_1.cpp(13): fatal error C1189: #error:  "VARIO_GPS_PINS_AVAILABLE must be defined when GPS is enabled"
Traceback (most recent call last):
  File "C:\Users\ozder\Documents\PlatformIO\Projects\varyo\test\host\run_host_checks.py", line 85, in <module>
    subprocess.run(gps_command, cwd=out, env=env, check=True)
    File "C:\Python314\Lib\subprocess.py", line 578, in run
      raise CalledProcessError(retcode, process.args,
                             output=stdout, stderr=stderr)
subprocess.CalledProcessError: Command '['C:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Tools\\MSVC\\14.44.35207\\bin\\Hostx64\\x64\\cl.exe', '/nologo', '/EHsc', '/std:c++17', '/W4', '/DNOMINMAX', '/D_CRT_SECURE_NO_WARNINGS', '/DVARIO_ENABLE_GPS=1', '/IC:\\Users\\ozder\\Documents\\PlatformIO\\Projects\\varyo\\test\\host\\stubs', '/IC:\\Users\\ozder\\Documents\\PlatformIO\\Projects\\varyo\\src', '/IC:\\Users\\ozder\\.platformio\\packages\\framework-espidf\\components\\json\\cJSON', '/IC:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Tools\\MSVC\\14.44.35207\\include', '/IC:\\Program Files (x86)\\Windows Kits\\10\\Include\\10.0.26100.0\\ucrt', '/IC:\\Program Files (x86)\\Windows Kits\\10\\Include\\10.0.26100.0\\shared', '/IC:\\Program Files (x86)\\Windows Kits\\10\\Include\\10.0.26100.0\\um', 'C:\\Users\\ozder\\AppData\\Local\\Temp\\vario-cpp-checks-go1mivqt\\gps_selection_checks_1.cpp', '/FoC:\\Users\\ozder\\AppData\\Local\\Temp\\vario-cpp-checks-go1mivqt\\', '/FeC:\\Users\\ozder\\AppData\\Local\\Temp\\vario-cpp-checks-go1mivqt\\gps_selection_checks.exe', '/link', '/LIBPATH:C:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Tools\\MSVC\\14.44.35207\\lib\\x64', '/LIBPATH:C:\\Program Files (x86)\\Windows Kits\\10\\Lib\\10.0.26100.0\\ucrt\\x64', '/LIBPATH:C:\\Program Files (x86)\\Windows Kits\\10\\Lib\\10.0.26100.0\\um\\x64']' returned non-zero exit status 2.
``` 
This is the expected red state for the fix round: the host check now rejects the missing implementation precisely, without the invalid disabled-membership test.
