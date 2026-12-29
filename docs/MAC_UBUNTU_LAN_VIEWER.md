# Mac to Ubuntu LAN Viewer

## Mac setup

1. Install current macOS security updates.
2. In **System Settings → General → Sharing**, enable **Screen Sharing** and **Remote Login** for the account you will use.
3. In Screen Sharing settings, enable the VNC compatibility password and set a dedicated 1–8 character ASCII password.
4. Add the Ubuntu user’s SSH public key to the Mac account’s `~/.ssh/authorized_keys` and verify SSH key login.
5. From Ubuntu, verify the SSH host key in a terminal over the trusted LAN before the app connects:

   ```sh
   ssh your-mac-user@your-mac.local
   ```

   Check the displayed host-key fingerprint through a trusted channel before accepting it. Exit after login. The app uses `BatchMode=yes` and will not ask to trust an unknown key.

## Ubuntu build

On Ubuntu 24.04:

```sh
sudo apt update
sudo apt install cmake ninja-build pkg-config qt6-base-dev libvncserver-dev avahi-daemon avahi-utils openssh-client
cmake --preset ui
cmake --build --preset ui
ctest --preset ui
```

Launch `build/ui/remote-desktop-viewer`.

## Install the CI package

The Ubuntu 24.04 package was built by [GitHub Actions run #6](https://github.com/atharvak1220/remote-desktop/actions/runs/52566123991). Download the `ubuntu-24.04-viewer` artifact and extract its ZIP. Then install and launch it:

```sh
sudo apt install ./remote-desktop-viewer-0.1.0-Linux.deb
remote-desktop-viewer
```

## Use

Select **Find Macs**, choose the Mac advertisement, enter the macOS SSH account and VNC password, then connect. The window is view-only. If discovery fails, type the Mac hostname or LAN address. mDNS discovery and TCP 5900 must be allowed on the local network.

The screen connection is tunneled through SSH. The Mac needs Screen Sharing and Remote Login enabled, and Ubuntu needs a verified host key plus a working SSH key or agent. The app does not support internet connections.
