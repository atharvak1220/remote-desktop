# Security Requirements

## Assets and boundaries

Screen contents, device identity, session authorization, and future input events are sensitive. LAN discovery and signaling are untrusted until authenticated. The host OS and vetted cryptographic implementations are trusted.

## Controls required for the first session

- Host explicitly approves each session. Capture starts only after approval and OS permission.
- Bind the approved peer identity and fresh session context to the WebRTC DTLS identity/fingerprint. The chosen signaling/pairing scheme is an implementation blocker until independently reviewed.
- Use WebRTC DTLS-SRTP for media and DTLS-secured data channels if data is added later. Never claim a relay or signaling service cannot substitute a peer without the identity-binding design and tests.
- Bind LAN signaling only as narrowly as the selected design permits; do not expose public listener ports or add port-forwarding instructions.
- Stop capture and close the peer connection on host stop, permission loss, or teardown.
- Validate all network-controlled sizes and states. Bound queues and connection deadlines.
- Do not log frames, passwords, pairing codes, tokens, or keyboard content.

## Architecture recheck

The former VNC MVP is removed from the active architecture. VNC compatibility can be convenient on a private LAN, but it was not built/tested and does not meet the intended peer-authenticated WebRTC design. Do not reintroduce it as a hidden fallback.

## Review gates

Before session networking: independent review of peer authentication, signaling transcript, DTLS fingerprint binding, and replay handling. Before adding remote input: explicit permission model, bounds/rate checks, held-key cleanup, and host kill-switch tests.
