# Security Requirements

## LAN viewer

- Read-only: never send pointer, keyboard, clipboard, or file-transfer events.
- Carry all VNC traffic through an OpenSSH local forward. Use existing SSH key authentication and strict `known_hosts` verification. Never set `StrictHostKeyChecking=no`, accept a changed key automatically, or fall back to a direct VNC socket.
- Keep the SSH listener scoped to the user-selected Mac and the local forwarding socket scoped to `127.0.0.1`.
- Require the Mac’s dedicated VNC compatibility password; do not save it to disk or logs. Clear the password field after starting a session.
- Validate framebuffer dimensions and allocation size before allocating. Bound waits and stop both the VNC worker and SSH process on disconnect.
- Treat mDNS as discovery only. It does not authenticate the Mac.
- Keep macOS updated. Apple documented a Screen Sharing authentication flaw fixed in macOS 26.6.1 ([Apple advisory](https://support.apple.com/en-us/148170)).

## Deferred internet access

Do not expose the LAN viewer’s SSH/VNC port to the internet. Any later internet-facing WebRTC implementation requires a separate identity/pairing and signaling review before that code is added.

## Dependency and license note

LibVNCClient is GPL-2.0-or-later. Keep distribution and license obligations under review before publishing binaries. Do not bundle credentials, private keys, or user content.
