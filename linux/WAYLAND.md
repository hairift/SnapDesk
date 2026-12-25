# Jalur Wayland SnapDesk

Host Linux sekarang hanya X11. `XGetImage` dan XTest tidak melihat jendela Wayland murni, dan tidak boleh diklaim selesai.

## Batas sekarang

- Tangkap layar: X11
- Masukan: XTest
- Wayland penuh: belum ada
- Diuji di hardware Linux: belum, pada mesin pengembang Windows ini

## Rencana

1. Deteksi `XDG_SESSION_TYPE`. Jika `wayland`, jangan diam-diam memakai X11.
2. Tangkap lewat xdg-desktop-portal ScreenCast, lalu PipeWire.
3. Masukan lewat portal RemoteDesktop, atau libei jika portal mengizinkan.
4. Jika portal ditolak pengguna, tampilkan pesan yang jelas dan berhenti.
5. Tetap sediakan jalur X11 untuk sesi Xorg.

Tidak ada jalan pintas membaca framebuffer compositor tanpa izin pengguna.
