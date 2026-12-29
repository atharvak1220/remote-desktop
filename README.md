# Remote Desktop

Cross-platform remote desktop for macOS and Linux. The first milestone is a **read-only Mac-to-Ubuntu display over one trusted LAN**. Later milestones add remote input, the reverse direction, and internet connections.

## Current state

Only the session lifecycle core and its tests are implemented. No desktop viewer, screen capture, WebRTC transport, or Mac-to-Ubuntu session has been built or verified. The current CMake/CTest project builds the core only.

## Project guide

- [Architecture](docs/ARCHITECTURE.md): selected design and milestones.
- [Requirements](docs/REQUIREMENTS.md): first milestone acceptance criteria and product boundaries.
- [Security](docs/SECURITY.md): trust boundaries and security requirements.
- [Testing](docs/TESTING.md): evidence needed for claims.
- [Status](docs/PROJECT_STATUS.md): actual implementation and environment state.
- [OpenCode handoff](OPENCODE_HANDOFF.md): instructions for continuing work.

## Core check

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

This tests lifecycle logic only; it does not test screen sharing.

## License

No project license has been selected. Treat the repository as all-rights-reserved until the owner chooses one.
