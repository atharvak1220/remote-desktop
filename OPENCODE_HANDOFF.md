# OpenCode Handoff

**Branch:** `main`
**Purpose:** Continue from this repository state.

## Read first

1. `README.md`
2. `docs/PROJECT_STATUS.md`
3. `docs/MAC_UBUNTU_LAN_VIEWER.md`
4. `docs/ARCHITECTURE.md`
5. `docs/SECURITY.md`

## Current code

- `src/core/session_state.{h,cpp}` and `tests/unit/session_state_test.cpp`: lifecycle core and tests.
- `src/viewer/main.cpp`: Qt Ubuntu viewer with mDNS service discovery, manual host entry, display widget, and disconnect.
- `src/viewer/vnc_worker.{h,cpp}`: read-only LibVNCClient over an OpenSSH local forward; verifies the Mac using the user's default `known_hosts` and SSH key/agent.
- `CMakeLists.txt`, `CMakePresets.json`: core `dev` preset and Ubuntu `ui` preset.
- `.github/workflows/core.yml`: core matrix plus Ubuntu viewer build, tests, and Debian artifact.

## Truth and limits

The session-state test passed with Apple Clang 21. The observed Mac (macOS 26.7.4) advertises `_rfb._tcp` and answers on loopback TCP 5900; TCP 22 refused, so Remote Login is currently off. The local Mac lacks CMake, Ninja, Qt, and LibVNCClient. GitHub run 52566123991 passed the Ubuntu viewer build, `ctest --preset ui`, and CPack, and uploaded the `ubuntu-24.04-viewer` artifact containing `remote-desktop-viewer-0.1.0-Linux.deb`. The build fixes corrected the viewer header include paths and made the VNC address buffer mutable for LibVNCClient. The package has not yet been installed or tested on an Ubuntu device, and no Mac-to-Ubuntu display session has passed. The app has no input path and no internet support.

## Next actions

1. Run the Ubuntu CI workflow and inspect the `.deb` artifact; fix build/package failures.
2. Install the artifact on Ubuntu 24.04. Test discovery, SSH strict host-key failure/acceptance, password errors, display, disconnect, and absence of remote input.
3. Test with the user's updated Mac on the same LAN and record actual evidence in `docs/TESTING.md`.
4. Keep internet work separate; it requires a WebRTC architecture and review.

## Core-only check

```sh
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Werror   -Isrc src/core/session_state.cpp tests/unit/session_state_test.cpp   -o /tmp/remote-desktop-session-state-test
/tmp/remote-desktop-session-state-test
```

The CMake UI preset requires the Ubuntu dependencies listed in `docs/MAC_UBUNTU_LAN_VIEWER.md`.
