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
- `CMakeLists.txt`, `CMakePresets.json`: core build only.
- `.github/workflows/core.yml`: core test CI only.
- No GUI, capture adapter, WebRTC code, signaling, or app package exists.
- Do not claim the Mac screen is visible from Ubuntu. That has not been tested.

## Direction

The owner wants a clean restart focused on a minimal Mac-host to Ubuntu-viewer LAN connection, using native capture and WebRTC. The previous VNC viewer source and its package path were removed because they were not built or verified and did not match the intended security architecture.

## Next work

1. **Current next action:** obtain an independent security review of the mutual-TLS and out-of-band fingerprint proposal in `docs/ARCHITECTURE.md` and the checklist in `docs/SECURITY.md`. Record reviewer, commit, findings, and dispositions. Critical/high findings block network implementation.
2. After approval, pin Qt 6 and libwebrtc revisions and document official provenance, licensing, and reproducible build steps. Do not use unverified binaries.
3. Run the core CMake/CTest preset on macOS and Ubuntu; this workspace lacked CMake and Ninja at last check.
4. Implement the minimal Qt shell, ScreenCaptureKit host, Ubuntu viewer, and reviewed signaling/WebRTC path. Keep host approval and OS permission; no remote input.
5. Run the two-device Mac/Ubuntu acceptance checks and record actual OS, hardware, commands, commit, and outcomes. Do not claim support before the display and teardown checks pass.

## Local test command

```sh
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Werror \
  -Isrc src/core/session_state.cpp tests/unit/session_state_test.cpp \
  -o /tmp/remote-desktop-session-state-test
/tmp/remote-desktop-session-state-test
```

This is not an app or network test.
