# Testing Strategy

**Status:** Proposed. No tests exist yet.

## Test layers

- **Unit:** session state transitions, timers/backoff, bounded queues, input mapping/state release, protocol parsing/validation, redaction, capability detection.
- **Integration:** two local peers, pairing and revocation, capture/render, input, host kill switch, graceful and failed teardown, signaling exchange, TURN-only routing.
- **Failure injection:** packet loss, jitter, high latency, bandwidth cap, network change, process crash, permission denial/revocation, relay outage, duplicate request, stale/invalid/replayed messages.
- **Fuzz:** protocol parsers, signaling messages, input records, SDP/candidate handling boundaries exposed by the app.
- **Platform:** macOS permissions and capture/input; X11; GNOME and KDE Wayland portal paths on real graphical sessions.
- **Security:** identity substitution, replay, revoked device, secret redaction, relay confidentiality, malformed input, dependency scan and independent review.
- **Performance:** capture-to-render stage timing, input-to-visible-response, frame rate, drops, bitrate, CPU, memory, route type.

## Required evidence per run

Record source commit, build/toolchain/dependency versions, exact OS and compositor, machine/GPU, permission state, test command, outcome, logs with secrets redacted, and any deviation. A skipped platform test is reported as unvalidated, not passed.

## CI proposal

Use pinned macOS and Ubuntu runners for compile/unit/static checks. Add self-hosted or controlled interactive runners for real portal/X11/GPU testing where hosted CI cannot provide the required desktop session. Run sanitizers and fuzz smoke jobs on supported toolchains. Dependency scan results and artifact provenance should be retained with release evidence.

## Current state

The pure C++ session lifecycle core has a standalone test executable at `tests/unit/session_state_test.cpp`. It passes with Apple Clang using `-std=c++20 -Wall -Wextra -Wpedantic -Werror`, including failure-to-teardown behavior. A CMake/CTest project and GitHub Actions matrix for macOS 15 and Ubuntu 24.04 now build the Qt + LibVNCClient viewer. The workflow has not yet been observed; CMake/Ninja/Qt/LibVNCClient are not installed locally, so the GUI build path has not been run on this host. There is now a read-only VNC viewer source and CI workflow, but no verified GUI build or end-to-end remote session. See `OPENCODE_HANDOFF.md` for commands and limits.
