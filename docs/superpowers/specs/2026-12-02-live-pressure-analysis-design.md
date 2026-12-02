# Live Barometric Pressure Analyzer Design

## Intent

Build a live desktop tool to analyze and diagnose barometer pressure fluctuations. The user wants to understand and solve the observed fluctuations, not to change device configuration over serial. Use the supplied pasted analyzer as a source of useful analysis ideas, but create a maintainable workspace tool because the attachment itself is read-only and is not the existing `tools/calibrate_accel.py`.

## Goals

- Read the device's existing one-way `@VARIO` telemetry over serial and analyze pressure behavior live.
- Improve the pressure sample rate above the current 12 Hz where the device transport and firmware can sustain it, while preserving the real-time sensor task.
- Give a responsive GUI without recomputing expensive analysis on every UI tick.
- Present measured evidence, a likely explanation, confidence/limitations, and a suggested validation experiment for each finding.
- Use time-aware analysis suitable for nonuniform timestamps and report dropped samples or gaps.
- Keep Python, NumPy, SciPy, PyQt6, and pyqtgraph unless validation shows a concrete performance limit.

## Non-goals

- Sending commands or configuration changes to the device.
- Automatically changing Kalman/filter settings or declaring an unverified physical cause fixed.
- Replacing the analyzer with C++ solely because Python might be slow.
- Treating serial telemetry sampled at 12 Hz as evidence about pressure frequencies above its 6 Hz Nyquist limit.

## Constraints and findings

- The supplied analyzer already has useful plots and statistics, including detrending, band decomposition, Welch PSD, Allan deviation, autocorrelation, and pressure/IMU cross-correlation. Its update path recalculates the entire selected window every 50 ms, which is an avoidable live-UI cost.
- Firmware currently emits `@VARIO` at `VarioDebug::SERIAL_CSV_HZ = 12`, while the vario loop runs at 100 Hz. `@VARIO` carries pressure, temperature, sensor sample count, time, and other telemetry.
- Firmware starts `Serial` at 115200 and the PlatformIO environment uses native USB CDC. The host script shown in the attachment defaults to 921600. The implementation must verify the actual transport and sustained throughput rather than assume that either nominal baud or the present record size supports a higher rate.
- The repo has unrelated user changes, including `src/runtime_config.h`, `src/tuning_defaults.h`, and `tools/calibrate_accel.py`. Preserve them; make only task-scoped, integrated edits.
- No captured pressure dataset has been supplied for tuning diagnostic thresholds. Findings must distinguish measured evidence from hypotheses, and physical explanations require controlled follow-up tests.

## Approaches

1. **Keep the existing 12 Hz stream and improve only Python analysis.** Smallest firmware risk and adequate for slow fluctuations, but it cannot diagnose faster pressure components or recover information never sampled.
2. **Keep a Python/Qt analyzer and raise the one-way telemetry sample rate.** Validate serial throughput and task timing first; choose a sustainable rate and, if needed, a compact telemetry record or transport-appropriate baud. Separate serial reading, analysis, and rendering so the GUI remains responsive. This is the recommended approach because it addresses the measurement limit without giving up the existing scientific Python stack.
3. **Move analysis to native C++ or another compiled application.** Could reduce some compute costs, but duplicates mature NumPy/SciPy functionality and does not solve the current telemetry sampling limit. Not recommended unless profiling the new Python design demonstrates a measured bottleneck.

## Proposed design

- Add a dedicated Python application under `tools/` rather than editing the accelerometer calibration utility. Reuse the pasted analyzer's useful calculations selectively, correct assumptions against the actual telemetry schema, and avoid arbitrary fixed thresholds that imply a hardware fault.
- On the firmware side, increase only outgoing diagnostic telemetry frequency to a rate validated against effective transport throughput and sensor timing. Preserve the existing one-way contract; add no serial command receiver. Keep the 100 Hz real-time task nonblocking and drop diagnostic records rather than block it if the host cannot keep up.
- In the desktop app, put serial reads in a worker and feed a bounded, timestamped buffer. Parse records with explicit validation, detect gaps/rate changes, and keep display refresh independent from analysis cadence. Run heavier spectrum/diagnostics on a configurable slower cadence and report the effective sample rate.
- Analyze detrended pressure using time-aware quality checks, robust spike/gap detection, Welch PSD and a spectrogram, frequency-band RMS/power, Allan deviation and autocorrelation. When timing and samples permit, correlate pressure with temperature and aligned IMU data. Reject or label analyses whose sampling rate, window length, or data quality cannot support their conclusions.
- Initial evidence categories are data/timing quality, low/high-frequency pressure energy, periodic peaks, impulsive pressure events, temperature correlation, and aligned IMU-pressure correlation. This is a conservative first release scope; each finding must show its measured evidence and must not imply a specific hardware failure without supporting captures.
- Show symptoms, numeric evidence, likely explanations, confidence/limitations, and a controlled next test (for example: stable table, warm-up, audio on/off, or airflow isolation). Do not present a fixed `KF_BARO_VAR` recommendation as an optimum without suitable labeled data and an explicit performance objective.

## Validation and acceptance

- Host tests cover parsing valid/malformed records, timestamp rollover/gaps, invalid numbers, and bounded-buffer behavior.
- Numerical tests use synthetic constant, drift, sinusoidal, noisy, and impulsive pressure signals to verify estimated sample rate, frequency peaks/band power, and invalid-window warnings.
- A performance check demonstrates that serial ingestion continues while the UI is active and that analysis does not block the GUI at the validated telemetry rate.
- Firmware host checks and the ESP32-S3 build pass. On-device verification measures actual output rate, lost records, serial bandwidth, and vario-task timing under sustained logging.
- At least one real capture is required before tuning thresholds or reporting hardware-specific root causes. Synthetic-data tests validate calculations, not physical diagnosis.

## Decisions left to the builder

- Measure and select the sustainable telemetry rate and appropriate USB/serial settings; use the highest rate that preserves the sensor task and has margin under measured throughput.
- Choose analysis cadence, rolling-window defaults, and layout based on profiling and the existing pasted UI, while keeping these values easy to adjust.
- Keep thresholds conservative until labeled real captures justify stronger thresholds.
