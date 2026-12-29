# ADR-0001: Desktop and real-time transport stack

- **Status:** Accepted as implementation direction by owner; detailed dependency/build decisions remain open
- **Date:** 2026-12-29
- **Decision owners:** Project owner, lead architect

## Context

V1 needs a desktop application on macOS and Linux, native capture/input/permission integration, low-latency video, mouse and keyboard transport, LAN and internet connectivity, NAT traversal, and encrypted relay fallback. Reliability and security are higher priorities than implementation speed.

## Proposal

Use C++20 and Qt 6 for the shared desktop application, thin Objective-C++ macOS and C++ Linux adapters, and pinned libwebrtc for realtime media/data transport. Use a small Go service for authenticated rendezvous/signaling and coturn for self-hosted TURN. The owner authorized starting with this direction and a macOS-to-macOS LAN slice. This approval does not resolve exact Qt license mode, libwebrtc acquisition/build details, Linux compatibility, pairing cryptography, or internet infrastructure. Those require separate evidence and decisions before their milestones.

## Alternatives considered

- Rust shared core with native UIs and libwebrtc FFI: memory-safety advantage, but adds FFI and UI duplication.
- Electron: faster UI iteration, but larger runtime and less direct native media/input control.
- Custom QUIC transport: rejected because V1 would need to own NAT traversal, congestion control, media adaptation, and transport security.
- RFB/VNC: familiar desktop model, but does not directly provide the target internet connectivity and adaptive media behavior.

## Consequences

Positive: one shared desktop shell; established WebRTC ICE, DTLS-SRTP, data channels, codecs, and congestion-control ecosystem; native OS adapters remain possible.

Costs: complex and large libwebrtc build; C++ memory-safety exposure; Qt licensing obligations; platform-specific validation still required; Go and TURN operations require maintenance. These costs require pinned dependencies, reproducible builds, code review, sanitizers/fuzzing, and a deployment plan.

## Acceptance evidence before implementation

1. Build spike records exact toolchain, Qt license mode, pinned libwebrtc revision and reproducible build steps.
2. Linux spike demonstrates capability probing and permission-denial behavior on X11 and at least GNOME and KDE Wayland.
3. Security review documents how paired device identity binds signaling to the DTLS peer and confirms TURN cannot read media/input plaintext.
4. Owner authorization to start the initial implementation is recorded; remaining deployment and platform decisions are tracked in `docs/PROJECT_STATUS.md`.
