# Dual-Core Sensor and Output Separation Design

## Intent

Separate real-time barometer/IMU/sensor-fusion work from BLE, serial logging,
I2S rendering, and buzzer/voice timing so communications or audio delays cannot
directly extend the sensor loop.

## Goals

- Pin sensor service and vario fusion to ESP32-S3 Core 0.
- Pin BLE, serial output, UI/GPS, maintenance, I2S audio, and buzzer/voice timing
  to Core 1.
- Remove buzzer and audio API calls from the 100 Hz sensor task.
- Preserve existing flight, GPS, and altitude notification behavior.
- Use bounded, nonblocking cross-core state/event delivery.
- Keep existing 100 Hz sensor timing and watchdog behavior.

## Non-goals

- Moving I2C sensor setup or barometer/IMU updates to Core 1.
- Moving BLE callbacks to Core 0.
- Changing audio sound patterns or flight detection thresholds.
- Retuning the Kalman filter or sensor oversampling.

## Constraints

- ESP32-S3 supports two pinned FreeRTOS cores.
- Shared state already uses short cross-core critical sections.
- Vario task currently owns `FlightSessionController`, including audio event
  triggering and `Buzzer::update()`.
- `Buzzer` directly updates the I2S request state, while the I2S renderer already
  runs on Core 1.
- The BLE task already runs on Core 1 and must not wait for sensor I2C work.

## Approach

Keep `FlightSessionController` on Core 0 only for flight state, GPS event state,
and altitude alert state. Stop calling `Buzzer` from that controller. Publish a
compact audio-event state derived from existing detections. Core 1 owns a small
output task that reads the latest snapshot and dispatches `Buzzer::playEvent`
and `Buzzer::update`.

For exact event delivery, use a four-entry FreeRTOS queue for coarse audio events
and a shared `VarioState` snapshot for the continuous output vario and validity.
Queue writes from Core 0 are nonblocking. The output task coalesces stale events
and still derives continuous tone state from the latest snapshot.

## Parts Remaining

- Add one output task pinned to Core 1.
- Add event queue API isolated from the sensor task.
- Remove buzzer state and audio calls from `FlightSessionController`.
- Verify Core 0 is not delayed by BLE/serial/I2S code.
- Add host checks for core affinity and absence of buzzer calls in the sensor task.
