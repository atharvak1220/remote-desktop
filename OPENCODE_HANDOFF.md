# OpenCode Handoff

**Updated:** 2026-12-29
**Repository:** `atharvak1220/remote-desktop` (private), branch `main`
**Starting baseline:** `cb5c6b4` — initial session lifecycle core and OpenCode handoff

## Current state

The project has proposal documents in `docs/`, a pure C++ session lifecycle state machine in `src/core/session_state.{h,cpp}`, standalone tests in `tests/unit/session_state_test.cpp`, a CMake/CTest project with a Ninja preset, and a GitHub Actions core build matrix for macOS and Ubuntu. The current machine has Apple Clang 21 and macOS SDK 26.5. CMake, Ninja, Qt 6, and libwebrtc were not found; `xcodebuild` is present but unusable because the active developer directory is CommandLineTools. The core tests pass when compiled directly with Clang, including a regression that requires failure teardown before the terminal failed state. No desktop window, screen capture, rendering, input injection, pairing, signaling, or WebRTC connection is implemented yet.

## Decisions to carry forward

The owner authorized starting implementation with the repo recommendations: C++20, Qt 6, libwebrtc, native macOS adapters; first target is macOS host + macOS client on a LAN. This does not establish Linux or internet support. Keep Go signaling and coturn out of the first slice. Record this implementation authorization in ADR/status and preserve unresolved deployment, license, OS baseline, pairing, and benchmark decisions as open until explicitly settled.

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
3. Add a minimal Qt app shell and connect it to the session state core. The CI job currently validates only the C++ core, not a desktop app.
3. Implement the session coordinator around the pure state machine. Define owned side effects and teardown ordering before adding capture: host stop must disable input first, release held keys/buttons, stop capture, then close transport.
4. Add the macOS capture adapter using documented ScreenCaptureKit permission flow and a client render surface. Do not start capture before host approval. Add clear permission-denial errors.
5. Implement and test local mouse/keyboard transport and injection only after the identity/authorization design is reviewed. Never log input contents or screen frames.
6. Add libwebrtc only through a pinned, provenance-checked build path. Prove an encrypted LAN connection before adding internet signaling/TURN.
7. Update this file and `docs/PROJECT_STATUS.md` after every milestone with commit, commands, actual results, and remaining blockers.

## Build and test available now

The CI workflow `.github/workflows/core.yml` builds/tests the core on macOS 15 and Ubuntu 24.04; it does not produce installable application packages. The CMake preset is `macos-debug` (`CMakePresets.json`, Ninja generator, CMake 3.25 minimum). Once CMake and Ninja are installed, run from the repository root:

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

Qt 6, CMake, Ninja, and libwebrtc are not installed on the observed host; the active developer directory does not provide usable `xcodebuild`. Linux and Intel Mac test systems are not identified. The first macOS-to-macOS app integration milestone is therefore blocked on installing and pinning the UI/media toolchain; the standalone C++ core remains buildable with the available compiler.
