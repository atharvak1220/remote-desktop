# Project Status and Management

**Last updated:** 2026-12-29
**Phase:** Phase 3 started. The owner authorized the proposed C++20/Qt 6/libwebrtc stack and macOS-to-macOS LAN slice; the end-to-end slice is not complete.

---

## 1. Repository and Environment Assessment (Phase 0)

### 1.1 Repository

- Created new GitHub repository `atharvak1220/remote-desktop` on 2026-12-29 (private, default branch `main`), cloned locally at `/Users/krishshah/programming/remote-desktop`.
- The repository started empty. It now contains proposal documentation plus an initial session lifecycle core, standalone tests, and the OpenCode handoff.
- A pre-existing local repository (`/Users/krishshah/programming/PDF-AI`) is unrelated and was not modified.
- No existing architecture, code, tests, CI, or license exists to preserve.

### 1.2 Development Environment Observed

| Item | Observed |
|---|---|
| Host OS | macOS 26.7.4 (Darwin 25.6.0), arm64, Apple A18 Pro |
| Display | Built-in Liquid Retina 2408×1506 |
| Compilers | Apple clang 21.0.0 (`clang++` present); Swift 6.3.3; Command Line Tools SDKs including macOS 26.5 |
| Xcode build tools | `/usr/bin/xcodebuild` exists but fails because active developer directory is CommandLineTools; full Xcode is not selected |
| Missing toolchain | CMake, Ninja, Qt, libwebrtc/depot_tools, Rust/Cargo, Node/npm, Go, Homebrew, GitHub CLI (`gh`), `coturn` |
| Python | 3.9.6 (system); existing venv in unrelated repo |
| Git/GitHub | Git 2.50.1; HTTPS credentials via osxkeychain with `repo` scope; GitHub API reachable and repo created |
| Linux test machines | None discovered on this host; required for Phase 4/5/7 evidence |
| Intel Mac test machine | Not discovered; required for Intel compatibility evidence |

**Implication:** The selected stack's build dependencies must be installed and pinned before implementation. macOS arm64 is available for early vertical-slice development; Linux and Intel validation require dedicated machines/VMs with GUI sessions (Wayland portals and X11 cannot be fully validated in headless CI alone). Full Xcode is required for notarization/signing workflows and should be installed on release/CI machines.

### 1.3 OpenCode / Multi-Agent Discovery

- Configuration sources found: global `~/.config/opencode/service.json` only; no project `.opencode`, custom agents, plugins, or MCP servers configured.
- Native agents available: primary `build` (lead, all tools except browser/skill), `plan` (read-only), hidden utility agents (`compaction`, `summary`, `title`), and subagents `explore` (read-only search) and `general` (multi-step research/execution). No pre-provisioned specialized agents exist for networking/media/security/QA.
- **How the requested team was staffed:** the lead agent used native `general` subagents with explicit specialist charters (Platform Integration, Networking, Security, Media/Performance, Stack/Tooling & QA) plus independent review. These are role-scoped instances of the same native subagent type, not separately configured persistent agent profiles. This limitation is stated explicitly rather than claiming specialized agents were pre-installed.
- Web search provider returned HTTP 402 (payment required) during this session; research relied on direct retrieval of official documentation/RFCs and subagent investigation. Any fact that could not be confirmed from a primary source is marked "unverified" in documents.

---

## 2. Phase Tracking

| Phase | Description | Status |
|---|---|---|
| 0 | Repository and environment discovery | Complete |
| 1 | Requirements and technical research | Drafted; primary-source checks and gaps remain |
| 2 | Architecture design and approval | Owner authorized the initial stack and slice; remaining platform, license, pairing, deployment, and benchmark decisions stay open |
| 3 | Minimal display-only LAN slice | In progress: Qt + LibVNCClient read-only viewer source and macOS/Ubuntu build CI added; Ubuntu CPack `.deb` artifact configured. Local GUI compile and two-device display test are pending because dependencies and Ubuntu desktop are unavailable here |
| 4 | Cross-platform integration | Not started |
| 5 | Internet connectivity (signaling/STUN/TURN/recovery) | Not started |
| 6 | Reliability and security hardening | Not started |
| 7 | Performance optimization | Not started |
| 8 | Release readiness | Not started |

---

## 3. Agent / Role Assignments

| Role | Native agent used | Responsibilities in this phase | Status |
|---|---|---|---|
| Lead Architect | `build` (primary, current session) | Discovery, coordination, architecture integration, documentation, owner presentation | Active |
| Networking Engineer | `general` subagent (research charter) | WebRTC vs alternatives, ICE/STUN/TURN, discovery, signaling, recovery | Research delegated |
| Media & Performance Engineer | `general` subagent (research charter) | Capture/encode/transport/decode/render, codecs, adaptive streaming, benchmarks | Research delegated |
| Platform Integration Engineer | `general` subagent (research charter) | macOS/Linux capture, input injection, permissions, Wayland/X11 matrix | Research delegated |
| Security Engineer | `general` subagent (research charter) | Threat model, pairing, identity, key storage, DTLS-SRTP binding, signaling/TURN security | Research delegated |
| QA & Reliability Engineer + Stack/Tooling | `general` subagent (research charter) | Stack/tooling/CI/QA evaluation, failure testing, packaging | Research delegated |
| Independent Reviewer | None in this continuation | Independent architecture/security review | Not performed; required before calling proposal reviewed |

**Coordination rules adopted:** single lead owns architecture consistency and final integration; subagents do not edit repository files during research; future implementation will assign non-overlapping file ownership and require independent review (the authoring agent cannot approve its own work). Multiple agent opinions are not treated as evidence; claims require primary sources, tests, or measurements.

### Proposed Future File Ownership (implementation, after approval)

| Area | Owner role | Proposed paths |
|---|---|---|
| Architecture, docs, repo hygiene | Lead Architect | `README.md`, `docs/`, `.github/` |
| Protocol definitions (shared) | Lead + Security + Networking review | `src/protocol/`, `docs/PROTOCOL.md` |
| Identity/pairing/key storage | Security Engineer | `src/security/` |
| Signaling client, ICE/connection manager, discovery | Networking Engineer | `src/net/` |
| Capture/encode/decode/render/input pipeline | Media & Performance Engineer | `src/media/` |
| Platform adapters (macOS/Linux) | Platform Integration Engineer | `src/platform/macos/`, `src/platform/linux/` |
| Desktop UI | Lead Architect (with Media for render surface) | `src/ui/` |
| Signaling/rendezvous server | Networking Engineer | `server/signaling/` |
| Tests, fuzzing, CI, benchmarks | QA & Reliability Engineer | `tests/`, `fuzz/`, `benchmarks/`, `.github/workflows/` |

Any change spanning ownership areas requires lead review and an ADR/protocol update.

---

## 4. Open Decisions Requiring Project-Owner Approval

See ADRs for details. Recommendations are shown first.

| ID | Decision | Recommendation | Alternatives / consequence |
|---|---|---|---|
| D1 | Desktop stack | **Approved to start implementation:** C++20 + Qt 6 + libwebrtc + native platform code (ObjC++/C++) | Rust + Qt/libwebrtc FFI (safer language, heavier integration); Electron (fast UI, higher CPU/memory and weaker native control); Flutter (native plugins, media pipeline less direct); native per-OS UIs (highest effort) |
| D2 | Signaling/rendezvous server stack | Go (small authenticated WSS/REST service) + self-hosted coturn | Rust (memory safety, smaller ecosystem familiarity); managed TURN for ops simplicity (recurring cost/vendor dependency); no server (impossible for general internet NAT traversal) |
| D3 | Desktop transport | **Approved for implementation direction:** WebRTC/libwebrtc; internet signaling and TURN remain later milestones | RFB/VNC over TLS (no NAT traversal, weaker adaptive media); custom QUIC/WebTransport (must build congestion/media/security stack — rejected); proprietary protocol (interop/maintenance/security review burden) |
| D4 | macOS minimum | macOS 14 Sonoma+ (Apple Silicon + supported Intel) | macOS 13 adds older hardware but shorter security support and older ScreenCaptureKit behavior; macOS 15 narrows reach; verify with platform tests |
| D5 | Linux baseline | x86_64; Ubuntu 24.04+/Debian 12+/Fedora current; X11 + GNOME/KDE Wayland portals; ARM64 evaluated | Broad distro claims unsupported without test hardware; wlroots portal support may be partial |
| D6 | Repo visibility / license / product name | Keep private until V1 gate; choose license before public release; product name TBD | Public now risks premature exposure; no license blocks external contribution |
| D7 | Default infrastructure model | Self-hostable signaling + coturn; app supports configurable endpoints; operator/domain TBD | A hosted default service is required for non-technical users; needs domain, TLS certs, abuse/rate-limit operations, cost approval |
| D8 | First slice display scope | **Approved for initial slice:** one selected display; broader V1 multi-display policy remains open | Multi-display layout in V1 increases protocol/render/input-mapping complexity and risk |
| D9 | Pairing UX | Short-lived QR payload + short manual code protected by SPAKE2 (established library); host approval on both flows; camera QR scanning optional/deferred | Camera scanning adds platform permission/dependency work; manual-only weaker UX; high-entropy codes avoid PAKE but are less user-friendly |
| D10 | Unattended access policy | Per-device opt-in only, off by default, visible indicator; macOS may need Apple-approved `persistent-content-capture` entitlement for some VNC behavior (verify before promising) | Enabling globally weakens safety; entitlement request adds Apple approval dependency |
| D11 | Performance baseline hardware and targets | Define reference Mac (Apple Silicon available) + Linux x86_64 hardware; validate provisional targets in PERFORMANCE.md | Without fixed reference hardware, benchmark claims are not comparable |
| D12 | TURN deployment | Self-hosted coturn with short-lived HMAC credentials over TLS/TCP 443 as fallback | Managed TURN could simplify ops but adds vendor dependency/cost |

---

## 5. High-Level Technical Risks

| Risk | Impact | Validation / mitigation |
|---|---|---|
| Wayland portal fragmentation (RemoteDesktop/EIS support varies by compositor/version; user consent may appear per session) | Linux host/input may not work on some desktops | Early platform spike on GNOME and KDE; capability probe; document unsupported compositors; never bypass portals |
| macOS TCC and `persistent-content-capture` entitlement constraints for VNC-like unattended capture | Unattended access may be blocked or require user consent/Apple approval | Verify with ScreenCaptureKit on supported macOS; document explicit permission flow; apply for entitlement only if needed for V1 |
| libwebrtc build/integration cost and binary size; C++ memory-safety exposure | Schedule and reliability/security risk | Pin prebuilt/build strategy, isolate media process, fuzz protocol parsers, sanitizers, strict RAII |
| NAT traversal edge cases (symmetric/CGNAT, UDP blocked) | Internet connections fail or fall back to relay unexpectedly | ICE with TCP/TLS TURN 443 fallback; test with network emulation and real NATs; record route type in UI/stats |
| Latency vs quality tuning across platforms/codecs | Poor perceived responsiveness | Instrument every stage; baseline before optimizing; hardware codecs with software fallback; benchmark matrix |
| Pairing crypto/library availability in C++ (PAKE) | Security or schedule risk | Use a vetted library implementing RFC 9382 SPAKE2 (or choose high-entropy QR flow); independent security review; test vectors |
| Reconnection/state-machine races and stuck input keys | Safety/reliability failures | Explicit state machines, single-owner actors, deadlines, failure-injection tests, TSan/ASan, host input release on all exits |
| Signal/relay infrastructure privacy/metadata and abuse | Operator costs/legal exposure | Minimize logs, authenticate devices, rate-limit, short-lived TURN creds, TLS, self-host deployment docs |
| Linux/X11 has no capture/input consent isolation | Local security exposure on shared machines | Document limitation; app-level explicit host authorization; Wayland preferred where available |
| No Linux/Intel test hardware currently identified | Cannot validate cross-platform claims | Acquire/define test lab (VM with GPU? physical for Wayland/VA-API) before Phase 4 claims |

---

## 6. Known Issues

- A Qt + LibVNCClient read-only viewer exists in `src/viewer/`; it is intended to display a Mac Screen Sharing session and does not send input. It has not yet been compiled or tested end-to-end.
- GitHub Actions is configured to build the Qt + LibVNCClient viewer on macOS 15 and Ubuntu 24.04; the latest workflow result is not yet observed. Current host has Apple Clang 21 and macOS SDK 26.5. CMake, Ninja, Qt 6, and libwebrtc are not installed. `xcodebuild` cannot run with the active CommandLineTools directory. CMake/CTest files are present, but only direct Clang compilation has been verified.
- Linux x86_64 and Intel macOS test devices are not yet available in the known environment.
- Default hosted signaling/TURN service does not exist; V1 internet usability for non-technical users depends on owner decision D7/D12.
- Some vendor/version facts and platform behaviors still require primary-source confirmation and live platform validation before implementation.

## 7. Technical Debt

- The standalone lifecycle test uses a small local assertion harness; integrate it with the selected test framework after the pinned build toolchain is established.
- The state machine currently models lifecycle only; timeout/backoff policy, peer identity, authorization side effects, and capture/input ownership remain to be implemented and tested.

## 8. Release Checklist (V1)

- [ ] Remaining architecture decisions for each milestone approved; applicable ADRs accepted
- [ ] Requirements traceability to tests and review evidence
- [ ] Full automated test suite (unit, integration, failure injection, fuzzing, dependency scan) green
- [ ] Platform compatibility evidence recorded for macOS arm64/Intel and Linux x86_64 X11/GNOME Wayland/KDE Wayland
- [ ] Security review complete; no open critical/high findings
- [ ] Performance benchmarks recorded against defined reference hardware; targets met or deviations documented
- [ ] Packaging signed/notarized (macOS), distribution packages built and installed cleanly (Linux)
- [ ] Permission onboarding verified on clean installs (Screen Recording, Accessibility, Wayland portals)
- [ ] Pairing, revocation, unattended opt-in, session indicator/kill switch, duplicate-session prevention verified
- [ ] Network failure/recovery, network switching, relay outage, host/client crash verified
- [ ] Documentation current (README, requirements, architecture, security, threat model, compatibility, testing, performance, development, protocol, ADRs)
- [ ] Known limitations and troubleshooting guide published
