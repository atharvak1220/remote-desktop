# Security Design

**Status:** Proposed controls; subject to independent security review and owner approval.

## Security objectives

- Only a paired and authorized client can view or control a host.
- Host approval is required for each session by default; unattended access is a separate explicit opt-in.
- Screen media and input remain confidential and integrity-protected across direct and TURN paths.
- Host users can see and terminate active control immediately.
- Revocation and permission loss prevent new control and cause safe teardown.
- Secrets and user content do not enter default logs or diagnostics.

## Trust boundaries

1. **Local UI and platform OS:** user approvals and OS permission prompts are authoritative. The app does not bypass them.
2. **LAN discovery:** untrusted, spoofable hints; it may identify candidates but never authenticates devices.
3. **Signaling service:** trusted for rendezvous availability, not for authorization or peer identity. It can observe connection metadata and must not substitute a peer.
4. **TURN relay:** trusted to forward packets and provide availability only; it must not possess peer session keys or plaintext.
5. **Peer device:** trusted only after the paired identity is checked and the host authorizes the session.
6. **Network and protocol input:** hostile; all fields, lengths, state transitions, and rates are validated.

## Proposed controls

- Generate a unique device key pair using an established OS or cryptographic library; store private keys in Keychain on macOS and an appropriate Linux secret service where available. Define an explicit encrypted fallback only if the platform secret store is unavailable.
- Pair through a short-lived, rate-limited flow with explicit host confirmation. A human-entered short code must use a reviewed PAKE implementation and transcript/key confirmation; do not design custom cryptography. RFC 9382 describes SPAKE2 but is Informational and notes it was not selected by the CFRG PAKE competition, so selecting it is not automatic approval ([RFC 9382](https://datatracker.ietf.org/doc/html/rfc9382)).
- Bind authenticated device identities, session ID, roles, protocol version, and fresh nonces to signaling and the negotiated peer connection. Reject identity changes and replayed/expired sessions. The exact DTLS certificate fingerprint binding and signature transcript require an ADR and independent review.
- Use WebRTC DTLS-SRTP for media and authenticated encrypted data channels for input. TURN gets only encrypted packets. Validate this property for the selected libwebrtc API and configuration before claiming end-to-end protection.
- Issue short-lived TURN credentials from an authenticated service; keep the TURN shared secret on the server only. Rate-limit registration, pairing, offers, and allocation issuance.
- Host approval is per session by default. Show a persistent active-session indicator, remote identity, and immediate stop control. Revoke input first during shutdown; release all pressed buttons/keys.
- Bound message/frame sizes, queue sizes, rates, candidate counts, retries, and deadlines. Reject malformed or unexpected state transitions.
- Centralize redaction. Never log pairing codes, private keys, session tokens, TURN passwords, keyboard contents, screenshots, or full IP addresses by default.
- Pin dependencies, record provenance/checksums and SBOM inputs, scan dependencies, and review security advisories before releases.

## Open security questions

- Which established PAKE implementation has a maintained, audited C/C++ integration and test vectors?
- How will the signaling server authenticate a device without becoming the source of truth for pairing?
- Which exact libwebrtc API exposes/verifies certificate fingerprints and binds them to the paired identity?
- What Linux secret-store behavior is acceptable on headless or minimal installs?
- What are macOS unattended capture entitlement and Accessibility permission constraints for the selected minimum OS?
- What metadata and retention policy apply to self-hosted and any optional managed rendezvous/TURN services?

These questions block security claims and implementation of pairing/Internet sessions until resolved.
