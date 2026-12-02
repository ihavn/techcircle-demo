---
name: write-unit-tests
description: Write focused Unity tests for ESP-IDF C code, using host-side HAL fakes when appropriate.
---

# Write Unit Tests

Write focused Unity unit tests for the C source file specified by the user:
`${input:file:Which C file do you want to test?}`. If no file is specified,
ask which source file to test.

## Inspect before writing

1. Read the target source and its headers, callers, existing tests, build files,
   and applicable project instructions or skills.
2. Identify the public behavior and actual function signatures before writing
   tests or test doubles. Do not assume functions, APIs, state accessors, or
   error behavior that are not present in the code or documented requirements.
3. If the requested behavior is ambiguous, depends on unverified hardware
   assumptions, or the target has no testable seam, ask the user before
   choosing behavior or changing production code.
4. Do not implement or refactor production code unless the user asks for it.

## Test design

- Add tests in the repository's existing test layout. If none exists, propose a
  host-test layout and keep host-only files separate from ESP-IDF components.
- Use Unity already available to the project. Do not create a replacement
  testing framework or invent a dependency; if Unity is unavailable, explain
  the options and ask before adding or vendoring it.
- Test observable behavior, boundaries, error paths, and relevant state
  transitions. Cover requirements documented in source or confirmed by the
  user; do not encode unverified motor sequences, homing counts, or other
  hardware assumptions as facts.
- Prefer testing through public interfaces. Do not expose private state solely
  to make tests pass; if necessary, ask before changing the design.
- When host testing is appropriate, create lightweight HAL fakes with
  signatures matching the real headers. Add minimal ESP-IDF stubs only for
  headers actually required by the host build. Keep stubs and fakes confined to
  the host test target.
- Avoid asserting implementation details that are not part of the contract.
  Include failure cases only where the implementation has a defined response.

## Build and coverage

- Inspect the available compiler, Unity installation, and coverage tools before
  writing host build instructions. Use the repository's established build
  command when one exists.
- Run the focused tests and report the exact command and result. Do not report
  coverage unless it was generated and inspected.
- For GCC host coverage, compile and link the test and target sources with
  `--coverage`, run the executable, then use `gcov -b -c` to inspect branch
  data. If `gcovr` is available, use it to calculate and report the measured
  branch percentage. Treat the project's `>85%` line and branch coverage goal
  as a measured target, not a guarantee or a substitute for meaningful tests.
- Put a PowerShell command comment at the top of a generated test file only
  when its source paths, include paths, Unity source, compiler, and coverage
  tools have been verified. Make the command match the actual test layout, stop
  on compile or test failure, and do not claim a command is ready to run if a
  required tool or dependency is missing.

## Report

Summarize the tests added, the behavior they cover, the command run, and its
result. State any untested paths, missing dependencies, or coverage shortfall
explicitly.
