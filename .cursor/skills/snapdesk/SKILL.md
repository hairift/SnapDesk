---
name: snapdesk
description: Pasang, nyalakan, dan periksa host SnapDesk lewat CLI. Pakai saat pengguna minta remote desktop SnapDesk, kode akses, atau snapdesk status.
disable-model-invocation: true
---

# SnapDesk

Host remote desktop untuk komputer yang pengguna izinkan. Penampil cukup peramban.

## Langkah

1. Bangun dengan `.\windows\bangun.ps1` jika `keluaran\snapdesk.exe` belum ada.
2. Jalankan `snapdesk.exe` atau `snapdesk mulai`.
3. Baca `snapdesk status`. Jangan menampilkan kode akses di isu publik.
4. Minta pengguna membuka URL LAN di perangkat lain pada jaringan yang sama.
5. Jika gagal, periksa port 7455, firewall Windows, dan apakah host masih hidup.

Jangan membuka port ke internet publik. Jangan memakai SnapDesk pada mesin tanpa izin pemilik.
