# Project Status

**Branch:** `main`
**Current phase:** reset around a clean LAN-first architecture; no remote display session has been verified.

## Kept

- Requirements, architecture, security, testing, README, and OpenCode handoff are now the concise project guide.
- Pure C++ lifecycle core and tests remain in `src/core/` and `tests/unit/`.
- CMake core build and macOS/Ubuntu core CI remain.

## Removed from active project

- Unverified LibVNCClient viewer and Debian packaging.
- Duplicate/oversized research docs and stale VNC-specific architecture notes.

## Environment/evidence

- The known Mac has Apple Clang 21 and macOS SDK 26.5. CMake, Ninja, Qt 6, and libwebrtc were not installed at last check; full Xcode was not selected.
- Core unit tests passed via direct Clang. CMake CI is configured for macOS and Ubuntu; latest run has not been verified in this workspace.
- No Ubuntu/Mac two-device viewer test has passed.

## Open implementation decisions

1. Secure LAN signaling and pairing method, including binding the peer identity to the DTLS fingerprint.
2. Pinned libwebrtc acquisition/build method and exact Qt version/license mode.
3. macOS minimum version and Ubuntu release/build target.

Do not start session networking until item 1 has a reviewed design. Do not claim Mac-to-Ubuntu support until the test in `docs/TESTING.md` passes.
