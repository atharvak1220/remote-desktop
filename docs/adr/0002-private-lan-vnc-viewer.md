# ADR-0002: Read-only private-LAN viewer MVP

- **Status:** Accepted for the first checkable MVP by project owner
- **Date:** 2026-12-29

## Decision

For the first user-checkable Mac-to-Ubuntu display-only milestone, use the macOS built-in Screen Sharing service as the host and implement a Qt desktop viewer using LibVNCClient. The viewer sends no keyboard or pointer events. It requires the user to enter the Mac’s LAN address and VNC password; it performs no discovery, pairing, internet signaling, or relay.

## Reason

The Mac’s OS already provides screen capture and a VNC-compatible service. Using it avoids writing a custom media transport and makes the first read-only screen path much smaller than building the full WebRTC host. This is a temporary MVP path; the main product architecture still targets libwebrtc and native capture/injection adapters.

## Security and licensing limits

Apple describes third-party VNC access as less secure than Apple Remote Desktop. The compatibility password path must be restricted to a patched Mac, a trusted private LAN, a narrow allowed-user list, and a dedicated password. TCP 5900 must not be exposed to the internet. The viewer itself sends no input events but cannot guarantee a different VNC client is read-only. `libvncclient` is GPL-2.0-or-later, so distribution requires license review and compliance. No claim of end-to-end encryption is made for this MVP.

## Acceptance evidence

1. Ubuntu 24.04 CI compiles the viewer and runs core tests.
2. On a patched Mac and Ubuntu desktop on the same LAN, the viewer authenticates and displays the Mac framebuffer.
3. The viewer sends no keyboard/pointer events, does not persist the password, and disconnects cleanly.
4. The test records OS versions and network conditions; no internet or production security claim is inferred.
