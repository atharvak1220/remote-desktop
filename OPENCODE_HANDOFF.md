# OpenCode Handoff

**Branch:** `main`
**Purpose:** Continue the project from the repository, not from chat history.

## Read first

1. `README.md`
2. `docs/PROJECT_STATUS.md`
3. `docs/REQUIREMENTS.md`
4. `docs/ARCHITECTURE.md`
5. `docs/SECURITY.md`

## Current implementation

- `src/core/session_state.{h,cpp}`: pure C++ session lifecycle state machine.
- `tests/unit/session_state_test.cpp`: lifecycle tests.
- `CMakeLists.txt`, `CMakePresets.json`: core by default; opt-in Qt shell with the `ui` preset.
- `.github/workflows/core.yml`: core test CI only.
- `src/viewer/main.cpp` is a Qt Widgets placeholder shell, enabled only with `cmake --preset ui`; it has no capture or network path and is not compiled on this machine.
- No capture adapter, WebRTC code, signaling, or app package exists.
- Do not claim the Mac screen is visible from Ubuntu. That has not been tested.

## Direction

The owner wants a clean restart focused on a minimal Mac-host to Ubuntu-viewer LAN connection, using native capture and WebRTC. The previous VNC viewer source and its package path were removed because they were not built or verified and did not match the intended security architecture.

## Next work

1. **Current next action:** obtain an independent security review of the mutual-TLS and out-of-band fingerprint proposal in `docs/ARCHITECTURE.md` and the checklist in `docs/SECURITY.md`. Record reviewer, commit, findings, and dispositions. Critical/high findings block network implementation.
2. Pin CMake/Ninja, Qt 6.12+ patch, and libwebrtc revisions with official provenance; record Qt license mode. Do not use unverified binaries.
3. Run the core and `ui` CMake presets on macOS and Ubuntu; this workspace lacks CMake, Ninja, and Qt.
4. Add ScreenCaptureKit host and Ubuntu frame renderer. Implement signaling/WebRTC only after the security review gate passes. Keep host approval and OS permission; no remote input.
5. Run the two-device Mac/Ubuntu acceptance checks and record actual OS, hardware, commands, commit, and outcomes. Do not claim support before the display and teardown checks pass.

## Local test command

```sh
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Werror \
  -Isrc src/core/session_state.cpp tests/unit/session_state_test.cpp \
  -o /tmp/remote-desktop-session-state-test
/tmp/remote-desktop-session-state-test
```

This is not an app or network test.
