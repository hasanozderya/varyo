# Documentation Handbook Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace fragmented and stale project-facing documentation with a linked, accurate Turkish handbook for Varyo users, integrators, and contributors.

**Architecture:** Keep `README.md` as the short entry point and `docs/README.md` as the guide index. Put current hardware, architecture, calibration, integration, and validation material under `docs/`; retain old paths as short links where guides move, and leave historical research and release records intact.

**Tech Stack:** Markdown, repository-relative links, PowerShell for link and change-scope checks.

**Spec:** `docs/superpowers/specs/2026-12-04-documentation-handbook-design.md`

## Global Constraints

- Turkish is the canonical documentation language.
- Source code, `platformio.ini`, tests, and explicit hardware limitations are authoritative when they conflict with existing prose.
- Preserve unrelated and in-progress working-tree changes; integrate rather than overwrite the uncommitted `src/docs/IMU_SELECTION.md` calibration update.
- Keep `CHANGELOG.md` historical; do not turn it into the current feature guide.
- Do not change firmware, Android application, hardware, BLE protocol, or runtime behavior.
- Do not claim physical-device validation where only host checks or builds have run.

## Review Focus

- **Current hardware defaults and pin mapping:** document the live `hardware_config.h` and default PlatformIO flags rather than prior board assumptions; verify every listed default and pin against those files.
- **Calibration persistence:** distinguish fixed configuration values, RAM-only startup estimates, and user-triggered persistent calibration; verify the guide against `src/imus/imu.cpp`, `ImuFusionConfig`, and host checks.
- **BLE/Remote ID limits and payload details:** distinguish supported legacy transport from unsupported transports and experimental transmit behavior; verify protocol claims against production headers/implementation and BLE tests.
- **Validation claims:** separate host checks/build success from physical-device acceptance; verify commands and claims against `test/host/run_host_checks.py` and `platformio.ini`.
- **Moved-guide links and legacy paths:** ensure both handbook links and retained legacy pointers resolve after relocation; run a local Markdown link check and inspect any failures.

---

## File map

- `README.md`: project overview, current high-level capabilities and limits, short build/test path, links to the handbook.
- `INTEGRATION.md`: concise firmware/application responsibility boundary and links to canonical protocol/integration guides.
- `docs/README.md`: task-oriented documentation index.
- `docs/GETTING_STARTED.md`: prerequisites, configuration entry points, build, host checks, upload, and serial monitor.
- `docs/HARDWARE.md`: current defaults, board wiring/pin map, build-time hardware selection, and links to focused references.
- `docs/ARCHITECTURE.md`: task/core responsibilities, runtime data flow, and main subsystem boundaries.
- `docs/CALIBRATION.md`: QNH, accelerometer configuration, IMU ground calibration, storage, and startup behavior.
- `docs/TESTING.md`: host checks, firmware build, and separate physical-device acceptance checklist.
- `docs/TROUBLESHOOTING.md`: evidence-based first checks for common startup, sensor, display, BLE, GPS, audio, and calibration symptoms.
- `docs/REMOTE_ID.md`: supported receive/transmit behavior, settings and limitations.
- `docs/integrations/BLE_ANDROID.md`: canonical BLE connection, command and packet reference; keep `src/docs/BLE_ANDROID.md` as a short pointer.
- `docs/integrations/XCTRACK_SETUP.md`: canonical XCTrack instructions; keep `src/docs/XCTRACK_SETUP.md` as a short pointer.
- `docs/hardware/BAROMETER_SELECTION.md`, `docs/hardware/IMU_SELECTION.md`, `docs/hardware/DISPLAY_SELECTION.md`: relocate the focused selection guides; preserve all existing useful detail and the in-progress IMU edit.
- `docs/tools/README.md`: concise tool index linking to the pressure analyzer guide and calibration script.
- `tools/README_vario_pressure_analyzer.md`: retain as a short pointer to the canonical tool guide under `docs/`.
- `CHANGELOG.md`, `src/docs/STABILITE_*.md`, and `docs/superpowers/`: preserve as release or dated project history; do not rewrite as current guidance.

## Implementation tasks

### Task 1: Create the handbook entry points

**Files:**
- Modify: `README.md`
- Modify: `INTEGRATION.md`
- Create: `docs/README.md`
- Create: `docs/GETTING_STARTED.md`
- Create: `docs/HARDWARE.md`
- Create: `docs/ARCHITECTURE.md`

**Interfaces:**
- Consumes: Current configuration from `platformio.ini`, `src/hardware_config.h`, and `src/runtime_config.h`.
- Produces: Stable handbook entry paths and a concise project overview for later guides to link to.

- [ ] **Step 1: Rewrite README and integration overview**

  State what the firmware does and does not do; provide accurate current capabilities, risk/validation caveats, build/test commands, hardware snapshot and links. Keep app responsibilities high-level in `INTEGRATION.md`; link detailed protocol behavior rather than duplicating it.

- [ ] **Step 2: Add the documentation index, getting-started guide, hardware overview, and architecture guide**

  Use the file map above. Verify defaults and pins against `src/hardware_config.h` and `platformio.ini`. Explain the task/core layout from `src/main.cpp` and `src/runtime_config.h`; avoid asserting schedules or sensor rates not established by code/configuration.

- [ ] **Step 3: Review all new entry-point statements against their source**

  Check links and every build/upload command against the project configuration. Ensure no text implies a device was flashed or physically tested.

### Task 2: Consolidate hardware and calibration guidance

**Files:**
- Move: `src/docs/BAROMETER_SELECTION.md` to `docs/hardware/BAROMETER_SELECTION.md`
- Move: `src/docs/IMU_SELECTION.md` to `docs/hardware/IMU_SELECTION.md`
- Move: `src/docs/DISPLAY_SELECTION.md` to `docs/hardware/DISPLAY_SELECTION.md`
- Create: `src/docs/BAROMETER_SELECTION.md` legacy pointer
- Create: `src/docs/IMU_SELECTION.md` legacy pointer
- Create: `src/docs/DISPLAY_SELECTION.md` legacy pointer
- Create: `docs/CALIBRATION.md`

**Interfaces:**
- Consumes: The handbook paths from Task 1 and current sensor/configuration behavior.
- Produces: Canonical hardware-selection and calibration guides linked from `docs/HARDWARE.md`.

- [ ] **Step 1: Relocate the three selection guides without dropping technical detail**

  Update their internal relative links. Retain the current uncommitted calibration changes in `src/docs/IMU_SELECTION.md` when moving the full guide. Replace old locations with brief links to the canonical files so existing inbound links still work.

- [ ] **Step 2: Add a calibration guide with the three persistence categories**

  Document QNH behavior from the settings implementation, fixed accel offset/scale values in configuration, app-triggered gyro ground calibration stored with temperature, and startup orientation/gravity/residual values held in RAM. Include prerequisites and failure/validity signals only when verified from code and existing protocol material.

- [ ] **Step 3: Check hardware and calibration details**

  Verify sensor choices, addresses, build flags, and storage claims against `src/hardware_config.h`, `src/imus/imu.cpp`, `src/imus/ImuFusion.h`, and the related host checks. Confirm the moved source files remain represented by their legacy pointers.

### Task 3: Make BLE, Remote ID, and XCTrack guides canonical

**Files:**
- Move: `src/docs/BLE_ANDROID.md` to `docs/integrations/BLE_ANDROID.md`
- Move: `src/docs/XCTRACK_SETUP.md` to `docs/integrations/XCTRACK_SETUP.md`
- Create: `src/docs/BLE_ANDROID.md` legacy pointer
- Create: `src/docs/XCTRACK_SETUP.md` legacy pointer
- Create: `docs/REMOTE_ID.md`
- Modify: `INTEGRATION.md`

**Interfaces:**
- Consumes: Stable paths from Task 1 and the hardware/calibration links from Task 2.
- Produces: Canonical mobile integration references and a standalone Remote ID capability/limitations guide.

- [ ] **Step 1: Relocate and refresh the BLE and XCTrack guides**

  Preserve packet offsets and command examples only where current source confirms them. Update references to `examples/android/VarioBleCodec.kt`, calibration, hardware, and other docs for the new locations. Remove obsolete assertions and resolve any current contradictions with firmware behavior.

- [ ] **Step 2: Add the Remote ID guide**

  Describe receive/transmit scope, supported legacy BLE transport, unsupported extended-advertising/Wi-Fi NAN transports, target/status behavior, settings storage, and explicit non-certification caveat. Keep it grounded in `src/remote_id.*`, `src/remote_id_radio.*`, `src/remote_id_store.*`, and BLE command/protocol implementation.

- [ ] **Step 3: Preserve links at former BLE/XCTrack locations and verify protocol claims**

  Each former document path must point to its canonical guide. Cross-check UUIDs, packet sizes, capabilities, and security notes against production source and relevant host checks.

### Task 4: Add testing, troubleshooting, and tool navigation

**Files:**
- Create: `docs/TESTING.md`
- Create: `docs/TROUBLESHOOTING.md`
- Create: `docs/tools/README.md`
- Modify: `tools/README_vario_pressure_analyzer.md` into a legacy pointer
- Modify: `README.md`
- Modify: `docs/README.md`

**Interfaces:**
- Consumes: The build, configuration, architecture, hardware, and integration guide paths from Tasks 1–3.
- Produces: A verified validation workflow, symptom-oriented triage, and discoverable project tools.

- [ ] **Step 1: Document host, build, upload, and device-validation workflows**

  Use the exact host-check and PlatformIO commands present in the project. Separate what host tests/builds establish from what must be verified on actual hardware.

- [ ] **Step 2: Add symptom-oriented troubleshooting**

  For each included symptom, give a safe first check and a source/log/config reference; do not promise a diagnosis that the available telemetry cannot establish.

- [ ] **Step 3: Add the tool index and preserve the old pressure-analyzer guide path**

  Link to `tools/vario_pressure_analyzer.py`, `tools/calibrate_accel.py`, and their current usage requirements. The old analyzer README should point to its canonical guide rather than duplicate instructions.

### Task 5: Validate handbook coherence and changed-file scope

**Files:**
- Review: all files in Tasks 1–4
- Preserve unchanged: `CHANGELOG.md`, dated stability research notes, and `docs/superpowers/` history

**Interfaces:**
- Consumes: All canonical guides and compatibility pointers.
- Produces: A handbook with accurate internal links, a complete index, and no unintended code changes.

- [ ] **Step 1: Run a local Markdown link check**

  Run this from the repository root; it checks Markdown links in the current entry points, canonical guides, and retained legacy pointers. Expected result: `Markdown links: OK`; external URLs are not fetched.

  ```powershell
  $files = @('README.md', 'INTEGRATION.md', 'docs', 'src/docs', 'tools') |
    ForEach-Object { Get-Item $_ } |
    ForEach-Object {
      if ($_.PSIsContainer) { Get-ChildItem $_.FullName -Recurse -File -Filter *.md }
      elseif ($_.Extension -eq '.md') { $_ }
    } |
    Where-Object {
      $_.FullName -notmatch '[\\/]docs[\\/]superpowers[\\/]' -and
      $_.Name -notmatch '^STABILITE_'
    }
  $missing = foreach ($file in $files) {
    $text = Get-Content -Raw $file.FullName
    foreach ($match in [regex]::Matches($text, '\[[^\]]*\]\((?<target>[^)]+)\)')) {
      $target = $match.Groups['target'].Value.Trim()
      if ($target -match '^(https?://|mailto:|#)') { continue }
      $relative = ($target -split '#', 2)[0]
      if ($relative -and -not (Test-Path (Join-Path $file.DirectoryName $relative))) {
        "$($file.FullName): $target"
      }
    }
  }
  if ($missing) { $missing; throw 'Missing repository-relative Markdown links.' }
  'Markdown links: OK'
  ```

- [ ] **Step 2: Review navigation and source alignment**

  Starting from `README.md`, follow the index to every current guide. Recheck the Review Focus claims against the cited source/config/test files and ensure historical documents are labeled as such.

- [ ] **Step 3: Inspect the final diff and verify scope**

  Run `git diff --check` and inspect `git status --short` plus the diff. Confirm changes are documentation-only, the in-progress IMU content is preserved, and no unrelated edits were overwritten.

## Plan self-review

- **Spec coverage:** Goals, non-goals, source-of-truth constraints, selected handbook approach, historical preservation, and acceptance criteria map to Tasks 1–5.
- **Step scan:** Each task produces independently reviewable documentation; validation steps name the exact artifacts and expected conditions.
- **Review focus:** All five identified failure modes have a corresponding source cross-check or link-validation step.
- **Proportion:** The plan divides document organization and verification into five bounded documentation tasks; no code or test tooling changes are specified.
