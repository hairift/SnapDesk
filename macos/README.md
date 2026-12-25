# Host macOS SnapDesk

Host macOS ditulis dalam Swift. Butuh macOS 13+ dan izin Screen Recording serta Accessibility.

Belum diuji di hardware Mac. Semua klaim macOS pada rilis ini berstatus belum diuji.

```sh
cd macos
swift build -c release
.build/release/snapdesk
```

Jalankan dari akar repo agar folder `web/` ketemu, atau salin `web/` ke samping biner.
