# macOS to Ubuntu LAN Viewer (Read-Only)

This first viewer uses macOS Screen Sharing as the host and a Qt + LibVNCClient desktop application as the Ubuntu viewer. The viewer does not send mouse or keyboard input. It connects only to the address and port the user enters; it performs no discovery and no internet relay.

## Mac host setup

1. Update macOS fully before enabling Screen Sharing. Apple documented an authentication issue in Screen Sharing and fixed it in the macOS security releases; keep the host patched ([Apple security content for macOS Tahoe 26.6.1](https://support.apple.com/en-ph/148170)).
2. On the Mac, open **System Settings → General → Sharing** and enable **Screen Sharing**. Restrict allowed users to the specific Mac account that should be allowed to connect.
3. In Screen Sharing settings, enable the compatibility option for VNC viewers and set a dedicated VNC password of 1–8 ASCII characters (the legacy VNC password mechanism has a short limit). This is the legacy interoperability path for non-Apple viewers. Apple warns that non-Apple VNC access is less secure ([Apple Remote Desktop guide](https://support.apple.com/id-id/guide/remote-desktop/apde0dd523e/mac)). Use only on a trusted private LAN, never forward port 5900 to the internet, and turn Screen Sharing off when it is not needed.
4. Find the Mac’s local Wi-Fi IP address in **System Settings → Wi-Fi → Details**. The app defaults to TCP port 5900.

The app is read-only: its source does not send pointer or keyboard events. The Mac’s compatibility setting may allow other VNC clients to control the screen, so keep the allowed-user list narrow and use a unique password.

## Ubuntu 24.04 build and run

Install build dependencies:

```sh
sudo apt update
sudo apt install --yes build-essential cmake ninja-build pkg-config qt6-base-dev libvncserver-dev
```

Build and test:

```sh
cmake --preset macos-debug
cmake --build --preset macos-debug
ctest --preset macos-debug
```

Build an installable Ubuntu package and install it:

```sh
cmake --build --preset macos-debug --target package
sudo apt install ./build/macos-debug/remote-desktop-viewer-0.1.0-Linux.deb
```

Then launch **Remote Desktop Viewer** from the application menu, or run:

```sh
remote_desktop_viewer
```

Enter the Mac’s local IP, port `5900`, and the dedicated VNC password. The viewer clears the password field after starting the connection and does not save credentials.

## Limits

- This is a same-LAN, read-only viewing MVP. It does not implement pairing, device discovery, keyboard/mouse control, reconnect, or internet relay.
- The VNC compatibility path does not meet the product’s intended WebRTC end-to-end security design. Do not use it on untrusted networks or expose it publicly.
- `libvncclient` is distributed under GPL-2.0-or-later; review licensing before distributing the application. The repository has not selected a project-wide license.
- Ubuntu builds and connection behavior need verification on a real Ubuntu desktop. macOS host connection behavior also needs a two-device run; CI cannot prove screen capture or a LAN session.
