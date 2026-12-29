# Requirements

**Status:** Proposed — Phase 1/2 deliverable for project-owner review. Nothing in this document is implemented or verified yet.
**Version:** 0.1 (2026-12-29)
**Related:** [ARCHITECTURE.md](ARCHITECTURE.md), [THREAT_MODEL.md](THREAT_MODEL.md), [COMPATIBILITY.md](COMPATIBILITY.md), [PERFORMANCE.md](PERFORMANCE.md), [TESTING.md](TESTING.md)

This document defines what Version 1 (V1) of the cross-platform remote desktop application must do. Requirements use RFC 2119 keywords (`MUST`, `SHOULD`, `MAY`). Every requirement is intended to be testable; proposed numeric targets are explicitly labelled as targets to validate in [PERFORMANCE.md](PERFORMANCE.md), not as measured results.

---

## 1. Product Understanding

The product is a native-feeling desktop application for **macOS and Linux** that lets a user remotely view and control another desktop over a **local network** or the **internet**.

Either direction must work:

- macOS controls Linux.
- Linux controls macOS.
- macOS controls macOS.
- Linux controls Linux.

The remote desktop renders **inside an application window** on the controller machine. The user can move and resize that window and can operate remote applications, the remote pointer, and the remote keyboard as if seated at the host. No KVM switch, port forwarding, router configuration, or public IP address is required.

The three priorities, in strict order, are:

1. **Reliability** — predictable state transitions, recovery from network failures, no hangs, no leaks, no silent authorization changes.
2. **Performance** — low-latency, adaptive screen streaming with hardware acceleration where available and reliable software fallbacks.
3. **Security** — mutual device authentication, authenticated end-to-end encryption, explicit host authorization, privacy-preserving defaults, safe handling of untrusted input.

V1 deliberately excludes convenience features (clipboard, files, audio, terminal, etc.) so that the core remote-control loop can be proven first.

---

## 2. V1 Scope

### 2.1 In Scope

| Area | V1 commitment |
|---|---|
| Platform support | macOS (Apple Silicon and supported Intel Macs) and Linux x86_64; Linux ARM64 evaluated, not promised |
| Device discovery | Local-network discovery plus online presence via signaling service |
| Pairing | Mutual, explicit, short-lived pairing with QR/code; host approval required |
| Authentication | Long-term device identities; every session mutually authenticated |
| Authorization | Explicit per-session authorization by default; opt-in unattended access; immediate revocation |
| Local network | Direct device-to-device connection, usable without internet where technically possible |
| Internet | Authenticated signaling, ICE/STUN, direct P2P when possible, encrypted TURN relay fallback |
| Screen capture | Full selected display on host, high-DPI aware, multi-display host with per-session display selection |
| Video | Low-latency screen streaming, hardware encode/decode where available, software fallback, adaptive quality |
| Rendering | Remote desktop inside a movable, resizable, fullscreen-capable client window |
| Mouse | Move, absolute/relative mapping, left/right/middle click, double-click, drag, vertical and horizontal scroll |
| Keyboard | Key down/up, modifiers, text entry, common shortcuts, remote-modifier mode for locally reserved shortcuts |
| Session management | Status, latency/FPS/bitrate/route indicators, graceful disconnect, reconnect, duplicate-session prevention |
| Device management | List paired devices, rename, remove, revoke; host can reject/terminate immediately |
| Host safety | Persistent visible indicator while a remote-control session is active; one-action termination |
| Permissions | Use documented OS permission mechanisms; clear onboarding and diagnostics when denied |
| Diagnostics | Local structured logs with redaction; opt-in diagnostic export; no telemetry by default |

### 2.2 Explicitly Out of Scope for V1

The following MUST NOT be implemented in V1, even if foundations make them easy:

- Clipboard synchronization (text or files).
- File transfer.
- Audio transmission (system audio, microphone, voice).
- Remote file management.
- Remote terminal or shell.
- Remote command execution.
- Multi-user collaboration or shared control.
- Remote printing.
- Unattended/background control enabled without explicit opt-in.
- Capturing or injecting input at the macOS login/lock screen, FileVault unlock, or Linux login manager.
- Bypassing any OS privacy, permission, or DRM protection.
- Accessing a host through a browser or mobile client.

The architecture SHOULD keep extension points (for example, additional DataChannel message types or a clipboard module) without implementing these features.

### 2.3 Non-Goals for V1

- Beating purpose-built gaming/streaming protocols on 4K60 HDR.

- Achieving feature parity with mature remote-desktop suites.
- Supporting Windows, Android, iOS, or web clients.
- Supporting Linux Wayland compositors that do not implement the required portals (they must fail with a clear capability message).
- Providing an anonymity network or censorship circumvention tool.

---

## 3. Functional Requirements

### FR-1 Device Identity, Pairing, and Trust

- **FR-1.1** Each installation MUST have a stable device identity: an Ed25519 key pair generated on-device from OS CSPRNG; the device ID MUST be derived from the public key and include a protocol/version prefix and checksum suitable for human transcription.
- **FR-1.2** Private keys and pairing secrets MUST be stored in the OS-approved credential store (macOS Keychain; Linux Secret Service such as GNOME Keyring/KWallet). The application MUST NOT fall back to plaintext key files. If secure storage is unavailable, persistent identity/trust and unattended access MUST be unavailable with a clear error.
- **FR-1.3** Pairing MUST be initiated explicitly on the host and completed with explicit approval on both devices. The pairing secret/code MUST be short-lived, single-use, and bound to both device identities.
- **FR-1.4** Manual short codes MUST be protected by an established PAKE so that a passive attacker cannot perform an offline dictionary attack on the pairing transcript. QR/recovery-secret flows may use a high-entropy secret instead. Custom cryptography is prohibited.
- **FR-1.5** Pairing MUST establish mutual trust records containing the peer's device ID, public key, human-readable name, pairing timestamp, and permissions. Pairing transcripts MUST be bound to both long-term public keys to prevent unknown-key-share attacks.
- **FR-1.6** The user MUST be able to list paired devices, rename them locally, remove them, and revoke access. Removal on either side MUST prevent future sessions even if signaling still routes requests.
- **FR-1.7** Paired-device records and signaling/session state MUST remain usable for LAN sessions when the internet/signaling service is unreachable.

### FR-2 Discovery and Presence

- **FR-2.1** On the local network, the application MUST discover online devices via mDNS/DNS-SD on macOS and Linux, advertising only non-sensitive discovery metadata (device ID, protocol version, capabilities, a random ephemeral instance identifier).
- **FR-2.2** Discovery results MUST be treated as untrusted hints. No session or pairing authorization may be granted based on discovery alone; all identity checks happen cryptographically.
- **FR-2.3** The controller MUST indicate whether a reachable device is reachable locally, remotely via signaling, or unknown.
- **FR-2.4** LAN discovery and direct LAN sessions MUST work without any internet connection or signaling server availability.
- **FR-2.5** Discovery MUST be rate-limited and MUST NOT leak screen contents, user names, keyboard data, or stable user identifiers beyond the device ID required for pairing.

### FR-3 Connection Establishment

- **FR-3.1** The application MUST support establishing a session over LAN directly, preferring a direct path and avoiding relay when a direct path is available.
- **FR-3.2** For internet connections, both devices MUST connect outbound to the signaling service; users MUST NOT need port forwarding, public IP knowledge, or router changes.
- **FR-3.3** The connection sequence MUST use ICE with STUN, prefer direct P2P candidates, and fall back to an authenticated TURN relay when direct connectivity fails.
- **FR-3.4** TURN relays MUST only see encrypted WebRTC packets (DTLS-SRTP and SCTP-over-DTLS); the relay MUST NOT receive plaintext screen frames or input events.
- **FR-3.5** Every session MUST mutually authenticate both device identities and bind the WebRTC DTLS fingerprints to those identities through signed signaling transcripts. A signaling server or relay MUST NOT be able to substitute its own endpoint or decrypt media unnoticed.
- **FR-3.6** Connection establishment MUST show progress states (discovering → authenticating → negotiating path → securing → awaiting host/auth). It MUST be cancellable at every stage and MUST time out with a user-actionable error.
- **FR-3.7** Connection attempts MUST use bounded retries with exponential backoff and jitter. Retry loops MUST have a maximum elapsed time or be explicitly user-cancelled; no indefinite retry/loading state is permitted.
- **FR-3.8** The signaling service MUST authenticate registered devices with proof of possession of their device key over TLS. Signaling messages MUST be integrity-protected and replay-protected; session requests and responses MUST be signed by the participating devices.
- **FR-3.9** The system MUST detect network changes (Wi-Fi/Ethernet switch, address change, sleep/wake) and use ICE restart/signaling reconnection as appropriate without leaving stale connections.
- **FR-3.10** The host MUST reject duplicate control sessions by default. A second controller MUST NOT silently take over or share control. If a future policy permits takeover, it requires explicit host user action.

### FR-4 Session Authorization and Host Safety

- **FR-4.1** By default, each incoming session requires explicit host approval showing the controller's paired device name/ID and requested capabilities.
- **FR-4.2** Unattended access MUST be a per-paired-device opt-in, off by default, requiring explicit host configuration; it MUST be revocable and clearly surfaced in the UI and active-session indicator.
- **FR-4.3** While any remote-control session is active (including reconnecting), the host MUST visibly indicate this in the menu bar/system tray and in the application window, including the connected controller identity.
- **FR-4.4** The host user MUST be able to terminate the session immediately (single action), after which input injection and screen capture MUST stop and remote control MUST NOT resume silently.
- **FR-4.5** Session authorization MUST be bound to a unique session ID, both device identities, negotiated capabilities, and a session epoch. If the host application restarts, authorization state changes, or the session identity changes, the controller MUST re-authenticate and MUST NOT silently resume remote control.
- **FR-4.6** Revocation of a paired device MUST terminate any active session with that device and reject pending connection/signaling requests for it.
- **FR-4.7** The host MUST support an emergency stop hotkey or menu action to terminate all sessions and release all injected input state.

### FR-5 Screen Capture and Video Streaming

- **FR-5.1** The host MUST capture a complete selected display at its current resolution and scale, preserving aspect ratio and HiDPI detail according to negotiated stream dimensions.
- **FR-5.2** On multi-display hosts, the host user MUST be able to select which display is shared for a session (default: primary display). One display per session is the V1 baseline; multi-display streaming is deferred.
- **FR-5.3** Capture MUST use documented, platform-native APIs: ScreenCaptureKit on macOS; X11 capture APIs on X11; xdg-desktop-portal ScreenCast + PipeWire on Wayland.
- **FR-5.4** The video pipeline MUST support hardware-accelerated encoding and decoding where available (VideoToolbox on macOS; VA-API or equivalent on Linux) with a reliable software fallback. Codec choice MUST be negotiated; unsupported codecs MUST fall back rather than fail the session.
- **FR-5.5** The stream MUST adapt bitrate, resolution, and frame rate to changing network conditions while prioritizing readability of screen content (text/UI sharpness) and responsiveness.
- **FR-5.6** The pipeline MUST avoid unbounded queues and head-of-line blocking; when overloaded, outdated frames MUST be dropped or coalesced rather than delaying live input/video arbitrarily.
- **FR-5.7** Static or unchanged screen areas SHOULD NOT cause unnecessary encode/network load; frame pacing MUST target the negotiated frame rate without busy-looping.
- **FR-5.8** The host MUST NOT transmit screen content outside the authorized session or to unauthenticated peers. Stopping a session MUST stop capture promptly and release capture resources.
- **FR-5.9** The remote pointer MUST be visible and correctly positioned within the rendered desktop; the implementation MUST avoid a persistent double cursor.

### FR-6 Remote Rendering

- **FR-6.1** The remote desktop MUST render inside a normal application window that can be moved, resized, minimized, and put in fullscreen; it MUST NOT replace the local desktop or require exclusive display capture.
- **FR-6.2** Rendering MUST preserve the remote aspect ratio with letterboxing as needed, handle HiDPI scaling, and avoid unnecessary frame copies where platform capabilities allow.
- **FR-6.3** The renderer MUST present frames with low latency, avoid tearing, and handle resolution/frame-rate changes mid-session without restarting the session.
- **FR-6.4** The controller UI MUST display session state and live diagnostics: connection path (direct/relay), latency/jitter estimate, FPS, bitrate, dropped frames, and reconnect state.
- **FR-6.5** Remote video MUST be displayed only when the session is authenticated and authorized; on session end or revocation the video surface MUST be cleared to avoid retaining sensitive content.

### FR-7 Mouse Input

- **FR-7.1** When the remote window is focused and input control is authorized, pointer movement MUST map to the remote display coordinates, respecting letterboxing, scaling, and display rotation.
- **FR-7.2** The application MUST forward left click, right click, middle click, double-click, click-and-drag, and release events; buttons MUST not get stuck on disconnect.
- **FR-7.3** Vertical and horizontal scrolling MUST be forwarded with sensible normalization across macOS and Linux; smooth/touchpad scrolling SHOULD be supported where the host platform allows it.
- **FR-7.4** Pointer movement MUST NOT block keyboard/button events; high-frequency pointer motion SHOULD be coalesced and sent best-effort, while key/button transitions MUST be reliable and ordered.
- **FR-7.5** Host input processing MUST reject/ignore events when no authorized session is active, validate coordinate/button ranges, and rate-limit abnormal bursts.

### FR-8 Keyboard Input

- **FR-8.1** When the remote window is focused and keyboard control is authorized, key press/release events and modifier state MUST be forwarded using a platform-neutral physical key model with host-side mapping.
- **FR-8.2** Printable text input, common application shortcuts (copy/paste/undo/save/quit), navigation keys, and function keys MUST work across macOS/Linux in both directions.
- **FR-8.3** Because local OS/compositor shortcuts (for example macOS Command+Tab or Linux Super shortcuts) may be intercepted locally, the application MUST provide an explicit remote-modifier mode (e.g., sticky/toggle remote Command/Control/Alt/Super) so users can send shortcuts the local OS reserves. The UI MUST show when this mode is active.
- **FR-8.4** On session end, disconnect, focus loss with emergency release, or host revocation, the host MUST release all remotely held keys and modifiers to prevent stuck keys.
- **FR-8.5** Keyboard contents MUST NOT be logged or transmitted anywhere except the authenticated host input channel. The application MUST NOT implement keylogging outside an active authorized session.
- **FR-8.6** The application MUST document and surface keyboard-layout/IME limitations (e.g., host layout differences, dead keys, IME composition) in [COMPATIBILITY.md](COMPATIBILITY.md).

### FR-9 Session Lifecycle, Reconnection, and Disconnect

- **FR-9.1** The controller MUST be able to disconnect explicitly at any time; the host MUST observe session end and release resources promptly.
- **FR-9.2** On transient network loss, the application SHOULD attempt bounded reconnection using ICE restart and/or new session setup, showing the reconnecting state. Reconnection MUST re-authenticate both peers and verify the session grant; it MUST NOT silently resume after host restart, revocation, or identity/capability change.
- **FR-9.3** Both sides MUST clean up capture, encoder/decoder, data channels, injected input state, and network sockets on disconnect, error, crash-exit, or application quit.
- **FR-9.4** A host MUST NOT leave a previous duplicate session alive when starting a new authorized session for the same controller; cleanup MUST happen before or atomically with the new session.
- **FR-9.5** The application MUST handle host/controller application crash or kill: the surviving peer MUST detect failure within a bounded time, show a clear message, and clean up without hanging.

### FR-10 Permissions and Platform Onboarding

- **FR-10.1** On macOS, the host MUST guide the user through Screen Recording and Accessibility permissions; the application MUST detect missing/denied permissions and explain how to grant them in System Settings. It MUST NOT attempt to bypass TCC or use undocumented APIs.
- **FR-10.2** On Linux Wayland, the host MUST use the xdg-desktop-portal ScreenCast and RemoteDesktop interfaces (including libei/EIS where available) and handle user consent dialogs, denial, and portal unavailability with clear errors.
- **FR-10.3** On Linux X11, the application MUST detect X11 availability and explain that X11 has no per-application capture/input consent model; it MUST still require application-level host authorization for every session.
- **FR-10.4** The application MUST probe platform capabilities at startup and per session (display server, portals, compositor, hardware codecs, permissions) and display a capability summary in settings/diagnostics.

### FR-11 Configuration, Diagnostics, and Logging

- **FR-11.1** Users MUST be able to configure display selection, frame-rate preference (30/60), quality/bandwidth cap, unattended access per device, launch-at-login (optional), and signaling/TURN server settings for self-hosting.
- **FR-11.2** Default configuration MUST be secure: no unattended access, no public relay exposure, no telemetry, no plaintext secrets.
- **FR-11.3** Logs MUST be structured locally, bounded in size, and redact secrets, tokens, keys, pairing codes, screen content, keyboard contents, and sensitive identifiers. Diagnostic export MUST be user-initiated and previewable/redacted.
- **FR-11.4** The app MUST provide an About/diagnostics view with version, protocol version, platform capabilities, and current session stats.

---

## 4. Reliability Requirements

- **RL-1** Each major subsystem (discovery, pairing, signaling, connection, streaming, input, session, reconnect, shutdown) MUST be implemented as an explicit state machine with named states, valid transitions, timeouts, and observable state.
- **RL-2** No operation may wait indefinitely. Every network, pairing, ICE, capture-start, codec-negotiation, and shutdown operation MUST have a deadline, cancellation path, and useful error.
- **RL-3** Retries MUST use bounded exponential backoff with jitter; retryable vs terminal errors MUST be distinguished; authentication/authorization failures MUST NOT be retried automatically.
- **RL-4** Queues between capture/encode/transport/render/input MUST be bounded. Video buffers use drop-oldest/coalescing; input has priority and bounded buffering with explicit overflow handling (never silent key loss).
- **RL-5** The application MUST survive temporary disconnects, Wi-Fi/Ethernet switches, IP changes, and sleep/wake without leaking threads, sockets, file descriptors, capture streams, or GPU buffers.
- **RL-6** The host MUST detect client disappearance, and the client MUST detect host disappearance, within bounded keepalive/timeout windows and transition to a terminal or reconnectable state.
- **RL-7** The host MUST release all injected keys/buttons and stop capture on any transition out of an active authorized state, including crashes (within OS limits) and normal shutdown.
- **RL-8** Graceful shutdown MUST stop accepting new sessions, terminate active sessions with explicit signaling, stop capture/input, flush bounded logs, and join/release resources in a defined order.
- **RL-9** Errors MUST be surfaced with stable error codes and human-readable guidance; failures MUST NOT be swallowed or reduced to a generic "connection failed".
- **RL-10** The application MUST avoid unnecessary shared mutable state; cross-thread ownership and message passing MUST be documented and verified with sanitizers/TSan and stress tests.
- **RL-11** Automated failure-injection tests MUST cover packet loss, latency, jitter, bandwidth limits, relay failure, signaling outage, network switch, app kill, duplicate requests, expired pairing/session grants, and malformed messages.

---

## 5. Performance Requirements and Proposed Targets

Numeric targets below are **initial targets for validation** on defined reference hardware and test conditions in [PERFORMANCE.md](PERFORMANCE.md). No target is a claim until measured and recorded.

### 5.1 Baseline and Targets

- **PF-1 (Baseline)** 1080p at 30 FPS MUST be a stable, usable baseline on reference hardware over a healthy LAN and a broadband internet path.
- **PF-2 (Stretch)** 1080p at 60 FPS SHOULD be achievable on hardware with suitable encoders/decoders and network capacity; the UI MUST allow selecting 30 or 60 FPS capability.
- **PF-3 (Latency target)** Over a healthy wired/wireless LAN at 1080p30, glass-to-glass latency SHOULD target p50 ≤ 50 ms and p95 ≤ 100 ms; remote input-to-visible-response SHOULD target p50 ≤ 80 ms and p95 ≤ 150 ms. Over internet with 50 ms RTT and no loss, glass-to-glass SHOULD target p50 ≤ 150 ms. These are provisional and will be refined after baseline measurements.
- **PF-4 (Adaptation)** Under constrained bandwidth or congestion, the pipeline MUST degrade gracefully (e.g., lower fps/bitrate/resolution) and recover without session restart or long stalls; no added queueing delay should exceed 200 ms.
- **PF-5 (Frame health)** At 1080p30 on a healthy LAN, frame delivery SHOULD sustain ≥ 95% of negotiated frame rate during continuous motion, with dropped frames < 2% and no multi-second freeze.
- **PF-6 (Setup)** LAN connection setup SHOULD complete within 3 s p95 (excluding user approval time); internet setup within 8 s p95 under healthy conditions excluding approvals/portal dialogs.
- **PF-7 (Recovery)** After a transient < 10 s network interruption, reconnection SHOULD complete within 5 s p95 once connectivity returns, subject to host policy.
- **PF-8 (Efficiency targets)** On reference Apple Silicon hardware, 1080p30 streaming SHOULD target average CPU < 15% of total package capacity and resident memory < 400 MB for the combined UI + media process. On reference x86_64 Linux with hardware codecs, equivalent targets will be set after baseline measurement.
- **PF-9 (Input priority)** Keyboard/button events MUST NOT be queued behind video processing; input handling should add < 5 ms processing latency on the host.
- **PF-10 (Bandwidth)** Typical 1080p30 screen-content bitrate SHOULD be 2–10 Mbps with an enforced/configurable cap (default cap e.g. 12 Mbps; LAN may negotiate higher). Idle/static screens MUST NOT consume sustained high bandwidth.

### 5.2 Measurement Requirements

- **PF-11** The project MUST maintain reproducible benchmark scripts and document hardware, OS builds, codec, network emulation, and test patterns.
- **PF-12** Reports MUST include capture, encode, transport, jitter/decode, and render stage timings where available, plus FPS, dropped frames, bitrate, CPU, memory, and input-to-visible latency.
- **PF-13** Performance optimizations MUST be justified by before/after measurements; no unmeasured optimization claims.

---

## 6. Security Requirements

- **SEC-1** A documented threat model ([THREAT_MODEL.md](THREAT_MODEL.md)) MUST exist and be reviewed before implementation and before release.
- **SEC-2** All network traffic carrying session control, screen video, or input MUST be mutually authenticated and encrypted end-to-end between devices. Relay/signaling infrastructure MUST NOT obtain plaintext screen or input data.
- **SEC-3** Session establishment MUST verify device identities and bind DTLS/SRTP fingerprints and session parameters into device-signed transcripts. Signaling alone MUST NOT be trusted for authorization.
- **SEC-4** Pairing and session authorization MUST use established cryptographic protocols/libraries (Ed25519 signatures, X25519/ECDH, HKDF, AEAD, a standard PAKE for short codes); custom cryptographic algorithms or constructions are prohibited.
- **SEC-5** Device private keys, pairing secrets, and session tokens MUST be stored in OS credential storage with appropriate access control and never logged, written to crash reports, or stored in plaintext configuration.
- **SEC-6** Every remote-control session MUST require explicit host authorization unless a per-device unattended-access opt-in is enabled by the host. Authorization/grant changes, revocations, and host restarts MUST invalidate prior session grants.
- **SEC-7** The host MUST show an unmistakable active-session indicator and provide an immediate local termination control. Remote input MUST be ignored when no authorized session is active.
- **SEC-8** Pairing attempts, signaling requests, authentication failures, session requests, and input events MUST be rate-limited; pairing codes/grants/session resume tokens MUST be short-lived and single-use/replay-protected.
- **SEC-9** Signaling and session messages MUST be versioned, strictly parsed, length-bounded, and fuzzed. Malformed or out-of-order messages MUST be rejected without crash, resource exhaustion, or state corruption.
- **SEC-10** TURN credentials MUST be short-lived, scoped, and obtained only over authenticated signaling; long-lived TURN shared secrets MUST live only on the server.
- **SEC-11** Signaling MUST use TLS 1.2+ (prefer TLS 1.3) with certificate validation; no insecure TLS bypass option. Self-hosted deployments MUST support a documented secure certificate configuration.
- **SEC-12** Dependency versions MUST be pinned/locked, inventoried (SBOM), scanned for known vulnerabilities, and updated through a defined process. Release artifacts MUST be signed and notarized where the OS supports it.
- **SEC-13** The application MUST conform to OS security/privacy mechanisms (TCC on macOS, portals on Linux) and MUST NOT use undocumented APIs or attempt to bypass permission prompts, lock screens, secure input, or DRM-protected content.
- **SEC-14** Logs and diagnostics MUST redact secrets and sensitive content; telemetry MUST be off by default.
- **SEC-15** An independent security review and code review MUST be completed before V1 release; identified critical/high issues MUST be fixed and re-reviewed.

---

## 7. Platform Requirements

- **PL-1** macOS: support Apple Silicon and Intel Macs supported by the minimum OS; minimum supported version to be confirmed in [COMPATIBILITY.md](COMPATIBILITY.md) (candidate: macOS 14 Sonoma). Use ScreenCaptureKit and CGEvent/VideoToolbox with documented permissions.
- **PL-2** Linux: support major distributions on x86_64 initially, including Ubuntu LTS and Fedora/Debian-family desktops; ARM64 is evaluated, not committed for V1.
- **PL-3** Linux display servers: support X11 and Wayland where the compositor implements required xdg-desktop-portal interfaces (initial targets: GNOME and KDE Plasma); unsupported compositors must report capability limitations, not crash.
- **PL-4** Platform-specific code MUST sit behind documented interfaces (capture, input injection, credential storage, network change monitoring, cursor/display info) with independent tests and capability probes.
- **PL-5** No compatibility claim may be made without execution on that platform/configuration; [COMPATIBILITY.md](COMPATIBILITY.md) must distinguish tested, expected, and unsupported combinations.
- **PL-6** Hardware acceleration MUST be capability-detected at runtime; software fallback MUST work and be tested.

---

## 8. Quality, Maintainability, and Process Requirements

- **QA-1** The repository MUST have reproducible builds, formatting, compiler warnings as errors, static analysis, unit/integration tests, CI, and dependency vulnerability checks appropriate to the selected stack.
- **QA-2** Important architectural decisions MUST be recorded as ADRs in [docs/adr/](adr/); the architecture and security docs MUST be updated when implementation changes them.
- **QA-3** Every feature is complete only when it has requirements, reviewed design, implementation, error handling, automated tests, security review, performance consideration, documentation, independent review, and integration evidence (see Definition of Done in [DEVELOPMENT.md](DEVELOPMENT.md)).
- **QA-4** The project MUST maintain task tracking, agent/role ownership, implementation status, known issues, technical debt, and a release checklist (see [PROJECT_STATUS.md](PROJECT_STATUS.md)).
- **QA-5** V1 release MUST NOT be claimed until the release checklist is met with evidence (tests, compatibility runs, benchmarks, security review, packaging/install verification, permission/pairing/revocation/recovery checks).

---

## 9. Acceptance Criteria for V1

V1 is acceptable only when all of the following are demonstrated with recorded evidence:

1. A user can pair a Mac and a Linux machine over LAN and over internet using the documented flows, with explicit approval on both ends.
2. From either direction, the controller sees the full selected remote display in a resizable window and can operate mouse and keyboard, including shortcuts via remote-modifier mode.
3. LAN sessions work with the signaling/internet unavailable.
4. Internet sessions traverse NAT/firewall without router configuration, using direct P2P when possible and TURN fallback when not; media/input over TURN are proven encrypted and unreadable by the relay.
5. Host shows an active-session indicator; local termination stops capture/input immediately; revocation blocks future sessions.
6. Network interruption, app termination, duplicate session attempts, permission denial, and relay outage produce defined state transitions, cleanup, and useful errors.
7. 1080p30 baseline and performance targets are measured on documented reference hardware and reported honestly, including any missed targets.
8. Security review (independent) and automated tests (unit, integration, failure injection, fuzzing, dependency scan) are complete with no open critical/high findings.
9. Supported platform matrix in [COMPATIBILITY.md](COMPATIBILITY.md) reflects actual test runs; limitations and permission requirements are documented.
10. Packaging installs cleanly, permissions are explained, and [DEVELOPMENT.md](DEVELOPMENT.md), [PROTOCOL.md](PROTOCOL.md), and [TESTING.md](TESTING.md) are current.

---

## 10. Open Questions and Decisions Requiring Owner Input

These are tracked in [PROJECT_STATUS.md](PROJECT_STATUS.md) and ADRs. Key items:

1. Approve desktop stack (recommended C++20 + Qt 6 + libwebrtc) and server stack.
2. Approve macOS minimum version (candidate macOS 14 Sonoma) and Linux baseline distributions/compositors.
3. Approve repository visibility, license, and product name (repo currently private `remote-desktop`).
4. Confirm single-display-per-session V1 scope vs multi-display layout streaming.
5. Approve self-hosted signaling/TURN as V1 deployment model (with managed TURN as optional) and who operates the default infrastructure.
6. Approve pairing UX (QR + short code with PAKE, camera scanning deferred?) and unattended access UX.
7. Approve performance targets and reference hardware for benchmarking.
