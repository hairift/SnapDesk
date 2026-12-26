# SnapDesk

Control a Windows desktop from a browser on your phone or laptop over a trusted local network.

[Windows x64 ZIP](https://github.com/hairift/SnapDesk/releases/latest/download/SnapDesk-windows-x64.zip) · [Release notes](https://github.com/hairift/SnapDesk/releases/latest) · [Gallery](../GALERI.md) · [Bahasa Indonesia](../../README.md)

![Browser sign-in with sample data](../aset/masuk.gif)

## Connect

1. Extract the ZIP and run `snapdesk.exe` with its `web` folder alongside it.
2. On the same private network, scan the QR code or open the displayed LAN address.
3. Enter the eight-character code. The panel refreshes it every minute. **Ganti kode** rotates it immediately while keeping active sessions connected.

Choose **Keluar** to shut down. Closing the window sends the panel to the system tray. For a loopback-only session with temporary credentials, run `.\snapdesk.exe lokal`.

**Keep port 7455 off the public internet.** Default HTTP traffic is unencrypted. Use a trusted LAN or VPN.

## Viewer

Switch monitors, adjust picture quality, use touch controls and transfer files or clipboard text. The demonstration uses a simulated host and sample slides.

![Viewer demo](../aset/presentasi.gif)

Windows is the primary release target. Linux X11 and macOS builds run in CI, with hardware testing still pending. The virtual display mirrors the desktop at 1280 × 720.

[Comparison](../../README.md#perbandingan) · [Historical benchmark data](../tolak-ukur-fase2.json) · [Build instructions](../PENGEMBANGAN.md) · [AGPL-3.0](../../LICENSE)

Maintained by [hairift](https://github.com/hairift). Project reference and inspiration from [TailRemote by LewisOrton](https://github.com/LewisOrton/tailremote).
