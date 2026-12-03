# Android Audio Settings Design

## Intent

Allow pilots to configure the device's vario audio from the Android app and persist it across ESP32 restarts.

## Goals

- Replace the existing broad audio editor with controls for the requested pilot settings.
- Persist the complete pilot-facing audio configuration in ESP32 NVS.
- Preserve the `MAX98357A` mono I2S output and the existing 16 kHz synthesis behavior.
- Keep `MASTER_GAIN` capped at 55 percent hardware amplitude.

## Non-goals

- Remove sensor fusion controls or flight telemetry.
- Expose altitude-voice alerts, weak-lift notification, sink hysteresis, or strong-sink alarm in the simplified audio editor.
- Change Turkish clips or MAX98357A wiring.

## Anti-goals

- No silent fallback after invalid settings.
- No RAM-only audio settings.
- No duplicate or conflicting BLE audio fields.

## Constraints

- `volume`: integer 0–100. Zero mutes all device tones and voice clips.
- `climbDeadbandMps`: 0.10–0.50, default `0.14`.
- `sinkAlarmEnabled`: boolean. When false, normal sink tone and sink alarm are disabled.
- `sinkAlarmMps`: -1.00–-4.00, default `-2.20`; valid only when sink alarm is enabled.
- Pitch profiles: `bass` = 420–1400 Hz, `balanced` = 480–1650 Hz, `treble` = 600–2000 Hz. Default balanced.
- `curveType`: `logarithmic` or `linear`. Default logarithmic.
- `periodMinMs`: 100–250, default `130`.
- Keep the maximum climb period at 700 ms.
- `MASTER_GAIN` remains fixed at `0.55f`.

## Approaches

The implemented approach is the existing BLE settings command with a versioned audio payload and NVS verification. Separate Android-only storage was rejected because the firmware must remain authoritative and return the exact applied values. Separate pitch sliders were rejected because the three pilot profiles cover the requested use cases and prevent invalid min/max combinations.

## Interface

BLE `getSettings`/`setSettings` audio fields use:

- `enabled`
- `volume`
- `deadband`
- `sinkAlarmEnabled`
- `sinkAlarm`
- `pitchProfile`
- `curveType`
- `periodMin`

Existing fields for fixed or removed controls are omitted by Android and firmware may continue to accept legacy fields for compatibility only.

## Persistence

Store the complete pilot-facing audio configuration as one verified `Preferences` record in the `vario` namespace, alongside QNH. A failed write leaves RAM settings unchanged and returns `settings_save_failed`. Startup loads a valid record; missing or invalid records use compile-time defaults.
