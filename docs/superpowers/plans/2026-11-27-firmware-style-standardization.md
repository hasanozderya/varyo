# Firmware Style Standardization Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Establish and apply one reproducible C++ format across project-owned firmware source without semantic changes.

**Architecture:** Add a repository `.clang-format`, run the installed Visual Studio clang-format over project-owned `src/**/*.cpp` and `src/**/*.h` while excluding generated/vendor trees, and verify the result with format checks, token-aware diff review, host checks, and a production build.

**Tech Stack:** C++17, clang-format from Visual Studio LLVM, PlatformIO, existing Python host checks.

**Spec:** `docs/superpowers/specs/2026-11-27-firmware-style-standardization-design.md`

## Global Constraints

- Format project-owned files under `src/` only.
- Do not edit `src/generated/` or `src/vendor/`.
- Do not rename symbols, change values, or alter runtime behavior.
- Preserve unrelated existing worktree changes.
- The full source format check must be clean after the pass.

## Review Focus

- Preprocessor conditionals: formatting must retain identical token order.
- Include sorting: verify macros and platform-specific include availability.
- Multiple statements on one line: expand formatting without adding, removing,
  or reordering statements.
- Generated/vendor source: no diff.
- Embedded binary limits: production build and existing host tests must still
  compile and link.

---

### Task 1: Establish the Formatting Standard

**Files:**
- Create: `.clang-format`
- Reference: `src/display.cpp`, `src/ble_commands.cpp`,
  `src/barometers/bmp3xx_barometer.cpp`

**Interfaces:**
- Consumes: Microsoft Visual Studio LLVM clang-format.
- Produces: repository-wide formatting settings for later tasks.

- [ ] **Step 1: Add `.clang-format` with the approved project style**

Use C++17, four spaces, 100 columns, attached braces, no short control-flow
bodies, left pointers, and stable include grouping.

- [ ] **Step 2: Format three representative files in dry-run mode**

Run:

```powershell
clang-format --dry-run --Werror src/display.cpp src/ble_commands.cpp src/barometers/bmp3xx_barometer.cpp
```

Expected: violations are reported before applying format, proving the config
detects the inconsistent styles.

- [ ] **Step 3: Apply the config to the three representative files**

Run clang-format `-i` on the same three files.

- [ ] **Step 4: Re-run dry-run and production compile**

Run the same dry-run command, then
`platformio run -e esp32-s3-devkitc-1`.

Expected: dry-run exit 0 and build exit 0.

### Task 2: Apply the Standard to Project-Owned Firmware

**Files:**
- Modify: project-owned `.cpp` and `.h` files beneath `src/`
- Exclude: `src/generated/**`, `src/vendor/**`

**Interfaces:**
- Consumes: validated `.clang-format` from Task 1.
- Produces: consistently formatted project-owned firmware source.

- [ ] **Step 1: Snapshot excluded-directory status**

Run `git status --short` for `src/generated` and `src/vendor` and record any
pre-existing changes.

- [ ] **Step 2: Format all eligible source files**

Invoke the Visual Studio clang-format executable once over the explicit file
list returned by `Get-ChildItem`, excluding the two directory trees.

- [ ] **Step 3: Require a clean format check**

Run clang-format `--dry-run --Werror` over the exact same eligible file list.

Expected: exit 0.

- [ ] **Step 4: Review token-preservation evidence**

Run:

```powershell
git diff --word-diff=porcelain -- <eligible files>
```

Inspect removed/added non-whitespace tokens. Any token difference must either
be explained as comment/include formatting or reverted and reformatted more
conservatively.

### Task 3: Full Verification and Documentation

**Files:**
- Verify: all eligible source files
- Modify: `README.md`

**Interfaces:**
- Consumes: Task 2 formatted source.
- Produces: documented formatting command and verified build/test state.

- [ ] **Step 1: Add the formatter command to the project documentation**

Document the exclusion rule and the Visual Studio/standalone clang-format
equivalent without requiring a new package dependency.

- [ ] **Step 2: Run the complete host check suite**

Run: `python test/host/run_host_checks.py`

Expected: existing relevant checks pass; if the known pairing-PIN test fails,
report it by exact name and do not attribute it to formatting without diff
evidence.

- [ ] **Step 3: Build the production firmware**

Run: `platformio run -e esp32-s3-devkitc-1`

Expected: exit 0.

- [ ] **Step 4: Confirm exclusions and final formatting**

Check that `src/generated` and `src/vendor` gained no new diff, and rerun the
full eligible-file format dry-run.

Expected: clean format check and no excluded-tree diff introduced by this
pass.
