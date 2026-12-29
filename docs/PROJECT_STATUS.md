# Project Status

**Branch:** `main`
**Current phase:** non-network Qt shell scaffold; no remote display session is implemented or verified.

## Implemented

- Pure C++ session lifecycle state machine and standalone tests.
- CMake/CTest core project, `dev` preset, and macOS/Ubuntu core CI.
- Minimal Qt Widgets viewer shell and opt-in `ui` preset (not compiled here).
- Concise README, requirements, architecture, security, testing, status, and OpenCode handoff docs.
- Removed unverified VNC viewer/package and duplicate planning docs.

## Evidence and limits

- Core tests previously passed with Apple Clang 21 using C++20 and warnings as errors.
- CMake and Ninja were absent at last local check; the `dev` preset and GitHub Actions result are not verified here.
- Qt 6 and libwebrtc are not installed. The GUI shell is source-only so far; capture, signaling, media, and two-device tests do not exist.

## Next phase plan

### Phase 0 — independent signaling security review (gate)

Review the proposal in `docs/ARCHITECTURE.md` and `docs/SECURITY.md`. Resolve first pairing, key/certificate lifecycle, mutual TLS pinning, binding signaling identity to the WebRTC DTLS fingerprint, replay/state validation, listener exposure, and resource limits. Record reviewer, commit, findings, and dispositions. Do not write network code until critical/high findings are closed and the design is approved.

### Phase 1 — reproducible dependency baseline

Select and record exact CMake/Ninja, Qt 6, and libwebrtc revisions with official provenance. The UI shell currently requires Qt 6.12+; record the actual installed patch and licensing mode. Document build commands. Configure, build, and run the core and UI presets on macOS and Ubuntu. This phase does not require network implementation.

### Phase 2 — display-only application

Finish the Qt shell, add the macOS ScreenCaptureKit host adapter and Ubuntu frame renderer, then implement the reviewed signaling/WebRTC path after Phase 0 passes. Keep capture behind host approval and macOS permission. Do not add remote input.

### Phase 3 — real-device acceptance

Test permission grant/denial, host approval/rejection, one Mac-to-Ubuntu LAN display, and teardown from both ends. Record platform/build evidence in `docs/TESTING.md`; make no support claim before this passes.

## Current gate

The proposed mutual-TLS and out-of-band fingerprint design is pending independent review. No app or network implementation should begin. Do not claim Mac-to-Ubuntu support.
