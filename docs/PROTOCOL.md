# Protocol Proposal

**Status:** Design outline only. Wire format and cryptographic binding are not approved or implemented.

## Principles

- Signaling and input messages are explicitly versioned and bounded.
- Unknown versions, invalid fields, unexpected state, oversize messages, and replayed messages fail closed with a stable error.
- Discovery data is never an authorization credential.
- Do not transmit clipboard, files, audio, shell commands, or arbitrary remote commands in V1.
- Do not invent cryptography or claim peer authentication from TLS to the signaling server alone.

## Logical message families

1. **Device presence:** protocol versions, opaque device ID, display name, coarse capability flags, expiry. No trust decision.
2. **Pairing:** short-lived challenge, PAKE messages, peer identity confirmation, explicit host approval, result/expiry. Exact encoding and PAKE remain undecided.
3. **Session signaling:** request, host decision, offer/answer, trickled ICE candidates, session nonce, peer identities, protocol version, termination reason.
4. **Input data channel:** bounded pointer position, button state, scroll delta, key code/modifier state, monotonic sequence, and session binding. No text field that logs or persists typed contents.
5. **Diagnostics:** route type and timing/counters only; no screen/input payload.

## Required validation rules

Every message requires an explicit type/version, maximum encoded size, canonical representation for signatures, valid enum/range checks, role and state validation, monotonic/replay checks where applicable, and rate limits. Input positions must be bounded to the negotiated display geometry; key/button state must be tracked so teardown can release it. Candidate and SDP size/count limits must be set from implementation tests.

## Identity and channel binding (open design)

The app must bind the paired device identity and roles to the exact negotiated peer connection, including the DTLS certificate fingerprint and fresh session context. HTTPS/WSS protects the client-to-signaling hop but does not by itself prevent an authorized or compromised signaling service from substituting SDP. Define a canonical signed transcript, key rotation/revocation semantics, and test vectors in an ADR reviewed by security and networking owners before implementing internet sessions. WebRTC's security architecture requires protection of media with SRTP and emphasizes authentication/binding of the peer identity ([RFC 8827](https://www.rfc-editor.org/rfc/rfc8827.html)).

## Transport proposal

- Signaling: authenticated HTTPS/WSS with message deadlines and strict size caps.
- Screen: WebRTC video track with DTLS-SRTP.
- Input: WebRTC data channel; reliability/ordering configuration must be tested for input semantics and stuck-key recovery.
- Connectivity: ICE with STUN and TURN, preferring direct connectivity; issue short-lived TURN credentials.

Exact schema, limits, reliable vs partially reliable input channel behavior, version negotiation, and cryptographic transcript encoding remain pending design review.
