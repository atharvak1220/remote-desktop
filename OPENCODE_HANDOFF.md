# OpenCode Handoff

**Updated:** 2026-12-29
**Repository:** `atharvak1220/remote-desktop` (private), branch `main`
**Starting baseline:** `cb5c6b4` — initial session lifecycle core and OpenCode handoff

## Current state

The project has proposal docs, a pure C++ session lifecycle state machine and tests, a CMake/CTest project, and a Qt + LibVNCClient read-only viewer in `src/viewer/`. The viewer accepts a Mac host address/password, connects on TCP 5900 by default, and paints remote framebuffer updates. It deliberately sends no pointer or keyboard events. CI is configured to compile the viewer on macOS and Ubuntu and create an Ubuntu `.deb` artifact. The current machine has Apple Clang 21 and macOS SDK 26.5. CMake, Ninja, Qt 6, and libwebrtc were not found; `xcodebuild` is present but unusable because the active developer directory is CommandLineTools. The core tests pass when compiled directly with Clang, including a regression that requires failure teardown before the terminal failed state. The viewer depends on macOS Screen Sharing’s VNC compatibility option; it does not implement a Mac capture host. Pairing, discovery, input, reconnect, signaling, and WebRTC are not implemented. Ubuntu `.deb` generation is configured in CPack/CI but has not yet run; there is no installer artifact verified yet. Viewer compilation has not been verified locally because Qt/libvncclient/CMake/Ninja are absent.

## Decisions to carry forward

The owner has now requested a same-Wi-Fi, read-only Mac-to-Ubuntu display MVP. ADR-0002 records the temporary choice: macOS built-in Screen Sharing plus a Qt/LibVNCClient viewer, no input events, no internet relay. This is distinct from the intended WebRTC product architecture. Apple warns that third-party VNC access is less secure; keep it on a patched Mac and trusted LAN. LibVNCClient is GPL-2.0-or-later, so resolve licensing before distributing binaries.

## Read first

1. `README.md`
2. `docs/PROJECT_STATUS.md`
3. `docs/REQUIREMENTS.md`
4. `docs/ARCHITECTURE.md`
5. `docs/SECURITY.md` and `docs/THREAT_MODEL.md`
6. `docs/DEVELOPMENT.md`

## Immediate next tasks

1. Provision CMake 3.25+, Ninja, and Qt 6 using documented trusted packages; record exact versions and Qt license mode. The `macos-debug` CMake preset is ready, but has not been configured because CMake/Ninja are absent.
2. Restore a full Xcode developer directory if required for Apple framework builds, then verify a clean CMake configure/build/CTest run.
3. Check the GitHub Actions macOS/Ubuntu viewer build. Fix compile errors on both runners and record exact results.
4. On Ubuntu 24.04, install dependencies, build/install the `.deb` as documented in `docs/MAC_UBUNTU_LAN_VIEWER.md`, and launch the viewer; on the Mac, enable Screen Sharing, restrict allowed users, set a dedicated VNC password, and test local IP:5900.
5. Verify no input events are sent and a disconnect exits the worker cleanly. Then decide whether to keep this temporary VNC MVP or replace it with the approved WebRTC host/client path.
3. Implement the session coordinator around the pure state machine. Define owned side effects and teardown ordering before adding capture: host stop must disable input first, release held keys/buttons, stop capture, then close transport.
4. Add the macOS capture adapter using documented ScreenCaptureKit permission flow and a client render surface. Do not start capture before host approval. Add clear permission-denial errors.
5. Implement and test local mouse/keyboard transport and injection only after the identity/authorization design is reviewed. Never log input contents or screen frames.
6. Add libwebrtc only through a pinned, provenance-checked build path. Prove an encrypted LAN connection before adding internet signaling/TURN.
7. Update this file and `docs/PROJECT_STATUS.md` after every milestone with commit, commands, actual results, and remaining blockers.

## Build and test available now

The CI workflow `.github/workflows/core.yml` now installs Qt and LibVNCClient and builds the viewer plus core tests on macOS 15 and Ubuntu 24.04; the Ubuntu runner packages `remote-desktop-viewer-0.1.0-Linux.deb` as a workflow artifact. The CMake preset is `macos-debug` (`CMakePresets.json`, Ninja generator, CMake 3.25 minimum). Once CMake and Ninja are installed, run from the repository root:

```sh
cmake --preset macos-debug
cmake --build --preset macos-debug
ctest --preset macos-debug
```

Until then, the direct compiler command below remains verified. From the repository root:

```sh
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Werror \
  -Isrc src/core/session_state.cpp tests/unit/session_state_test.cpp \
  -o /tmp/remote-desktop-session-state-test
/tmp/remote-desktop-session-state-test
```

This validates only the lifecycle state core. It is not an app build or an end-to-end remote desktop test.

## Working rules for OpenCode

- Inspect `git status` before edits and preserve user changes.
- Keep changes small; do not claim a feature complete because it compiles.
- No compatibility, latency, security, or end-to-end claims without recorded evidence.
- Use a separate reviewer for security-sensitive changes. If OpenCode subagents are unavailable, state that plainly and do not invent review.
- Don’t add clipboard, file transfer, audio, terminal, multi-user control, or printing.
- Keep secrets, pairing codes, screen content, keyboard contents, and TURN credentials out of logs and Git.
- Use the user’s current repo and branch; do not create a second repo or rewrite history.

## Known blockers

Qt 6, CMake, Ninja, and LibVNCClient are not installed on the observed host, and `xcodebuild` is unusable with the active CommandLineTools directory. The GUI viewer has not been compiled in this environment; use CI for the first compile check. A real Ubuntu desktop and Mac host are required for display verification. The legacy VNC path is LAN-only and does not meet the target WebRTC security design.
