# Remote Desktop

Cross-platform remote desktop for macOS and Linux. The first milestone is a **read-only Mac-to-Ubuntu display over one trusted LAN**. Later milestones add remote input, the reverse direction, and internet connections.

## Current state

The session lifecycle core and tests are implemented. A minimal Qt viewer shell is now present behind the `ui` CMake preset; it has no screen capture or network transport and has not been compiled in this environment. No Mac-to-Ubuntu session has been built or verified.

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

With Qt 6.12 or newer installed, configure and build the UI shell with:

```sh
cmake --preset ui
cmake --build --preset ui
```

This tests lifecycle logic only; it does not test screen sharing.

## License

No project license has been selected. Treat the repository as all-rights-reserved until the owner chooses one.
