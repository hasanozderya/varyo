# Documentation handbook redesign

## Intent

Make the repository's Turkish documentation a trustworthy, navigable guide for
people building, configuring, using, integrating, and maintaining the Varyo
firmware. Recent feature and hardware changes have left the current entry point
and several guides stale or difficult to discover.

## Goals

- Provide one clear starting point and a linked map of the current documentation.
- Describe the firmware's actual default hardware, pins, capabilities, limits,
  configuration, BLE behavior, and verification workflow.
- Separate quick-start information from detailed hardware and integration
  references.
- Keep claims aligned with the current source, build configuration, tests, and
  supported Android/XCTrack interfaces.
- Preserve project history and make the distinction between current guidance
  and archived research/design notes explicit.

## Non-goals

- Change firmware, Android application, hardware, BLE protocol, or runtime
  behavior.
- Rewrite dated research notes or historical implementation plans as current
  product guidance.
- Document or modify the separate Android application's internals.
- Claim physical-device validation where only host checks or builds have run.

## Constraints

- Turkish is the canonical documentation language, matching the existing
  project-facing material.
- Source code, `platformio.ini`, tests, and explicit hardware limitations are
  authoritative when they conflict with existing prose.
- Preserve unrelated and in-progress working-tree changes. In particular,
  integrate rather than overwrite the uncommitted `src/docs/IMU_SELECTION.md`
  calibration update.
- Keep `CHANGELOG.md` historical; do not turn it into the current feature guide.
- Use repository-relative links and verify internal documentation links.

## Approaches considered

1. **Refresh existing files in place.** Lowest effort and least disruptive, but
   keeps the current fragmentation and source-tree placement of user docs.
2. **Create a linked project handbook (selected).** Give README a concise
   overview and quick start, provide a documentation index, organize detailed
   guides by purpose, and keep dated research/history separate. This best
   addresses discoverability and makes future updates easier to place.
3. **Put everything in one README.** Gives readers a single file but produces a
   long, hard-to-maintain document and mixes setup, protocol reference, and
   historical details.

## Proposed structure

- `README.md`: concise project summary, accurate current feature/hardware
  snapshot, quick build/test entry points, safety/validation caveats, and links.
- `docs/README.md`: documentation index organized by reader task.
- `docs/`: current getting-started/build, hardware and sensor selection,
  architecture, calibration, BLE/Android and Remote ID, XCTrack, testing and
  troubleshooting, and analysis-tool guides. Existing useful technical detail
  should be retained, corrected, and linked rather than discarded.
- `INTEGRATION.md`: concise firmware/application responsibility boundary and
  integration entry point, with protocol detail linked to its canonical guide.
- `CHANGELOG.md`: retain as release history and correct only directly
  misleading present-day references or links.
- Dated research notes and `docs/superpowers/` plans/specs remain historical
  records; the handbook may link to them where useful but will not rewrite them.

Exact filenames and whether a legacy guide is moved or retained as a short
redirect will be settled in the implementation plan after surveying inbound
links. No technical behavior changes are in scope.

## Acceptance criteria

- New and existing current-guide content agrees with live defaults and source
  behavior, including the default BMX160/BMP388/ST7565R selection, GPS build
  setting, actual pin assignments, calibration persistence, and BLE/Remote ID
  limits.
- Every current guide is reachable from the documentation index, and key
  root-level entry points link to it.
- Internal links resolve; historical notes are not presented as current setup
  instructions.
- Documentation changes introduce no code or build-configuration changes.
