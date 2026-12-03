import re
from pathlib import Path


root = Path(__file__).resolve().parents[2]
main = (root / "src" / "main.cpp").read_text(encoding="utf-8")
vario_task = (root / "src" / "vario_task.cpp").read_text(encoding="utf-8")
controller = (root / "src" / "vario" / "flight_session_controller.cpp").read_text(encoding="utf-8")


for task_name, core in (
    ("varioTaskFunc", "0"),
    ("bleTaskFunc", "1"),
    ("uiTaskFunc", "1"),
    ("maintenanceTaskFunc", "1"),
):
    call = re.search(
        rf'xTaskCreatePinnedToCore\(\s*{task_name}\b[^;]*?Core {core}\b',
        main,
        re.S,
    )
    if call is None:
        call = re.search(
            rf'xTaskCreatePinnedToCore\(\s*{task_name}\b[^;]*?,\s*[^,\n]+,\s*[^,\n]+,\s*{core}\b',
            main,
            re.S,
        )
    assert call is not None, f"{task_name} must remain pinned to Core {core}"

assert "Buzzer" not in vario_task, "vario_task.cpp must not own Buzzer calls"
assert "buzzer_" not in vario_task, "vario_task.cpp must not contain buzzer state"
assert "AudioOutput::" not in vario_task, "vario_task.cpp must not call AudioOutput"

audio_output = (root / "src" / "audio_output.cpp").read_text(encoding="utf-8")
assert "xQueueCreate(4, sizeof(AudioEvent))" in audio_output, (
    "AudioOutput task must own a bounded four-entry audio-event queue"
)
assert "xQueueSend(" in audio_output and ", 0)" in audio_output, (
    "audio event publication must be nonblocking"
)
assert "buzzer.update(" in audio_output, (
    "Core-1 I2S task must own continuous Buzzer::update"
)
assert re.search(r'xTaskCreatePinnedToCore\(\s*task\b[^;]*?,\s*[^,\n]+,\s*[^,\n]+,\s*1\)', audio_output, re.S), (
    "I2S task must remain pinned to Core 1"
)
assert "eventPriority" in audio_output, "I2S task must coalesce queued events by priority"
assert "xQueueReceive" in audio_output, "I2S task must drain bounded event queue"

assert "Buzzer" not in controller, "flight_session_controller.cpp must not own Buzzer"
assert "buzzer_" not in controller, "flight_session_controller.cpp must not contain buzzer state"

shared_state = (root / "src" / "shared_state.cpp").read_text(encoding="utf-8")
assert "s.audioReady = false" in shared_state, (
    "stale or invalid sensor snapshots must clear audioReady"
)

runtime_config = (root / "src" / "runtime_config.h").read_text(encoding="utf-8")
assert "constexpr bool BLE_ENABLED" in runtime_config, (
    "BLE advertising must have a runtime_config compile-time switch"
)
platformio = (root / "platformio.ini").read_text(encoding="utf-8")
assert "[env:esp32-s3-devkitc-1-no-ble]" in platformio, (
    "a no-BLE build environment must be available"
)
assert "-DVARIO_ENABLE_BLE=0" in platformio, (
    "the no-BLE environment must disable BLE at compile time"
)
if "BLE_ENABLED" in main:
    assert "if (VarioDebug::BLE_ENABLED)" in main, (
        "disabled BLE must prevent bleTaskFunc allocation"
    )

print("PASS: Core 0 sensor and Core 1 BLE/UI/maintenance affinity boundaries")
