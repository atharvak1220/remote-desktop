# Testing

## Local evidence

Session lifecycle tests have passed with Apple Clang 21, C++20, and warnings as errors. The GUI and LibVNCClient build has not run locally because this Mac lacks CMake, Ninja, Qt, and LibVNCClient.

## CI and Ubuntu checks

- Build and run `ctest --preset ui` on Ubuntu 24.04 with Qt 6, LibVNCClient, Avahi, and OpenSSH packages.
- Install the generated `.deb` in a clean Ubuntu 24.04 VM and launch the desktop entry.
- Test service discovery with zero, one, and multiple `_rfb._tcp` services; manually entered hosts must also work.
- Verify a wrong/unknown/changed SSH host key fails closed. Verify SSH key authentication and tunnel setup before the VNC password is sent.
- Test valid and invalid VNC passwords, 1–8 ASCII validation, large framebuffer rejection, disconnect, server close, and SSH tunnel cleanup.
- On a patched Mac and Ubuntu 24.04 device on the same LAN, verify the display appears and remains view-only.

Record commit, OS versions, hardware, dependency versions, exact commands, and outcomes. CI compilation is not a two-device test. Do not claim working Mac-to-Ubuntu display until the real-device check passes.
