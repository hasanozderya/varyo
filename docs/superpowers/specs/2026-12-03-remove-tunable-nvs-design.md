# Remove Vario Tunables NVS Design

## Intent and why

Vario tuning values must not be loaded from or written to persistent flash/NVS. The
change prioritizes the tunables store; IMU calibration and Remote ID persistence
remain unchanged in this phase.

## Goals

- Start tuning values from compile-time defaults and in-memory defaults every boot.
- Keep runtime settings changes valid for the current process.
- Remove all `Preferences/NVS` dependencies from `TunablesStore`.
- Remove tuning storage-health and migration behavior from public firmware APIs.

## Non-goals

- Do not remove IMU calibration persistence.
- Do not remove Remote ID persistence.
- Do not erase existing NVS namespaces or keys from firmware.
- Do not change fixed tuning validation rules or runtime parameter validation.

## Constraints

- Fixed tuning fields continue to come from `VarioTuning` and `AudioTuning`.
- Runtime-adjustable fields continue to use the existing validation functions.
- Writes publish only after validation succeeds.
- Restarting the device restores every tuning value and IMU-fusion toggle to defaults.

## Approaches considered

1. Delete NVS access from `TunablesStore` and make it RAM-only. Selected because it
   fully removes tuning persistence and keeps the existing in-memory API behavior.
2. Keep storage APIs as no-op compatibility fields. Rejected because it leaves
   misleading persistence state and unnecessary storage code.

## Selected design

`TunablesStore::init()` seeds one process-local `Tunables` value and sets IMU
fusion enabled. `TunablesStore::write()` validates and atomically publishes a
value for the live process; it never touches flash or reports storage failures.
The existing `storageReady()` and `strongSinkDisabledOnLoad()` APIs are removed,
along with the BLE tuning storage-health field and health-byte storage bit.
