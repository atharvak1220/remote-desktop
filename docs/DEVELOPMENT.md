# Development Guide

**Status:** Proposed workflow; Phase 3 implementation has started. See [OPENCODE_HANDOFF.md](../OPENCODE_HANDOFF.md) for current commands and implementation status.
**Related:** [ARCHITECTURE.md](ARCHITECTURE.md), [TESTING.md](TESTING.md), [PROJECT_STATUS.md](PROJECT_STATUS.md), [adr/](adr/)

---

## 1. Working Principles

1. **Reliability → Performance → Security**, in that order, but never trade away a security requirement for performance.
2. **Evidence over assertion.** Every compatibility claim, benchmark, and security property must link to a test, measurement, review, or primary-source citation.
3. **No silent decisions.** Architectural choices are recorded as ADRs; assumptions and unknowns are explicit.
4. **No feature creep.** V1 scope is fixed in [REQUIREMENTS.md](REQUIREMENTS.md). Out-of-scope features are rejected even if easy.
5. **No insecure shortcuts.** No undocumented OS APIs, permission bypasses, disabled TLS verification, plaintext key storage, custom cryptography, or secret logging.
6. **Small, reviewable changes.** One concern per change; tests and docs updated with code.

---

## 2. Selected Technology Baseline (Proposed)

The architecture recommendation is:

| Layer | Choice | Notes |
|---|---|---|
| Desktop app | C++20, Qt 6 LTS, CMake + Ninja | Qt for native windows, dialogs, tray/menu-bar, settings; licensing decision required (LGPLv3 dynamic linking obligations vs commercial) |
| Realtime media/transport | libwebrtc (pinned revision) | ICE/STUN/TURN, DTLS-SRTP, SCTP DataChannels, congestion control, codecs; BSD-3-Clause |
| Platform integration | Objective-C++ (macOS), C++ (Linux) | ScreenCaptureKit, CGEvent, VideoToolbox, Security framework; X11/PipeWire/portals/libei/VA-API/libsecret/Avahi |
| App cryptography | To be finalized in ADR-0004 | Established library only (for example OpenSSL or libsodium plus an established PAKE implementation); see [SECURITY.md](SECURITY.md) |
| Signaling/rendezvous server | Go (current stable, pinned) | Small authenticated HTTPS/WSS service; standard library TLS/crypto; minimal dependencies |
| TURN/STUN | coturn | Self-hostable; TLS/TCP 443 fallback; short-lived HMAC credentials |
| Build/deps | CMake presets, Ninja, pinned dependency manifest | Exact manager (vcpkg vs Conan vs vendored pinned sources) and libwebrtc acquisition strategy require a build spike + ADR |
| Tests | GoogleTest/GoogleMock (core/media/net), Qt Test (UI), Go `testing`, libFuzzer | Plus integration harness, failure injection, benchmarks |
| CI | GitHub Actions | macOS arm64 (and Intel where available), Ubuntu; self-hosted/lab machines for Wayland/X11/GPU/perf tests |

Rationale and rejected alternatives are in [ARCHITECTURE.md](ARCHITECTURE.md) and [ADR-0001](adr/0001-desktop-stack.md). The exact pinned compiler, Qt, libwebrtc, Go, and dependency versions must be recorded in the repository toolchain manifest when implementation begins; do not rely on "latest".

### 2.1 Why not a slower path

- **Electron** would provide WebRTC quickly but adds high memory/CPU overhead, a large browser attack surface, and weaker native capture/input control.
- **Flutter** adds a second runtime/plugin layer and complicates direct native frame and input plumbing.
- **Pure Rust + `webrtc-rs`** improves memory safety but trades away libwebrtc's maturity in congestion control, hardware codec integration, and deployment history; Rust + libwebrtc FFI adds a heavy unsafe boundary and build complexity.
- **Native UIs per OS** duplicate the entire application shell for limited gain in V1.
- **Custom transport** would require building congestion control, NAT traversal, and encryption, multiplying security and reliability risk.

C++ memory-safety risk is managed with modern C++ ownership rules, bounds-safe types, compiler warnings-as-errors, sanitizers, fuzzing, static analysis, small components, and independent review. A future refactor could isolate the media stack in a helper process if measurements show a reliability benefit (ADR required).

---

## 3. Development Environment

### 3.1 Discovery Host (Observed 2026-12-29; refresh before toolchain installation)

- macOS 26.7.4 (Darwin 25.6.0), arm64 Apple A18 Pro, 2408×1506 display.
- Apple clang 21.0.0 and Command Line Tools SDKs present; Swift 6.3.3; Python 3.9.6.
- **Observed available:** Apple Clang and `xcodebuild`. **Not found:** CMake, Ninja, Qt, depot_tools/libwebrtc, Rust, Node, Go, Homebrew, `gh`, `coturn`. Verify these observations before installing dependencies.
- GitHub HTTPS credentials work (repository created); Git 2.50.1.
- No Linux or Intel Mac test environment was found.

### 3.2 Bootstrap Prerequisites (Before Qt/libwebrtc integration)

macOS build/development host:

1. Install full Xcode (required for notarization, signing workflows, and Instruments) and select it with `xcode-select`.
2. Install CMake, Ninja, pkg-config (Homebrew or pinned standalone binaries).
3. Install Go (pinned version in `go.mod`/toolchain file).
4. Install depot_tools and fetch/build the pinned libwebrtc revision, or adopt a verified prebuilt pipeline (decision + supply-chain review in ADR).
5. Install Qt 6 LTS (official installer or CI provisioning script) with only required modules; record version and license mode.
6. Install `coturn` locally (or run via container) for integration tests.
7. Install Python 3.11+ for tooling scripts (current system Python 3.9.6 is older than many tools expect).

Linux test/development hosts (must be procured/defined):

- x86_64 machine/VM with Ubuntu 24.04 LTS (or newer LTS), an X11 session, GNOME Wayland session, and KDE Plasma Wayland session; optional Intel/AMD GPU for VA-API validation.
- Linux ARM64 is stretch/evaluation only.
- For real Wayland portal tests, use a real graphical login session; headless compositors are insufficient for final evidence.

Do not commit machine-specific paths, certificates, Apple credentials, or tokens. Use a `.env.example` only for non-secret configuration templates.

### 3.3 Reproducible Builds

- Pin compiler minimums and exact CI images/tool versions.
- Pin third-party source revisions/checksums; commit lockfiles/SBOM inputs.
- Build scripts must be non-interactive and fail on missing prerequisites.
- Release artifacts record source commit, toolchain versions, dependency versions, and build flags.
- libwebrtc's heavy build requires a deliberate strategy (CI caching, prebuilt artifacts built from a pinned revision by the project, or source builds on dedicated runners). **No untrusted third-party binary is accepted without provenance and hash verification.**

---

## 4. Proposed Repository Layout

```
.
├── README.md
├── docs/
│   ├── adr/
│   ├── ARCHITECTURE.md
│   ├── COMPATIBILITY.md
│   ├── DEVELOPMENT.md
│   ├── PERFORMANCE.md
│   ├── PROTOCOL.md
│   ├── REQUIREMENTS.md
│   ├── SECURITY.md
│   ├── TESTING.md
│   ├── THREAT_MODEL.md
│   └── PROJECT_STATUS.md
├── src/
│   ├── app/                 # Qt application bootstrap, CLI flags, lifecycle
│   ├── ui/                  # Windows, dialogs, models, tray/menu-bar indicator
│   ├── core/                # Session orchestrator, state machines, config, errors
│   ├── protocol/            # Versioned signaling/input messages, validation, signing
│   ├── security/            # Device identity, pairing, trust store, revocation, redaction
│   ├── net/                 # Discovery, signaling client/server connection, ICE manager
│   ├── media/               # Capture pipeline control, codecs, adaptive controller, renderer
│   ├── input/               # Client capture, framing, host validation, input state tracker
│   ├── platform/
│   │   ├── macos/           # Objective-C++ adapters (capture, injector, keychain, TCC, mDNS)
│   │   └── linux/           # X11/Wayland capture, XTest/portal/libei injection, libsecret, Avahi
│   └── common/              # Bounded queues, clocks, logging redaction, status/result types
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── fuzz/
│   ├── fixtures/            # Protocol vectors, RFC PAKE vectors, synthetic frames
│   └── benchmark/
├── tools/                   # Dev scripts, fault-injecting signaling proxy, synthetic host
├── server/
│   └── signaling/           # Go signaling/rendezvous service + tests
├── deploy/                  # coturn config templates, docker-compose, TLS/reverse proxy docs
└── .github/workflows/       # CI
```

Platform-specific types must not leak outside `src/platform/<os>/`; shared interfaces live in `src/media/`, `src/input/`, `src/security/`, `src/net/`. `protocol` code must be usable by both app and tests, with no UI/network side effects.

---

## 5. Coding Standards

### 5.1 C++ (Core, Media, Net, Protocol, Platform)

- C++20, no exceptions across component boundaries, no RTTI in core/media (libwebrtc compatibility); use `Status`/`Result<T>`-style error returns. No silent error swallowing; every error is handled, propagated, or explicitly converted with context.
- RAII everywhere; no raw owning pointers; `std::unique_ptr` by default; `std::shared_ptr` only for genuinely shared lifetime; `std::span`/`std::string_view` for non-owning views; bounds-checked access.
- No detached threads; each thread has one owner, a name, a stop token/deadline, and a documented join point. Cross-thread communication uses immutable messages or explicitly synchronized bounded queues.
- No blocking I/O on the UI thread. No unbounded queues, retry loops, or waits.
- Memory-safety hygiene: initialize members, avoid manual memory management, use `std::array`/containers, avoid `reinterpret_cast` except at documented FFI/platform boundaries with static assertions.
- All external input (network, DataChannel, SDP, file config, platform callbacks) is untrusted: validate lengths, ranges, enums, UTF-8, state transitions.
- Format with `clang-format`; naming per Google C++ style in core/media/net/protocol/platform and idiomatic Qt naming in UI widgets/adapters; `clang-tidy` clean (documented exceptions only); compile with `-Wall -Wextra -Wpedantic -Werror` plus conversion/security warnings where practical.
- Qt: dynamic linking for LGPLv3 compliance unless a commercial license is purchased; include license notices and offer relinkable objects/source as required by counsel.

### 5.2 Objective-C++ / Platform Code

- Keep Objective-C++ thin; C++ interfaces expose plain types and RAII wrappers. ARC enabled. No undocumented APIs. Handle permission denial and revocation explicitly.
- Wrap platform callbacks into owned C++ objects; invalidate observers/callbacks before destruction; use main queue/dispatch queue rules explicitly.

### 5.3 Go (Server)

- Current stable Go pinned via `go.mod` + toolchain; `gofmt`, `go vet`, `staticcheck`, `govulncheck`; minimal dependencies; standard library `crypto/tls`, `crypto/ed25519`; strict message size/time limits; context deadlines everywhere; structured logs with redaction; tests + fuzz tests; no panic in request handlers.

### 5.4 Protocol and Serialization

- Versioned messages only; reject unknown/invalid fields per schema; bounded sizes; canonical signing input over exact bytes; constant-time MAC/signature verification via library APIs; test vectors for every signed message and input record.
- Never parse and re-serialize before signature verification in a way that changes bytes. Verify signature over the exact received representation.

### 5.5 Logging and Secrets

- Structured logs with stable event names, severity, session ID (random, not secret), component. No keyboard contents, screen content, pairing codes, private keys, session tokens, TURN passwords, or full IP addresses in default logs.
- Use centralized redaction helpers; add tests that inject sentinel secrets and assert they never appear in logs/diagnostics.
- Crash/error reports never include memory dumps or captured frames by default.

---

## 6. Engineering Workflow

### 6.1 Branching and Review

- Work on short-lived branches/PRs; `main` protected; required CI and at least one independent review.
- **Independent reviewer rule:** the authoring agent/role cannot approve its own change. Reviewer checks correctness, races, resource ownership, error handling, security assumptions, scope, complexity, tests, and docs.
- Architectural changes require an ADR and lead approval before implementation.
- Protocol changes require version bump/negotiation review by Lead + Security + Networking and updated vectors/docs.

### 6.2 Multi-Agent Coordination

- Available native subagents are `explore` (read-only search) and `general` (research/execution). Specialist roles are implemented as role-scoped `general` subagent sessions with explicit charters; there are no distinct pre-configured networking/media/security/QA agent profiles in this environment.
- The lead owns final integration and resolves conflicts. Agents must state assumptions, interface dependencies, and open questions.
- During research, agents do not edit repository files. During implementation, each change has one authoring role and non-overlapping file ownership; changes spanning ownership areas require coordination by the lead.
- Multiple agents agreeing is not evidence; tests, primary sources, benchmarks, and independent review are.
- Never let an agent mark a feature done without the Definition of Done evidence.

### 6.3 Phase Gates

- **Phase 2 exit:** project owner approves architecture and decisions D1–D12 (or modifies them); ADRs accepted; security review of the design recorded.
- **Phase 3 exit:** minimal vertical slice works end-to-end on at least one direction on local network with explicit approval, capture, streaming, mouse/keyboard input, disconnect, and tests; architecture/security reviewers sign off.
- **Phase 4 exit:** all four direction combinations validated on the documented platform matrix; X11 and Wayland tested separately; limitations documented.
- **Phase 5 exit:** internet connectivity proven with signaling, ICE/STUN/TURN fallback, authenticated sessions, network switching/recovery, and threat-model tests (SDP substitution, replay, revoked device, relay failure).
- **Phase 6 exit:** failure injection and security hardening complete; no open critical/high findings.
- **Phase 7 exit:** benchmark baselines and optimizations recorded; regressions bounded; targets status reported.
- **Phase 8 exit:** full release checklist in [PROJECT_STATUS.md](PROJECT_STATUS.md) satisfied with evidence.

---

## 7. Definition of Done

A feature is **not done** because it compiles. It is done only when all apply:

1. Requirement(s) defined and linked ([REQUIREMENTS.md](REQUIREMENTS.md)).
2. Design reviewed (ADR if architectural); security implications assessed.
3. Implementation merged with error handling and cancellation/timeouts.
4. Automated tests added (unit and, where relevant, integration/failure/fuzz) and passing in CI.
5. Security considered: untrusted input validation, secrets handling, authorization, abuse limits; security review where applicable.
6. Performance considered and measured if it affects the pipeline/UI responsiveness.
7. Documentation updated (architecture/protocol/compatibility/testing/performance/known limitations).
8. Independent code review completed by a non-author.
9. Integration verified on target platform(s) and in CI where available.
10. Evidence recorded in the PR/issue: commands run, test results, platform/OS, measurements, known limitations.

If any item is not applicable, state why in the PR rather than silently skipping it.

---

## 8. Agent Role Charters (Implementation)

- **Lead Architect:** owns architecture consistency, interfaces, integration, ADRs, scope, final owner communication.
- **Networking Engineer:** discovery, signaling client/server, ICE/STUN/TURN, connection manager, reconnect/network-change state machines, server deployment.
- **Media & Performance Engineer:** capture-to-render pipeline, codecs/hardware acceleration, adaptive controller, input prioritization, instrumentation, benchmarks.
- **Platform Integration Engineer:** macOS/Linux adapters, permissions/portals, capture/input/keychain/network monitoring, packaging constraints.
- **Security Engineer:** threat model, pairing/identity/key storage, protocol security review, dependency/supply-chain security, pre-release review. Reviews security-sensitive changes independently.
- **QA & Reliability Engineer:** test strategy/automation, failure injection, CI matrix, fuzzing, compatibility evidence, release checklist verification.
- **Independent Code Reviewer:** separately assigned non-author review of code and architecture; cannot approve own work.

---

## 9. Release and Distribution Basics (To Validate in Phase 8)

- **macOS:** Developer ID signed `.app` inside signed/notarized `.dmg`; hardened runtime; no App Sandbox for V1 unless proven compatible with ScreenCaptureKit + Accessibility input injection (likely incompatible; must verify). Electron-free native Qt app; Sparkle not applicable (not macOS native updater? Sparkle is macOS updater, could be used; auto-update deferred unless approved). Document TCC permission onboarding and app restart requirements.
- **Linux:** signed `.deb` and `.rpm` (distro dependency handling) and possibly tarball/AppImage; Flatpak/Snap deferred because X11 capture/input and portal/libei constraints need separate design. Package includes desktop entry, icons, udev/portal notes; no setuid/root daemon.
- **Server:** container image + docker-compose for signaling + coturn + TLS termination; deployment guide covering DNS, certificates, firewall ports (443/TLS, TURN 443/TCP/TLS, UDP relay range), secrets generation, backups, upgrade, rate limits. TURN shared secret never shipped in client.
- **Signing keys:** held outside repository in owner-controlled secure storage; CI access restricted; release provenance recorded. No secrets in GitHub Actions logs.
- **Update path:** V1 must document how security updates are delivered; automatic update is not assumed and requires its own threat review.
