# Platform Compatibility

**Status:** Proposed support targets. Nothing in this matrix is yet implemented or validated.

## Capability matrix

| Platform/session | Capture proposal | Input proposal | V1 status / evidence |
|---|---|---|---|
| macOS 14+ Apple Silicon | ScreenCaptureKit; system permission | Documented Accessibility-approved event injection | Target only; no spike or test |
| macOS 14+ Intel | Same API subject to OS/hardware behavior | Same; permission required | Target only; no Intel test hardware identified |
| Linux x86_64 X11 | X11 capture path; exact library/API to select | XTest or another documented user-session API | Candidate only; no implementation/test |
| Linux x86_64 GNOME Wayland | XDG ScreenCast portal + PipeWire | XDG RemoteDesktop portal/libei where compositor supports it | Candidate only; version/capability spike required |
| Linux x86_64 KDE Plasma Wayland | XDG ScreenCast portal + PipeWire | XDG RemoteDesktop portal/libei where compositor supports it | Candidate only; version/capability spike required |
| Other Wayland compositors | Portal capability probe | Portal/EIS capability probe | Not promised; evaluate individually |
| Linux ARM64 | Same architectural path, dependencies vary | Same | Evaluation only; no target hardware |

The XDG RemoteDesktop portal describes user-mediated device selection and remote input methods, and ScreenCast uses a portal-provided PipeWire stream; capability and behavior depend on the installed portal/compositor ([RemoteDesktop portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.RemoteDesktop.html), [PipeWire portal access control](https://docs.pipewire.org/devel/page_portal.html)). The app must report missing capabilities and never bypass OS permission systems.

Apple documents ScreenCaptureKit as the screen-streaming API and requires permission to capture screen content ([ScreenCaptureKit](https://developer.apple.com/documentation/screencapturekit)). Minimum OS and input-injection support remain to be validated on the selected baseline.

## Runtime capability reporting

At startup and before hosting, probe capture, input, permissions, codec/encoder, and network capabilities. Keep capability status distinct from OS name. Show users a specific reason when a capability is denied or unavailable. Do not infer that support on one compositor or distribution means support on another.

## Validation required before compatibility claims

- macOS arm64 and Intel on the approved minimum and current macOS releases, including permission grant, denial, revocation, sleep/wake, display change, and app restart.
- Ubuntu LTS and another approved distribution with X11 and GNOME Wayland.
- KDE Plasma Wayland on an explicitly recorded version.
- Real interactive sessions for capture/input; headless CI alone cannot validate portal consent, display mapping, or hardware encoding.
- Record OS, compositor, portal/PipeWire versions, CPU/GPU, permission state, exact test build, and evidence for every claim.
