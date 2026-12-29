# Project Status

**Branch:** `main`
**Current phase:** core-only baseline; no remote display session is implemented or verified.

## Implemented

- Pure C++ session lifecycle state machine and standalone tests.
- CMake/CTest core project, `dev` preset, and macOS/Ubuntu core CI.
- Concise README, requirements, architecture, security, testing, status, and OpenCode handoff docs.
- Removed unverified VNC viewer/package and duplicate planning docs.

## Evidence and limits

- Core tests previously passed with Apple Clang 21 using C++20 and warnings as errors.
- CMake and Ninja were absent at last local check; the `dev` preset and GitHub Actions result are not verified here.
- Qt 6 and libwebrtc are not installed. No GUI, capture, signaling, media path, or two-device test exists.

## Next phase plan

### Phase 0 — independent signaling security review (gate)

Review the proposal in `docs/ARCHITECTURE.md` and `docs/SECURITY.md`. Resolve first pairing, key/certificate lifecycle, mutual TLS pinning, binding signaling identity to the WebRTC DTLS fingerprint, replay/state validation, listener exposure, and resource limits. Record reviewer, commit, findings, and dispositions. Do not write network code until critical/high findings are closed and the design is approved.

### Phase 1 — reproducible dependency baseline

After the review gate, select and record exact CMake/Ninja, Qt 6, and libwebrtc revisions with official provenance. Document licensing and build commands. Configure, build, and run the current core through CMake on macOS and Ubuntu before adding app targets.

### Phase 2 — display-only application

Add a minimal Qt shell, macOS ScreenCaptureKit host adapter, Ubuntu render surface, and the reviewed signaling/WebRTC path. Keep capture behind host approval and macOS permission. Do not add remote input.

### Phase 3 — real-device acceptance

Test permission grant/denial, host approval/rejection, one Mac-to-Ubuntu LAN display, and teardown from both ends. Record platform/build evidence in `docs/TESTING.md`; make no support claim before this passes.

## Current gate

The proposed mutual-TLS and out-of-band fingerprint design is pending independent review. No app or network implementation should begin. Do not claim Mac-to-Ubuntu support.
