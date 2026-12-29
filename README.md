# Remote Desktop

A cross-platform, secure, low-latency remote desktop application for **macOS** and **Linux** (LAN and internet), currently at the **first implementation milestone**. A pure C++ session lifecycle core and standalone tests exist; the desktop UI and media pipeline are not implemented yet.

- **Repository:** <https://github.com/atharvak1220/remote-desktop> (private)
- **Status:** Phase 2 — architecture proposal awaiting project-owner approval
- **Working name:** Remote Desktop (product name and license TBD)
- **Priorities (strict order):** 1. Reliability · 2. Performance · 3. Security

## What we are building

A normal desktop application that lets a user remotely view and control another desktop:

- Ubuntu/Linux controls a Mac; a Mac controls a Linux desktop; same-OS pairs also work.
- The remote desktop renders inside a movable, resizable application window.
- Full mouse and keyboard control, including shortcuts via an explicit remote-modifier mode.
- Works on a local network without internet, and across the internet without port forwarding or router configuration.
- Direct peer-to-peer connections are preferred; an encrypted TURN relay is used only when direct connectivity fails.
- The host explicitly authorizes every session by default, sees a clear active-session indicator, and can terminate immediately.

**V1 explicitly excludes** clipboard sync, file transfer, audio, remote terminals/commands, multi-user control, and remote printing. See [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md).

## Current phase and guardrails

The owner authorized starting the recommended C++20/Qt 6/libwebrtc direction with a macOS-to-macOS LAN slice. Read [OPENCODE_HANDOFF.md](OPENCODE_HANDOFF.md) for the current implementation state, tested command, and next tasks. Other open decisions remain tracked in [docs/PROJECT_STATUS.md](docs/PROJECT_STATUS.md).

- Do not implement features or out-of-scope capabilities before architecture approval.
- Do not claim compatibility, performance, or security properties without recorded evidence.
- Do not use undocumented OS APIs, bypass permissions, or invent cryptography.

## Documentation

| Document | Purpose |
|---|---|
| [OPENCODE_HANDOFF.md](OPENCODE_HANDOFF.md) | Current implementation state and continuation instructions for OpenCode |
| [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) | V1 scope, functional/reliability/performance/security/platform requirements, acceptance criteria |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Proposed system architecture, components, connection flow, state machines, ownership model |
| [docs/SECURITY.md](docs/SECURITY.md) | Security architecture, controls, key management, review requirements |
| [docs/THREAT_MODEL.md](docs/THREAT_MODEL.md) | Assets, trust boundaries, attacker model, threats and mitigations |
| [docs/COMPATIBILITY.md](docs/COMPATIBILITY.md) | Platform capability matrix, permissions, limitations, test status |
| [docs/PROTOCOL.md](docs/PROTOCOL.md) | Versioned signaling, session, and input protocol design |
| [docs/TESTING.md](docs/TESTING.md) | Test strategy, failure injection, CI matrix, evidence requirements |
| [docs/PERFORMANCE.md](docs/PERFORMANCE.md) | Metrics, proposed targets, benchmark methodology, reporting template |
| [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) | Toolchain, standards, repo layout, workflow, Definition of Done |
| [docs/PROJECT_STATUS.md](docs/PROJECT_STATUS.md) | Phase tracking, agent/role ownership, open decisions, risks, known issues, release checklist |
| [docs/adr/](docs/adr/) | Architecture Decision Records (proposed/pending approval) |

## Environment observations (2026-12-29)

Discovery ran on macOS 26.7.4 (Darwin 25.6.0, arm64 / Apple A18 Pro) with Apple clang 21, Swift 6.3.3, and Python 3.9.6 available. Node.js, Rust, CMake, Homebrew, and Go were not found; `xcodebuild` is available, but full Xcode IDE presence was not established. The selected stack's toolchain will therefore need to be installed and pinned in a bootstrap step before implementation. This is documented in [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## License

No license has been selected. Until the project owner chooses one, treat the repository as all-rights-reserved.
