# Proposed Architecture

**Status:** Draft for project-owner review. No implementation approval is implied.
**Scope:** V1 macOS and Linux interactive remote desktop, one selected display per session.

## 1. Recommendation

Use a native C++20 / Qt 6 desktop application with a pinned libwebrtc build and thin platform adapters. Use a small Go HTTPS/WSS rendezvous service and coturn deployment for internet connectivity. Keep platform capture, input, credential storage, and permission handling behind interfaces. This is a proposal, not a locked stack; see the pending decisions in [PROJECT_STATUS.md](PROJECT_STATUS.md) and [ADR-0001](adr/0001-desktop-stack.md).

WebRTC is recommended because it already provides ICE connectivity checks, STUN/TURN support, encrypted real-time media transport, congestion control, and data channels. The application still owns signaling, peer identity verification, session authorization, input validation, lifecycle, and platform permissions. The WebRTC project explicitly leaves signaling to the application, and its peer setup exchanges descriptions and ICE candidates through an external signaling channel ([WebRTC peer connections](https://webrtc.org/getting-started/peer-connections)).

## 2. Components and boundaries

| Component | Responsibility | Boundary |
|---|---|---|
| Qt UI | Device list, pairing, session controls, remote display surface, status and host-session indicator | UI thread never blocks on networking or capture |
| Session coordinator | State machine, deadlines, cancellation, teardown, duplicate-session policy | Sole owner of session lifecycle |
| Device identity and trust | Device keys, pairing, authorization, revocation, secure storage | OS key store; no secret-bearing logs |
| Discovery | LAN advertisement and lookup | Untrusted hints only; discovery never grants trust |
| Signaling client/server | Authenticated rendezvous, offer/answer, ICE candidate exchange | TLS protects signaling hop; peer identity and authorization bind the session |
| WebRTC transport | ICE, DTLS-SRTP media and SCTP data channel | Direct path preferred; TURN relays encrypted packets |
| Capture and encode | Platform capture frames, encode, adapt resolution/frame rate | Capture starts only after host authorization and permission checks |
| Decode and render | Decode received video and present it in a Qt window | Bounded queues; stale frames may be dropped to bound latency |
| Input client/host | Convert local input to versioned records; validate and inject remotely | Explicit input permission; bounded ranges and rates |
| Platform adapters | macOS and Linux capture, injection, permission, storage and network APIs | No platform-specific types leak into shared interfaces |
| Diagnostics | State, timing, route type and resource metrics | Never capture screen or keyboard content in logs |

## 3. Connection flow

1. A device creates a local identity and advertises a non-secret device identifier and capabilities. Discovery results are untrusted until authenticated.
2. Pairing is initiated by the host. Both devices display peer identity details; the host explicitly approves. A short-lived code/QR flow may use an established PAKE, but its exact protocol and library need a security review before implementation.
3. The client requests a session. The host checks the paired identity, revocation state, user approval, current host policy, and platform permissions. The host displays an active-session indicator and kill control.
4. Peers establish an authenticated signaling session over HTTPS/WSS, exchange versioned offer/answer and trickled ICE candidates, and validate the signaling identity against their paired device records.
5. ICE checks local and server-reflexive candidates first and uses a TURN candidate when direct connectivity fails. WebRTC encrypts media and data on the peer connection; the relay forwards encrypted packets and does not terminate DTLS-SRTP.
6. The host starts capture only after authorization. Video travels on a WebRTC media track. Bounded, typed keyboard/mouse records travel over a reliable or partially reliable data channel selected after interaction testing; input records are validated before platform injection.
7. Either side can stop. Teardown revokes input immediately, releases pressed keys/buttons, stops capture, closes channels/peer connection, clears transient credentials, and reports a terminal reason.

## 4. Session state model

`Idle → Pairing → Paired → Requesting → AwaitingHostApproval → Negotiating → Connected → Reconnecting → Closing → Closed`.

- Every transition has a deadline and an explicit error outcome.
- Permission denial, revoked identity, protocol mismatch, and host rejection are terminal for that attempt.
- Reconnect is bounded with exponential backoff and jitter; it must re-check session identity and authorization. It cannot silently restore control after identity or authorization changes.
- Only one active control session per host is proposed for V1. New attempts receive a clear busy state.
- Every exit path releases injected input and stops capture. Host local termination takes priority over client reconnect.

## 5. Platform adapters

### macOS

Use ScreenCaptureKit for display capture after the user grants screen-recording permission; Apple's documentation says the system requests permission, and sample setup notes restart may be needed after permission is granted ([ScreenCaptureKit](https://developer.apple.com/documentation/screencapturekit)). Use documented Accessibility-approved input injection only after explicit user permission. Confirm minimum macOS version, headless/unattended behavior, and any entitlement constraints with a prototype; do not promise them from documentation alone.

### Linux

Use separate adapters for X11 and Wayland. X11 capture/injection can use documented X server facilities but has weaker isolation. Wayland must use compositor-supported portals and RemoteDesktop/EIS capabilities; behavior is compositor/version-specific and must be probed at runtime. If a required portal or permission is unavailable, fail with a user-readable capability error. Do not fall back to privileged daemons or permission bypasses.

## 6. Threading and ownership

- UI objects belong to the Qt main thread.
- Session coordinator serializes lifecycle events in one owned execution context.
- WebRTC owns its documented network/signaling/worker threads; adapter callbacks copy bounded data into owned queues.
- Capture callbacks never block on encoding, transport, or UI work. Queues have fixed limits and documented drop/backpressure policy.
- Platform capture/injection objects have one owner and deterministic stop/join teardown. No detached threads.
- No blocking disk, key-store, or network operation runs on the UI thread.

## 7. Data and security boundaries

The signaling service is trusted for availability and rendezvous, but must not be able to substitute an unauthorized peer. Pairing establishes the device trust record; signaling messages are bound to identities and session nonces. WebRTC's encrypted peer connection protects media and data through TURN, but does not by itself authenticate the application-level device identity; that binding remains an application responsibility. TURN credentials are short-lived and scoped. TURN shared secrets remain server-side.

All network messages are versioned, length-limited, state-checked, and validated before use. Screen pixels and input events are sensitive: neither enter default logs, crash reports, nor analytics. Revocation blocks subsequent sessions. Active sessions end when the host revokes or locally terminates authorization.

## 8. Alternatives and tradeoffs

| Choice | Benefit | Cost / reason not selected |
|---|---|---|
| C++20 + Qt + libwebrtc | Mature cross-platform UI and real-time transport; native platform API access | Heavy build, C++ memory-safety burden, Qt licensing, libwebrtc pin/build complexity |
| Rust + native UI + libwebrtc FFI | Stronger memory safety in shared logic | Large unsafe FFI boundary and duplicated UI/platform integration; ecosystem/build integration must be proven |
| Electron | Fast UI development and browser WebRTC | Higher runtime footprint and less direct capture/input control |
| Custom QUIC/media protocol | Full protocol control | Recreates NAT traversal, congestion control, codec adaptation, and security work; rejected for V1 |
| RFB/VNC | Existing remote desktop model | Does not directly meet adaptive low-latency media and no-port-forwarding internet requirements without substantial additional systems |
| Hosted managed TURN | Lower operator burden | Vendor dependency, recurring cost, and metadata handling; may remain an optional deployment mode |

## 9. Proposed first milestone after approval

One macOS host and one macOS client on the same LAN, explicit host approval, one display, one video stream, basic mouse and keyboard input, visible host indicator, immediate host kill switch, and explicit disconnect. It must include the state machine, bounded queues, permission errors, input release on teardown, and tests. No internet signaling/TURN or cross-platform claims in this milestone. The host/client direction and exact supported hardware should be fixed in the approval record.

## 10. Pending decisions

Owner approval is needed for the stack, server/TURN operations, supported OS baselines, pairing flow, unattended access, single-display scope, and benchmark hardware/targets. See [PROJECT_STATUS.md](PROJECT_STATUS.md). Approval of this draft should be recorded in ADRs before implementation begins.
