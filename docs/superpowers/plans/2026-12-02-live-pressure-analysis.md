# Live Pressure Analyzer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a live Python desktop analyzer that explains barometer pressure fluctuations using higher-rate one-way telemetry and evidence-based signal analysis.

**Architecture:** Increase the existing diagnostic telemetry rate from 12 Hz to an initial 50 Hz target while retaining the nonblocking firmware output path. A Python/Qt serial worker feeds a bounded timestamped buffer; pure parsing/analysis code runs independently of the GUI, which renders at a slower cadence and reports data quality alongside diagnostics.

**Tech Stack:** ESP32-S3 Arduino/PlatformIO; Python; NumPy, SciPy, PySerial, PyQt6, pyqtgraph; existing host-check runner.

**Spec:** `docs/superpowers/specs/2026-12-02-live-pressure-analysis-design.md`

## Global Constraints

- Add no serial command receiver; the device-to-host stream remains one-way.
- Do not block or change the 100 Hz sensor/vario loop to wait for diagnostic output.
- Keep Python, NumPy, SciPy, PyQt6, and pyqtgraph unless profiling shows a concrete performance limit.
- Label or suppress analysis when sampling rate, window length, or data quality cannot support its conclusions.
- Preserve unrelated working-tree changes; in particular, keep the current `MUTE_BUZZER_DURING_DIAG = true` change in `src/runtime_config.h` and do not modify `src/tuning_defaults.h` or `tools/calibrate_accel.py`.

## Review Focus

- Malformed, truncated, or unrelated serial lines must not crash parsing: test with valid, partial, nonnumeric, and unrelated records in Task 2.
- Device timestamp rollover and missing/out-of-order samples must not create negative rates or false frequency peaks: test rollover, gaps, and out-of-order records in Task 2.
- Jitter or gaps that invalidate spectral interpretation must produce a visible quality warning rather than fabricated peaks: test in Task 2.
- Short, constant, or non-finite windows must not crash statistics or report meaningful spectra: test in Task 2.
- Serial disconnect or slow analysis must not freeze the window or prevent orderly shutdown: exercise worker error/stop behavior in Task 3 and a live UI smoke check in Task 4.

---

### Task 1: Increase and verify diagnostic telemetry rate

**Files:**
- Modify: `src/runtime_config.h`
- Modify: `test/host/run_host_checks.py`
- Create: `test/host/vario_telemetry_rate_check.py`

**Interfaces:**
- Consumes: `Timing::VARIO_TASK_HZ` and `VarioDebug::SERIAL_CSV_HZ`.
- Produces: a 50 Hz `@VARIO` target (no higher than the 100 Hz vario task) and a host regression check for the configured relationship.

- [ ] **Step 1: Write the failing telemetry-rate check**

Add a check that asserts `SERIAL_CSV_HZ == 50`, the rate is positive, and it does not exceed `VARIO_TASK_HZ`. Invoke it from `test/host/run_host_checks.py`.

- [ ] **Step 2: Run the check and confirm it fails**

Run: `python test/host/vario_telemetry_rate_check.py`
Expected: FAIL because the existing rate is 12 Hz.

- [ ] **Step 3: Set the initial telemetry target**

Change only `VarioDebug::SERIAL_CSV_HZ` to `50` in `src/runtime_config.h`. Preserve the existing `SERIAL_CSV`, `MUTE_BUZZER_DURING_DIAG`, and `AXIS` values. Keep the existing `Serial.availableForWrite()` guard and do not add serial input or blocking writes.

- [ ] **Step 4: Run the targeted check and firmware validation**

Run: `python test/host/vario_telemetry_rate_check.py`
Expected: PASS with 50 Hz configured below the 100 Hz task rate.

Run: `python test/host/run_host_checks.py`
Expected: existing host checks and the new telemetry-rate check pass.

Run: `pio run -e esp32-s3-devkitc-1`
Expected: firmware build succeeds.

---

### Task 2: Add telemetry parsing and pressure analysis

**Files:**
- Create: `tools/vario_pressure_analysis.py`
- Create: `tools/requirements-vario-analyzer.txt`
- Create: `test/host/pressure_analysis_checks.py`

**Interfaces:**
- Produces `VarioSample` with `timestamp_us`, `pressure_pa`, `temperature_c`, `baro_samples`, `raw_d1`, `raw_d2`, `filtered_d2`, `earth_z_mps2`, and `imu_sample_ok`.
- Produces `parse_vario_line(line: str) -> Optional[VarioSample]`.
- Produces `analyze_pressure_window(samples: Sequence[VarioSample]) -> WindowAnalysis`, including effective sample rate, jitter/gap quality, detrended pressure, spectral peaks/band power, impulsive events, Allan deviation, autocorrelation, temperature correlation, aligned IMU-pressure correlation, and evidence findings.
- `WindowAnalysis` includes a quality status and warnings; unavailable metrics are represented explicitly, not as success-shaped zeroes.

- [ ] **Step 1: Add failing parser and numerical checks**

Test valid `@VARIO` field mapping; unrelated, truncated, nonnumeric, NaN, and infinite values; timestamp rollover, gaps, and out-of-order records; and short/flat windows. Add synthetic 50 Hz signals with drift plus a 4 Hz component and assert the reported dominant peak is within 0.5 Hz of 4 Hz. Assert a window with a missing-sample gap warns and suppresses unsupported spectral findings; correlated temperature and aligned IMU inputs must be reported as correlations, not causal proof.

- [ ] **Step 2: Run the analysis checks and confirm they fail**

Run: `python test/host/pressure_analysis_checks.py`
Expected: FAIL until the parser and analysis API exist.

- [ ] **Step 3: Declare the analyzer's Python dependencies**

Create `tools/requirements-vario-analyzer.txt` with NumPy, SciPy, PySerial, PyQt6, and pyqtgraph. Do not install packages globally.

- [ ] **Step 4: Implement the pure parser and window analysis**

Implement the stated interfaces in `tools/vario_pressure_analysis.py`. Use device `nowUs` timestamps, handle 32-bit rollover, report effective rate and jitter, and only compute frequency-domain results for a sufficiently long, adequately sampled window. Use the existing analyzer's pressure bands (0.05-0.3 Hz, 0.3-1.5 Hz, and above 1.5 Hz) while limiting interpretation to the measured Nyquist frequency. Findings must show numeric evidence and confidence/limitations; do not prescribe a firmware tuning value.

- [ ] **Step 5: Run the analysis checks**

Run: `python test/host/pressure_analysis_checks.py`
Expected: PASS for parsing, quality warnings, synthetic peak location, and non-crashing degenerate windows.

---

### Task 3: Add a nonblocking one-way serial reader

**Files:**
- Create: `tools/vario_pressure_serial.py`
- Create: `test/host/pressure_serial_checks.py`

**Interfaces:**
- Produces `SerialReader(QtCore.QThread)` with signals `sample_received(VarioSample)`, `connection_error(str)`, and `finished_reading()`.
- `SerialReader(port_name: str, baud_rate: int = 115200)` reads newline-delimited telemetry and emits only validated `VarioSample` values.
- `stop()` requests shutdown; it never sends bytes to the device.

- [ ] **Step 1: Write failing serial-reader checks**

Use a fake serial endpoint to verify valid records are emitted, malformed records are ignored, disconnect errors are surfaced, `stop()` terminates the worker, and the endpoint's write method is never called.

- [ ] **Step 2: Run the serial checks and confirm they fail**

Run: `python test/host/pressure_serial_checks.py`
Expected: FAIL until the worker and test seams exist.

- [ ] **Step 3: Implement the reader worker**

Read with a finite timeout in a worker thread; decode lines safely; reuse `parse_vario_line`; surface connection errors; and close the port during shutdown. Use PySerial's 115200 default to match the project's declared serial setting while relying on the configured native USB CDC transport.

- [ ] **Step 4: Run the serial checks**

Run: `python test/host/pressure_serial_checks.py`
Expected: PASS, including confirmation that no serial writes occur.

---

### Task 4: Build the live analyzer UI and usage documentation

**Files:**
- Create: `tools/vario_pressure_analyzer.py`
- Create: `tools/README_vario_pressure_analyzer.md`
- Create: `test/host/pressure_analyzer_ui_check.py`
- Modify: `README.md`

**Interfaces:**
- Consumes: `VarioSample`, `WindowAnalysis`, and `SerialReader`.
- Produces `AnalysisWorker(QtCore.QThread)` that accepts immutable sample-window snapshots, coalesces stale queued work, and emits `analysis_ready(WindowAnalysis)` without blocking the GUI thread.
- Produces: a PyQt6 application with port/connection controls, live pressure and spectrogram/spectrum views, a bounded rolling history, sample-rate/drop-quality indicators, and evidence-based diagnosis/test suggestions.

- [ ] **Step 1: Add an offscreen UI smoke check**

Add a smoke check that creates the application/window with serial mocked, feeds a synthetic window, and verifies the main window initializes and renders an analysis result without opening a physical port. Verify analysis is handed to the worker rather than executed on the GUI thread.

- [ ] **Step 2: Run the UI smoke check and confirm it fails**

Run: `python test/host/pressure_analyzer_ui_check.py`
Expected: FAIL until the GUI exists.

- [ ] **Step 3: Implement the live UI**

Keep serial reads and analysis off the GUI thread. Use a bounded sample buffer, update plots at 10 Hz, and submit at most one latest-window analysis job per second; coalesce stale queued work instead of building latency. Display timestamp/sample quality, effective sample rate, gaps, and warnings beside the numeric findings. Disable or label metrics when the current window cannot support them. Include CSV recording for controlled captures, but do not add offline replay in this live-first release.

- [ ] **Step 4: Document setup, connection, and interpretation**

Document dependency installation from `tools/requirements-vario-analyzer.txt`, launch command, the one-way serial behavior, expected 50 Hz stream, limitations of findings, and controlled capture suggestions. Add a link from the root README's documentation section.

- [ ] **Step 5: Run the application checks and firmware validation**

Run:

```powershell
python test/host/pressure_analysis_checks.py
python test/host/pressure_serial_checks.py
$env:QT_QPA_PLATFORM = 'offscreen'
python test/host/pressure_analyzer_ui_check.py
python test/host/run_host_checks.py
pio run -e esp32-s3-devkitc-1
```

Expected: all host/UI checks pass and the firmware builds.

For hardware acceptance, connect over the configured native USB CDC port and record a sustained capture. Confirm the application observes approximately 50 Hz, reports gaps rather than hiding them, stays responsive, and the firmware vario-task timing remains within its normal range. Do not claim hardware root cause from synthetic tests.
