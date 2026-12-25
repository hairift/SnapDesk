<div align="center">

<img src="../aset/logo.png" width="88" height="88" alt="SnapDesk logo" />

# SnapDesk

**A desk you can open from far away.** Native Windows host. The viewer is a browser, including phones.

</div>

SnapDesk runs a host on the computer you want to control. From another device on the same network, open the LAN address, enter the access code, and the screen appears in the browser.

The Windows host has been tested on the developer machine. Linux and macOS hosts are in the repo, but they have not been tested on real hardware.

## Quick start for a release package

Follow [docs/MULAI.md](../MULAI.md). In short: extract the Windows zip, open `snapdesk.exe`, then sign in from a browser with the access code.

Developers who want to build from source should use [docs/PENGEMBANGAN.md](../PENGEMBANGAN.md).

## Demo

<div align="center">
<img src="../aset/demo-gerak.gif" width="960" alt="SnapDesk demo: remote typing, clipboard and file drawers, virtual display switch, and mouse control from the browser viewer" />
</div>

## Benchmarks

Numbers were measured on 25 December 2026 on `FIRA25`, Windows 10.0.22631, AMD Ryzen 5 3500U, 6 GB RAM, 1920x1080 display. Full specs are in [docs/MESIN.md](../MESIN.md). Repeat with `python skrip/tolak_ukur.py` after the host is running.

The older JPEG figure of 23.49 frames/second came from a measurement before DXGI started holding unchanged frames. Current numbers are in [docs/TOLAK_UKUR.md](../TOLAK_UKUR.md) and [docs/tolak-ukur.json](../tolak-ukur.json).

## Current limits

- The fully tested host is Windows 10/11 x64.
- LAN mode uses HTTP. Use it only on a trusted network or VPN.
- Linux is still X11. Wayland is not implemented.
- macOS has not been tested on hardware.
- SYSTEM-level Ctrl+Alt+Del and remote unlock are not present.
- The virtual display is a software 1280x720 view of the host desk. It is not an extra Windows monitor.
- WebRTC is used on the local network. If WebRTC fails, the viewer falls back to WebSocket.

## Security

Read [SECURITY.md](../../SECURITY.md). Do not expose the SnapDesk port to the public internet.

## License

SnapDesk is released under GNU AGPL-3.0. See [LICENSE](../../LICENSE).
