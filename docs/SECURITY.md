# Security Requirements

## Assets and boundaries

Screen contents, device identity, session authorization, and future input events are sensitive. LAN discovery is untrusted address metadata. The signaling channel is trusted only after mutual TLS authentication against an already-paired device identity.

## Proposed first-session design

- Each installation generates a device key and certificate using a vetted platform crypto API. Keep its private key in the OS credential store; exact APIs and certificate profile require implementation review.
- First pairing is an explicit two-way exchange of full SHA-256 certificate fingerprints using QR or manual comparison over a trusted out-of-band path. Store the verified peer fingerprint. If users cannot compare fingerprints securely, abort; do not silently trust a first connection.
- For each session, the Mac opens a short-lived TLS 1.3 mutual-authenticated signaling listener on the selected LAN interface. Both peers check the presented certificate against the stored fingerprint. Close the listener on session end. Do not add a public listener or port-forwarding flow.
- Carry a fresh session ID, role, offer/answer, ICE candidates, and WebRTC DTLS fingerprints only inside the authenticated signaling channel. Bind messages to that session and reject repeats, stale state, unexpected roles, and changed peer identities.
- Host explicitly approves each session. Start capture only after host approval and macOS permission. Close capture, signaling, and peer transport on stop or permission loss.
- WebRTC media uses DTLS-SRTP; all data channels use DTLS. Secure signaling is still necessary because altered SDP fingerprints can substitute a peer ([RFC 8827](https://www.rfc-editor.org/rfc/rfc8827.html)). TLS 1.3 is specified in [RFC 8446](https://datatracker.ietf.org/doc/rfc8446/).
- Bound message sizes, rates, queues, and deadlines. Do not log frames, private keys, fingerprints, pairing material, tokens, or keyboard content.

## Review gates

This design is not implemented or independently reviewed. Before networking code, the reviewer must assess and record:

1. Whether full fingerprint comparison is a usable, authenticated first-pairing ceremony; specify QR payload and manual fallback without shortening the verification value.
2. Certificate/key algorithms, generation, storage, validation, renewal, rotation, revocation, and recovery on macOS and Ubuntu.
3. Mutual TLS behavior and strict peer pin checks in the selected Qt TLS backend; reject fallback to unpinned or older TLS.
4. How the accepted signaling identity binds to the exact WebRTC DTLS fingerprint and session roles, including renegotiation.
5. Fresh session IDs, message ordering, replay/stale candidate handling, bounded parsing, timeouts, and denial-of-service limits.
6. Host listener interface selection, firewall behavior, shutdown, and explicit approval before capture.

Review outcome must name the reviewed commit, reviewer, findings, and disposition. Critical/high findings block network implementation. Before remote input, separately review authorization, rate/size checks, held-key cleanup, and host stop behavior.

The removed VNC viewer must not return as a hidden fallback. LAN-only scope does not make unauthenticated signaling safe.
