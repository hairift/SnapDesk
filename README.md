<div align="center">

<img src="docs/aset/logo.png" width="96" height="96" alt="Logo SnapDesk" />

# SnapDesk

Meja kerja yang bisa dibuka dari jauh. Host native Windows, penampil di peramban, termasuk HP.

<img src="docs/aset/maskot.png" width="180" height="180" alt="Maskot Meja, monitor SnapDesk di atas bangku kayu" />

<sub>Versi 0.1.0 · AGPL-3.0 · Bahasa Indonesia sebagai bahasa utama dokumentasi</sub>

</div>

SnapDesk memasang host kecil di komputer yang ingin dikendalikan. Dari HP, tablet, atau komputer lain, buka alamat LAN, masukkan kode akses, lalu layar muncul di peramban. Tidak perlu aplikasi penampil terpisah.

Proyek ini ditulis mandiri. Fitur mengikuti kebutuhan remote desktop yang umum (lihat layar, kirim masukan, papan klip, berkas, bangun mesin), dengan kode, protokol, dan tampilan SnapDesk sendiri.

## Cuplikan

| Panel host | Halaman masuk | Penampil |
| --- | --- | --- |
| ![Panel SnapDesk](docs/ssan/panel-host.png) | ![Masuk SnapDesk](docs/ssan/masuk.png) | ![Penampil SnapDesk](docs/ssan/penampil-sesi.png) |

Video uji lokal: [docs/ssan/demo-lokal.mp4](docs/ssan/demo-lokal.mp4)

## Mulai cepat

1. Pasang Visual Studio 2022 dengan toolset C++.
2. Bangun host:

```powershell
.\windows\bangun.ps1
```

3. Jalankan `keluaran\snapdesk.exe`.
4. Catat alamat LAN dan kode akses di panel.
5. Di perangkat lain pada jaringan yang sama, buka alamat itu, masukkan kode, lalu kendalikan meja.

CLI:

```text
snapdesk status
snapdesk mulai
snapdesk bangunkan AA:BB:CC:DD:EE:FF
snapdesk bantuan
```

## Fitur yang sudah jalan di Windows

- Host native C, panel Win32, ikon baki
- Penampil peramban untuk desktop dan HP
- Kode akses, cookie sesi, batas percobaan masuk
- Tangkap layar GDI, kirim JPEG lewat WebSocket
- Tetikus, papan ketik, roda, teks Unicode
- Papan klip dua arah
- Unggah dan unduh berkas ke Downloads atau Desktop
- Suara loopback WASAPI
- Beberapa layar
- Mode Tajam dan Hemat
- QR untuk alamat LAN
- Wake-on-LAN
- 24 bahasa di penampil
- CLI untuk agen dan manusia

## Yang masih terbatas

- Host yang diuji penuh di mesin ini adalah Windows 10/11 x64.
- Sumber Linux dan macOS ada di `linux/` dan `macos/`, mengikuti protokol yang sama, dan perlu dibangun di sistem masing-masing.
- Mode LAN memakai HTTP. Pakai hanya di jaringan tepercaya atau di dalam VPN.
- Ctrl+Alt+Del tingkat SYSTEM belum ada. Tombol Pengelola tugas mengirim Ctrl+Shift+Esc.
- Tampilan virtual dan buka kunci layar jarak jauh belum diimplementasikan.

## Arsitektur

```text
HP / laptop  --HTTP+WS-->  snapdesk.exe
                              |-- tangkap layar
                              |-- suntik masukan
                              |-- papan klip dan berkas
                              +-- panel + QR
```

Port bawaan: `7455`.

## Keamanan

Baca [SECURITY.md](SECURITY.md). Jangan buka port SnapDesk ke internet publik.

## Lisensi

SnapDesk dirilis di bawah GNU AGPL-3.0. Lihat [LICENSE](LICENSE).

Pustaka QR memakai qrcodegen karya Project Nayuki (MIT). Lihat [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

## Pengembang

Lihat [docs/PENGEMBANGAN.md](docs/PENGEMBANGAN.md) dan [docs/TOLAK_UKUR.md](docs/TOLAK_UKUR.md).
