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

1. Inspect the current tree and run the `dev` CMake/CTest preset where CMake and Ninja are available.
2. Get an independent security review of the proposed mutual-TLS signaling and out-of-band fingerprint pairing in `docs/ARCHITECTURE.md` and `docs/SECURITY.md`. Do not write network code before review.
3. Pin Qt 6 and libwebrtc revisions and document trusted acquisition/build steps. Do not use unverified binaries.
4. Implement the smallest Mac ScreenCaptureKit host and Ubuntu Qt viewer, then establish one encrypted LAN video session.
5. Keep the host’s macOS permission prompt and explicit host approval. Do not add remote input to this milestone.
6. Run the CI build and a two-device Mac/Ubuntu test. Record OS versions, commit, commands, and results here and in `docs/PROJECT_STATUS.md`.

## Local test command

```sh
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Werror \
  -Isrc src/core/session_state.cpp tests/unit/session_state_test.cpp \
  -o /tmp/remote-desktop-session-state-test
/tmp/remote-desktop-session-state-test
```

This is not an app or network test.
