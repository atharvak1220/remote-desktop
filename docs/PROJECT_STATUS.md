# Project Status

**Branch:** `main`
**Target:** read-only Ubuntu viewer to a Mac over trusted LAN; no internet path.

## Implemented in source

- C++ session lifecycle core and unit tests.
- Qt Widgets viewer with Mac service discovery, manual hostname entry, SSH username and VNC password fields, display surface, and disconnect action.
- OpenSSH local tunnel using BatchMode and default strict host-key verification.
- LibVNCClient receive/render path with framebuffer dimension and pixel-count caps. No input events are sent.
- Ubuntu CMake preset, dependency install command, desktop entry, Debian package setup, and CI build/artifact job.

## Evidence and limits

- Session-state tests pass with Apple Clang 21 and C++20 warnings as errors.
- The current local Mac is macOS 26.7.4. Its loopback TCP 5900 returned an RFB banner and Bonjour advertised `_rfb._tcp`; loopback TCP 22 refused connections, so Remote Login is off. CMake, Ninja, Qt, LibVNCClient, and Avahi tools are not installed here.
- GitHub run 52562218351 exposed a missing viewer header include in `main.cpp`; both viewer source includes now reference the sibling header. Run 52565734160 then found `local_address.data()` was const when passed to LibVNCClient; it is now mutable. The updated code has not yet been compiled. No Debian artifact exists until CI succeeds.
- No real Mac-to-Ubuntu session has been tested.

## Next checks

1. Confirm the Ubuntu CI build and package artifact.
2. Install on Ubuntu 24.04 and verify Avahi finds the Mac.
3. Verify SSH refuses unknown/changed host keys, and accepts a previously verified key.
4. Test VNC password rejection/acceptance, display rendering, disconnect, Mac sleep/network loss, and that no input is sent.
5. Record machine details and actual outcomes in `docs/TESTING.md`.

The app is LAN-only. Do not expose SSH/VNC to the internet; internet access is a later WebRTC phase.
