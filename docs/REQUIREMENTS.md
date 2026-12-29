# Requirements

## Product goal

A desktop app for securely viewing and controlling a Mac or Linux desktop from another Mac or Linux computer. Reliability and security come before performance claims.

## First milestone: Mac host to Ubuntu viewer

- **M1** The Mac user explicitly starts screen sharing and approves a viewer session.
- **M2** macOS screen-recording permission is required; denial is shown clearly and fails closed.
- **M3** The Ubuntu app connects to the Mac on the same trusted LAN and shows one selected display inside its window.
- **M4** Media is carried by WebRTC with DTLS-SRTP; the signaling peer is authenticated and bound to the negotiated DTLS identity.
- **M5** The first milestone is read-only. It sends no keyboard or pointer events.
- **M6** Either side can end the session; ending at the Mac immediately stops capture and transport.
- **M7** A failed/denied connection returns a useful error and releases all owned resources.
- **M8** The project records exact tool/dependency revisions and the results of Mac/Ubuntu build and two-device tests.

## Later scope

After the display milestone is proven: remote mouse/keyboard with explicit permission; Linux host adapters for X11 and Wayland; reverse connection direction; pairing and revocation; local discovery; then internet signaling, ICE/STUN/TURN, and recovery. Each requires separate tests and documentation.

## Out of scope for V1

Clipboard sync, file transfer, audio, remote terminal/commands, multi-user sessions, remote printing, and public exposure of desktop ports.

## Product constraints

- No undocumented APIs or OS permission bypasses.
- No custom cryptography or custom media transport.
- No compatibility or performance claim without test evidence.
- Remote screen and keyboard content never enter logs.
- A local-network-only build must not silently claim internet support.
