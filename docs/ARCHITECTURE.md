# Architecture (Rechecked)

**Status:** Direction for the LAN-first product; no end-to-end app implementation exists.

## First milestone

Show one Mac display in an Ubuntu desktop window over a trusted local network. Keep this milestone read-only. Do not add mouse/keyboard forwarding, internet relay, or unattended access yet.

## Proposed components

- **Desktop UI:** C++20 and Qt 6 on macOS and Ubuntu.
- **macOS capture host:** ScreenCaptureKit behind a small Objective-C++ adapter. Start capture only after the host approves and macOS grants screen-recording access. Apple documents display/window capture and the required permission flow in its [ScreenCaptureKit guide](https://developer.apple.com/documentation/screencapturekit/capturing-screen-content-in-macos).
- **Ubuntu viewer:** Qt window that renders received frames.
- **Media/transport:** pinned libwebrtc. Use WebRTC video and its DTLS-SRTP protection; do not create a custom media transport. WebRTC itself does not define signaling ([WebRTC peer connections](https://webrtc.org/getting-started/peer-connections)).
- **LAN signaling:** a short-lived host session to exchange offer/answer and ICE candidates. The exact peer-authentication and DTLS fingerprint binding must be reviewed before networking code is written.
- **Session core:** existing explicit state machine remains the lifecycle authority. Capture and transport side effects belong to a coordinator, not the UI.

## Connection outline

1. Mac user starts a share and approves the session.
2. Ubuntu user selects/enters the Mac’s LAN address and completes the agreed pairing check.
3. Authenticated signaling exchanges session descriptions and ICE candidates.
4. WebRTC establishes the peer transport; the Mac sends display frames; Ubuntu renders them.
5. Either side can disconnect; host stop immediately ends capture and transport.

The pairing method, exact LAN signaling mechanism, and peer-identity binding remain open architecture details. Do not substitute an unauthenticated TCP exchange or trust discovery alone.

## Platform plan

- **macOS host:** ScreenCaptureKit; document and handle permission denial/revocation.
- **Ubuntu viewer:** ordinary window/rendering path; no capture permission required for this milestone.
- **Later Linux host:** separate X11 and Wayland adapters. Wayland capture/control must use compositor-supported portals; see the [XDG RemoteDesktop portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.RemoteDesktop.html). Do not claim Linux-host support until tested per compositor.

## Why this architecture

- Native capture APIs respect OS permissions and avoid asking VNC to serve as the product transport.
- WebRTC provides established media transport, ICE, and encrypted media channels. It still needs authenticated signaling and peer identity binding; encryption alone does not prove the peer is the intended device ([RFC 8827](https://www.rfc-editor.org/rfc/rfc8827.html)).
- LAN-only first keeps signaling and failure cases smaller. STUN/TURN and internet rendezvous come later.

## Explicitly deferred

Remote input, pairing persistence/revocation, device discovery, Linux hosting, internet sessions, TURN, audio, clipboard, file transfer, and multi-display support.
