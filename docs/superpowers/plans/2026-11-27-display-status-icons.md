# Display Status Icons Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add stable/blinking Bluetooth and GPS status icons to the upper-right display header.

**Architecture:** Extend the display renderer with small icon helpers. ST7565R uses 8×8 XBM bitmaps; ILI9341 uses compact line geometry. A single blink-on predicate is derived from `millis()`.

**Tech Stack:** C++17, U8g2, Adafruit ILI9341, existing host stubs, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-11-27-display-status-icons-design.md`

## Global Constraints

- GPS active means `gps.fix == true`.
- Bluetooth active means `BleLinkState.connected == true`.
- Inactive icon phase is 500 ms on / 500 ms off.
- ST7565R positions are GPS x=44 and Bluetooth x=55 at y=1.
- No measured-value text or layout movement.

## Review Focus

- Wraparound-safe blink timing.
- Both active icons remain visible across blink phases.
- Inactive icons disappear during the off phase.
- ST7565R icons remain inside 64-pixel width.

---

### Task 1: ST7565R Status Icons

**Files:**
- Modify: `src/display.cpp`
- Modify: `test/host/stubs/U8g2lib.h`
- Test: `test/host/display_st7565_checks.cpp.in`

- [ ] **Step 1: Write failing icon visibility tests**

Test active GPS/Bluetooth at blink-off time, then inactive icons at off/on
times. Assert expected icon XBM positions.

- [ ] **Step 2: Run the focused ST7565R test and verify failure**

Expected: FAIL because icon drawing is not implemented.

- [ ] **Step 3: Implement ST7565R bitmap icons and blink predicate**

Draw GPS at x=44 and Bluetooth at x=55, with active always visible and
inactive subject to `millis() % 1000 < 500`.

- [ ] **Step 4: Run focused test and verify pass**

Expected: PASS with no bounds errors.

### Task 2: ILI9341 Status Icons

**Files:**
- Modify: `src/display.cpp`
- Test: `test/host/display_ili9341_checks.cpp.in`

- [ ] **Step 1: Add a failing ILI9341 active/off-phase icon test**

Verify icon drawing uses the same active/blink rules in the upper-right
header.

- [ ] **Step 2: Implement compact line icons**

Use the existing TFT stub-visible line API and color.

- [ ] **Step 3: Run the ILI9341 focused test**

Expected: PASS.

### Task 3: Production Verification

- [ ] **Step 1: Run host checks**

Run `python test/host/run_host_checks.py`.

- [ ] **Step 2: Build and upload firmware**

Run `platformio run -e esp32-s3-devkitc-1 -t upload --upload-port COM5`.

- [ ] **Step 3: Verify boot**

Capture COM5 reset log and confirm firmware boots.
