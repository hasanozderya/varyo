# Dual-Core Sensor and Output Separation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Keep barometer/IMU/fusion work pinned to Core 0 and move BLE-adjacent audio/buzzer arbitration to Core 1.

**Architecture:** Core 0 continues to run sensor service, estimator, and flight-state detection. Core 1's existing I2S task owns `Buzzer::update()` and consumes bounded audio events published nonblockingly by the sensor task. BLE stays pinned to Core 1.

**Tech Stack:** ESP32-S3 Arduino, ESP-IDF FreeRTOS queues and pinned tasks, existing SharedState and Buzzer/I2S classes.

**Spec:** `docs/superpowers/specs/2026-12-02-core-separation-design.md`

## Global Constraints

- Core 0 owns the 100 Hz `VarioTask` sensor/fusion loop.
- Core 1 owns BLE, I2S, and buzzer/voice timing.
- Sensor-loop audio and buzzer calls are forbidden; event publication is nonblocking only.
- Preserve existing flight, GPS, altitude, mute, and tone behavior.
- Use no serial command receiver or blocking I2C/serial/I2S wait in Core 0.
- Preserve unrelated working-tree changes.

## Review Focus

- `VarioTask` must not call `Buzzer`, `AudioOutput`, or wait on audio state.
- Audio event queue overflow must drop events without blocking or corrupting continuous tone updates.
- Core-affinity declarations must remain explicit in `main.cpp`.
- Flight start/end, GPS acquire/lost, and altitude limit events must retain existing priority.
- Core-1 output readiness and mute state must suppress or resume tone behavior exactly as before.

---

### Task 1: Add core-affinity and audio-core regression checks

**Files:**
- Create: `test/host/core_separation_checks.py`
- Modify: `test/host/run_host_checks.py`

**Interfaces:**
- Produces: executable Python check that asserts task-core affinity and source boundaries.
- Consumes: `main.cpp`, `vario_task.cpp`, `ble_task.cpp`, `flight_session_controller.cpp`.

- [ ] **Step 1: Write the failing source-boundary check**

Create `test/host/core_separation_checks.py` asserting:

1. `varioTaskFunc` is passed to `xTaskCreatePinnedToCore(..., 0 /* Core 0 */)`.
2. `bleTaskFunc`, `uiTaskFunc`, and `maintenanceTaskFunc` use Core 1.
3. `vario_task.cpp` contains no `Buzzer`, `buzzer_`, or `AudioOutput::`.
4. `flight_session_controller.cpp` contains no `buzzer_`, `Buzzer::`, or `Buzzer`.

- [ ] **Step 2: Run the check and confirm it fails**

Run: `python test/host/core_separation_checks.py`

Expected: FAIL because the sensor task/controller still has buzzer/audio references.

- [ ] **Step 3: Register the check in the host suite**

Add one `subprocess.run` call for `core_separation_checks.py` in `test/host/run_host_checks.py`.

- [ ] **Step 4: Do not implement production code in this task**

Stop after the RED check and suite registration.

### Task 2: Add Core-1 audio event queue and Buzzer owner

**Files:**
- Modify: `src/audio_output.h`
- Modify: `src/audio_output.cpp`
- Test: `test/host/core_separation_checks.py`

**Interfaces:**
- Produces:
  - `enum class AudioEvent : uint8_t { FlightStarted, FlightEnded, GpsAcquired, GpsLost, AltitudeLimitApproaching }`
  - `bool AudioOutput::publishEvent(AudioEvent event)`
- Consumes: existing `Buzzer::playEvent` and `Buzzer::update`.

- [ ] **Step 1: Add failing behavior checks**

Add assertions to `test/host/core_separation_checks.py` that `audio_output.cpp`:

1. Creates `xQueueCreate(4, sizeof(AudioEvent))`.
2. Calls `xQueueSend(..., 0)`.
3. Runs `Buzzer::update()` inside the existing I2S task.
4. Is pinned with `xTaskCreatePinnedToCore(task, ..., 1)`.

- [ ] **Step 2: Run and confirm failure**

Run: `python test/host/core_separation_checks.py`

Expected: FAIL until the queue/Buzzer owner is implemented.

- [ ] **Step 3: Implement the Core-1 queue and Buzzer ownership**

In `audio_output.h`, add `enum class AudioEvent` and `bool publishEvent(AudioEvent)`.

In `audio_output.cpp`:

- Create a four-entry `QueueHandle_t` once from `AudioOutput::begin()`.
- Drain events nonblockingly in the existing I2S task.
- Map each `AudioEvent` to the corresponding `Buzzer::Event`.
- Keep one static `Buzzer` in the I2S task and call `begin()` once.
- Call `Buzzer::update()` from the I2S task using the latest `VarioState` and active tunables.
- If `VarioDebug::MUTE_BUZZER_DURING_DIAG` is true, call `Buzzer::update(0.0f, tunables.audio)`; otherwise call `update(outputVario, tunables.audio, outputReady && audioReady)`.
- If queue creation or task creation fails, no Core-0 call blocks and `publishEvent()` returns false.

- [ ] **Step 4: Run the check**

Run: `python test/host/core_separation_checks.py`

Expected: PASS.

### Task 3: Remove sensor-core Buzzer calls and publish output events

**Files:**
- Modify: `src/vario/flight_session_controller.h`
- Modify: `src/vario/flight_session_controller.cpp`
- Modify: `src/shared_state.h`
- Modify: `src/vario_task.cpp`
- Test: `test/host/core_separation_checks.py`
- Test: `test/host/firmware_checks.cpp.in`

**Interfaces:**
- Consumes: `AudioOutput::publishEvent(AudioEvent)`.
- Produces:
  - `VarioState.audioReady` set by `varioTaskFunc`.
  - Core-0-only flight/GPS/altitude state transitions with nonblocking event publication.

- [ ] **Step 1: Add failing host behavior assertions**

Add assertions to `test/host/firmware_checks.cpp.in` or a dedicated C++ template that:

1. A flight start transition publishes `FlightStarted`.
2. A flight end transition publishes `FlightEnded`.
3. GPS acquire/lost transitions publish the matching events.
4. Altitude-limit detection publishes `AltitudeLimitApproaching`.
5. Queue overflow publishing returns false without blocking or changing the state machine.

- [ ] **Step 2: Run the host suite and confirm failure**

Run: `python test/host/run_host_checks.py`

Expected: FAIL because event publishing and `VarioState.audioReady` do not exist.

- [ ] **Step 3: Refactor the flight controller**

Remove `Buzzer` and `Buzzer::update()` from `FlightSessionController`.

Keep existing flight, GPS, and altitude state-machine updates in Core 0. Replace only buzzer calls with `AudioOutput::publishEvent(...)` calls. Publish each event only once at the existing transition point.

- [ ] **Step 4: Publish continuous output readiness**

Add `bool audioReady = false` to `VarioState`.

In `varioTaskFunc`, set `state.audioReady = VarioEstimator::canEnableVarioAudio(...)` using the same conditions already passed to `FlightSessionController`.

- [ ] **Step 5: Build and run targeted/full verification**

Run:

```powershell
python test/host/core_separation_checks.py
python test/host/run_host_checks.py
pio run -e esp32-s3-devkitc-1
```

Expected: core-separation check passes, existing host suite passes except independently pre-existing BMP388 failures, and firmware build succeeds.
