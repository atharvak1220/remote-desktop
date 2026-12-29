# Threat Model

**Status:** Initial proposal; requires independent security review.

## Assets

- Screen contents and interaction context.
- Keyboard and mouse events, including credentials typed into remote applications.
- Device identity private keys, pairing material, session authorization, and TURN credentials.
- Integrity of host authorization and remote input.
- Availability and correctness of session lifecycle and local termination.
- Device inventory and network metadata.

## Adversaries and assumptions

Consider a malicious LAN peer, internet attacker, compromised/curious signaling or TURN operator, malicious paired device, malicious or malformed network peer, local unprivileged user, compromised dependency, and attacker able to interrupt/reorder/delay traffic. The OS kernel and approved cryptographic primitives are trusted. A fully compromised endpoint can access its own screen/input and is out of scope for transport encryption.

## Threats and proposed mitigations

| Threat | Impact | Mitigation / validation |
|---|---|---|
| Spoofed LAN discovery | User connects to attacker | Treat discovery as hints; show identity; require authenticated pairing and host approval |
| Signaling substitution or replay | Attacker becomes peer or revives old authorization | Bind identity, role, session nonce, protocol version and DTLS fingerprint; replay tests and independent review |
| Weak/guessed pairing code | Unauthorized device pairing | Short expiry, attempt limits, host confirmation, reviewed PAKE, rate limits and audit of test vectors |
| TURN or signaling reads session content | Screen/input disclosure | DTLS-SRTP and encrypted data channels end-to-end; relay-only tests and packet inspection; no plaintext termination |
| Stolen client/device key | Unauthorized future access | OS secure storage, revocation, minimal scope, clear device removal, no plaintext export |
| Malformed or oversized protocol input | Crash, memory exhaustion, injection | Schema/version validation, bounded parsing, fuzzing, sanitizers, rate limits |
| Stuck injected key/button after crash/network loss | Host left in unsafe state | Track pressed state, release on every teardown path, watchdog, failure injection |
| Silent reconnect after authorization changes | Unexpected remote control | Fresh identity/authorization check; host approval policy; terminal revocation state |
| Permission bypass or confused consent | Unauthorized capture/control | Use documented OS APIs and OS prompts; fail closed; test permission denial/revocation |
| Logs/crash reports expose content or credentials | Privacy compromise | Structured redaction, sentinel tests, no content capture in reports |
| DoS via connection attempts or TURN allocation | Service/resource exhaustion | Auth, quotas, deadlines, per-device limits, bounded concurrent sessions and rate limits |
| Dependency compromise | Code execution or data theft | Pinned revisions/checksums, provenance review, vulnerability scanning, reproducible builds |

## Security validation before release

Test revoked identities, wrong peer fingerprints, replayed offers, expired pairing/TURN credentials, malicious sizes/enums, authorization changes during reconnect, relay-only traffic confidentiality, host kill-switch timing, permission denial/revocation, and key/button release on all error exits. Record independent review findings and do not claim no critical/high findings without evidence.

## Residual risks

A malicious paired client can record or misuse content it is legitimately shown. X11 sessions generally provide weaker isolation than portal-mediated Wayland. Signaling and relays can observe timing, endpoint metadata, and traffic volume. Endpoint compromise and OS-level keylogging/screen capture are outside application-layer protection.
