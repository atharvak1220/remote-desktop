# Testing

## Current evidence

The pure C++ session lifecycle core has standalone tests. They were compiled with Apple Clang using C++20 and `-Wall -Wextra -Wpedantic -Werror`; the tests passed. This does not verify Qt, macOS capture, WebRTC, Ubuntu, or a network session.

## First milestone checks

1. Clean configure/build/test on macOS and Ubuntu with pinned toolchains.
2. On the Mac, test permission grant, denial, and revocation. Capture must not start before approval.
3. Connect a real Ubuntu 24.04 viewer and Mac host on the same LAN; verify the display appears inside the viewer window.
4. Confirm no input is sent; disconnect from each side and verify capture stops and resources close.
5. Test wrong/expired pairing, signaling interruption, malformed descriptions/candidates, and duplicate attempts.
6. Record OS versions, hardware, dependency revisions, commit, commands, route, result, and limitations.

## Claims policy

CI core passes are not app builds. A source file or successful compile is not an end-to-end connection. Report each platform and host/viewer direction as untested until a real GUI session has passed. Do not claim frame rate or latency without measurement.
