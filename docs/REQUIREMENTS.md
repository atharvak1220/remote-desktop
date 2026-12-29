# Requirements

## First milestone: read-only Mac to Ubuntu LAN viewer

- **M1** Ubuntu discovers a Mac Screen Sharing service on the same LAN and also allows manual hostname/address entry.
- **M2** The viewer connects to the Mac through an OpenSSH local tunnel. It requires the user's SSH key and a previously verified `known_hosts` entry; unknown or changed host keys fail closed.
- **M3** The viewer authenticates to the Mac's built-in Screen Sharing service with a dedicated VNC compatibility password and shows one display in its window.
- **M4** The app sends no keyboard, pointer, clipboard, or file-transfer events.
- **M5** Disconnect closes the VNC client and SSH tunnel; connection failures return useful errors and release resources.
- **M6** Framebuffer dimensions and memory allocation are bounded before rendering.
- **M7** Ubuntu 24.04 build and package commands are reproducible and recorded.
- **M8** A Mac-to-Ubuntu session is claimed only after a real-device test passes.

## Later scope

Internet access is a separate WebRTC phase with its own authenticated pairing/signaling design and relay plan. Do not expose SSH or VNC to the public internet. Remote input, Linux hosting, reverse direction, audio, clipboard, and file transfer remain deferred.

## Constraints

- No host-key bypass or direct VNC fallback around SSH.
- Keep the Mac patched and the VNC service limited to the trusted LAN.
- Do not log passwords, SSH output containing sensitive paths, or screen content.
- LibVNCClient is GPL-2.0-or-later; review license obligations before distributing binaries.
- Do not claim compatibility until the relevant platform has been tested.
