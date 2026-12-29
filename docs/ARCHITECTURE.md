# Architecture (Rechecked)

**Status:** Direction for the LAN-first product; no end-to-end app implementation exists.

## First milestone

Show one Mac display in an Ubuntu desktop window over a trusted local network. Keep this milestone read-only. Do not add mouse/keyboard forwarding, internet relay, or unattended access yet.

## Proposed components

- **Desktop UI:** C++20 and Qt 6 on macOS and Ubuntu.
- **macOS capture host:** ScreenCaptureKit behind a small Objective-C++ adapter. Start capture only after the host approves and macOS grants screen-recording access. Apple documents display/window capture and the required permission flow in its [ScreenCaptureKit guide](https://developer.apple.com/documentation/screencapturekit/capturing-screen-content-in-macos).
- **Ubuntu viewer:** Qt Widgets window. The current shell is a placeholder; a frame renderer is not implemented.
- **Media/transport:** pinned libwebrtc. Use WebRTC video and its DTLS-SRTP protection; do not create a custom media transport. WebRTC itself does not define signaling ([WebRTC peer connections](https://webrtc.org/getting-started/peer-connections)).
- **LAN signaling:** Ubuntu connects to an ephemeral macOS host listener using TLS 1.3 mutual authentication. Device certificates are pinned after users verify each other's full SHA-256 certificate fingerprint out of band (QR or manual comparison). Discovery is only an address hint.
- **Session core:** existing explicit state machine remains the lifecycle authority. Capture and transport side effects belong to a coordinator, not the UI.

## Connection outline

1. Mac user starts a share and approves the session.
2. The devices complete first-time, out-of-band certificate fingerprint verification; each stores the other's identity in its OS credential store.
3. Ubuntu connects to the host's TLS 1.3 mutual-authenticated signaling listener. Both sides check the peer certificate against the stored fingerprint.
4. The authenticated signaling channel carries a fresh session ID, roles, offer/answer, ICE candidates, and the WebRTC DTLS certificate fingerprints. Reject stale or mismatched session state.
5. WebRTC establishes the peer transport; the Mac sends display frames; Ubuntu renders them.
6. Either side can disconnect; host stop immediately ends capture and transport.

This is a design proposal, not implemented or independently reviewed. First pairing must fail closed if users cannot compare fingerprints over a trusted out-of-band path. Never accept a new key silently or trust mDNS/IP discovery as identity. Details of certificate format, OS key-store APIs, rotation, and revocation remain implementation decisions.

## Platform plan

- **macOS host:** ScreenCaptureKit; document and handle permission denial/revocation.
- **Ubuntu viewer:** ordinary window/rendering path; no capture permission required for this milestone.
- **Later Linux host:** separate X11 and Wayland adapters. Wayland capture/control must use compositor-supported portals; see the [XDG RemoteDesktop portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.RemoteDesktop.html). Do not claim Linux-host support until tested per compositor.

## Why this architecture

- Native capture APIs respect OS permissions and avoid asking VNC to serve as the product transport.
- WebRTC provides established media transport, ICE, and encrypted media channels. Its security guidance warns that signaling must protect DTLS fingerprints or peers need independent identity verification ([RFC 8827](https://www.rfc-editor.org/rfc/rfc8827.html)). TLS 1.3 is the proposed signaling protection ([RFC 8446](https://datatracker.ietf.org/doc/rfc8446/)).
- LAN-only first keeps signaling and failure cases smaller. STUN/TURN and internet rendezvous come later.

## Explicitly deferred

Remote input, pairing persistence/revocation, device discovery, Linux hosting, internet sessions, TURN, audio, clipboard, file transfer, and multi-display support.
