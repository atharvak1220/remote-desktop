# Remote Desktop Viewer

A read-only Ubuntu viewer for a Mac on the same trusted LAN. The Mac uses built-in Screen Sharing; the Ubuntu app discovers it with mDNS and carries VNC through an SSH tunnel. Internet access is deferred to a later WebRTC phase.

## Current state

The viewer source, UI, SSH tunnel worker, and guarded framebuffer rendering are implemented. Core tests pass locally. This Mac has no Qt, CMake, Ninja, or LibVNCClient, so the Ubuntu GUI has not been compiled or run here. No two-device screen session has been verified.

## Build on Ubuntu 24.04

```sh
sudo apt update
sudo apt install cmake ninja-build pkg-config qt6-base-dev libvncserver-dev avahi-utils openssh-client
cmake --preset ui
cmake --build --preset ui
ctest --preset ui
```

For Mac setup and SSH host-key verification, see [Mac to Ubuntu LAN Viewer](docs/MAC_UBUNTU_LAN_VIEWER.md).

## Project guide

- [Architecture](docs/ARCHITECTURE.md)
- [Requirements](docs/REQUIREMENTS.md)
- [Security](docs/SECURITY.md)
- [Testing](docs/TESTING.md)
- [Status](docs/PROJECT_STATUS.md)
- [OpenCode handoff](OPENCODE_HANDOFF.md)

## License

No project license has been selected. LibVNCClient is GPL-2.0-or-later; review obligations before distributing the app.
