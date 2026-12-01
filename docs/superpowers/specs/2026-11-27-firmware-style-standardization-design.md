# Firmware Style Standardization Design

## Intent

Make the ESP32 firmware's project-owned C++ source reproducibly consistent
without changing runtime behavior.

## Scope

- All `.cpp` and `.h` files under `src/`, including `display.cpp`.
- Exclude `src/generated/` and `src/vendor/`; these are generated or
  third-party code and must retain upstream formatting.
- Exclude test sources from the formatting pass; host tests remain behavior
  guards rather than production-style inputs.

## Standard

- Add one repository-level `.clang-format`.
- Use a C++17 LLVM-derived style with:
  - four-space indentation;
  - 100-column limit;
  - attached braces;
  - no single-line control statements;
  - left-aligned pointers;
  - stable include grouping/sorting;
  - deterministic line wrapping for long calls, conditions, and
    initializers.
- Keep pre-existing comments but permit line wrapping only where clang-format
  does so safely.

## Non-goals

- No symbol, API, parameter, register, pin, timing, storage, or display-text
  changes.
- No generated-code or third-party-code rewrites.
- No behavior refactor and no broad rename pass.

## Anti-goals

- Formatting must not conceal semantic changes.
- The pass must not edit unrelated dirty work outside the selected firmware
  source files.

## Verification

1. Run clang-format in dry-run mode and require no formatting violations.
2. Build the PlatformIO `esp32-s3-devkitc-1` target.
3. Run the existing host check suite.
4. Compare failures with the known unrelated pairing-PIN host-test mismatch.
5. Review `git diff --word-diff=porcelain` for unexpected token changes in the
   formatted source.
6. Confirm `src/generated` and `src/vendor` have no new diffs.
