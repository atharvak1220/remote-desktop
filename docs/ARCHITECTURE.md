# Architecture

**First target:** an Ubuntu read-only viewer for a Mac on the same trusted LAN. Internet connections are a later WebRTC phase.

## LAN path

- The Mac uses macOS Screen Sharing on TCP 5900 and Remote Login (OpenSSH).
- Ubuntu discovers Screen Sharing via Bonjour/mDNS service `_rfb._tcp`; users can enter the Mac hostname/address if discovery fails.
- The viewer creates an SSH local forward to `127.0.0.1:5900` on the Mac, then connects LibVNCClient to the local end. OpenSSH verifies the Mac against `known_hosts`; unknown or changed keys fail closed. VNC screen traffic and its password challenge travel inside the SSH encryption.
- The viewer sends no pointer, keyboard, clipboard, or file-transfer messages.
- Ubuntu’s window renders frames from the selected Mac. Session and connection work run outside the UI thread.

## Boundaries

The Mac’s Screen Sharing and Remote Login settings are prerequisites; this repo does not install a Mac host agent. Host SSH authentication uses the user’s existing OpenSSH key/agent and `known_hosts`. Screen Sharing also requires its dedicated VNC compatibility password (1–8 ASCII characters). Keep that service on a patched Mac and the trusted LAN. Apple lists TCP 5900 for Screen Sharing and fixed an authentication issue in macOS 26.6.1 ([Apple security advisory](https://support.apple.com/en-us/148170)).

The Ubuntu viewer validates framebuffer dimensions before allocating memory. Discovery results are hints; SSH host-key verification is the identity check. Do not disable strict host-key checking or use `sshpass`.

## Later internet phase

Do not expose SSH or VNC to the public internet. Internet access needs a separately reviewed WebRTC transport, identity/pairing flow, signaling, and relay plan. It is not a setting on this LAN viewer.

## Current implementation

Core state machine and tests, Qt viewer UI, SSH tunnel worker, and LibVNCClient frame rendering are present in source. The Ubuntu UI build has not yet been verified on this Mac because Qt, CMake, Ninja, and LibVNCClient are unavailable here.
