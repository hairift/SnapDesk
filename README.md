<div align="center">

<img src="docs/aset/logo.png" width="88" height="88" alt="Logo SnapDesk" />

# SnapDesk

**Meja kerja yang bisa dibuka dari jauh.** Host native untuk Windows. Penampil cukup peramban, termasuk HP.

<sub>
Bahasa Indonesia ·
<a href="docs/i18n/README.en.md">English</a>
</sub>

<br /><br />

<img src="docs/aset/hero.svg" width="900" alt="Alur SnapDesk dari host ke penampil" />

</div>

<br />

SnapDesk memasang host di komputer yang ingin dikendalikan. Dari perangkat lain pada jaringan yang sama, buka alamat LAN, masukkan kode akses, lalu layar muncul di peramban.

Host Windows sudah diuji di mesin pengembang. Host Linux dan macOS ada di repo, tetapi belum diuji di hardware.

<br />

## Mulai cepat untuk paket rilis

Ikuti [docs/MULAI.md](docs/MULAI.md). Ringkasnya: ekstrak zip Windows, buka `snapdesk.exe`, lalu masuk dari peramban dengan kode akses.

Pengembang yang ingin membangun dari sumber memakai [docs/PENGEMBANGAN.md](docs/PENGEMBANGAN.md).

<br />

## Tolak ukur

Angka diukur pada 25 Desember 2026 di mesin `FIRA25`, Windows 10.0.22631, AMD Ryzen 5 3500U, RAM 6 GB, layar 1920x1080. Spek lengkap ada di [docs/MESIN.md](docs/MESIN.md). Ulangi dengan `python skrip/tolak_ukur.py` setelah host hidup.

Pada layar diam, pengukuran terbaru mencatat 0.97 bingkai video/detik karena DXGI menahan bingkai yang tidak berubah. Saat tetikus digerakkan, FASE 2 mencatat JPEG 16.25 fps / 14.07 Mbps dan H.264 15.50 fps / 2.43 Mbps. Rincian ada di [docs/TOLAK_UKUR.md](docs/TOLAK_UKUR.md).

<br />

## Demo

<div align="center">
<img src="docs/aset/demo-gerak.gif" width="960" alt="Demo SnapDesk: mengetik dari penampil, laci papan klip & berkas, ganti layar virtual, dan kendali mouse jarak jauh" />
</div>

<br />

## Perbandingan

| | **SnapDesk** | TeamViewer | RustDesk | Chrome Remote Desktop |
| :--- | :---: | :---: | :---: | :---: |
| Penampil peramban | Ya | Berbayar / akun | Sebagian | Ya |
| Tanpa akun vendor | Ya | Tidak | Ya jika self-host | Tidak |
| Kode sumber AGPL-3.0 | Ya | Tidak | Ya | Tidak |
| Host Windows yang diuji di repo ini | Ya | Ya | Ya | Ya |
| Kontrol dari HP | Ya | Ya | Ya | Ya |
| Papan klip dan berkas | Ya | Ya | Ya | Terbatas |
| H.264 | Ya | Tidak | Ya | Tidak |
| WebRTC LAN | Ya | Tidak | Ya | Tidak |
| Tampilan virtual | Ya | Terbatas | Windows | Tidak |

Kolom produk lain mengikuti dokumentasi publik masing-masing, tanpa angka kinerja.

<br />

## Di balik layar

- **Inti C**: pengaturan, SHA-1 untuk jabat tangan WebSocket, JSON kecil, QR.
- **Windows C++**: panel Win32, peladen sesi, masukan, papan klip, berkas, H.264 Media Foundation, WebRTC LAN.
- **Windows C**: tangkap DXGI/GDI, JPEG WIC, suara WASAPI.
- **macOS Swift**: ada di repo, belum diuji di Mac.
- **Linux C**: X11 dan XTest, Wayland belum ada, belum diuji di Linux.
- **Penampil JavaScript**: masuk, kanvas, sentuh HP, 24 bahasa.

Port bawaan: `7455`.

<br />

## Tampilan

| Panel host | Halaman masuk | Penampil |
| --- | --- | --- |
| ![Panel SnapDesk](docs/ssan/panel-021.png) | ![Masuk SnapDesk](docs/ssan/masuk-021.png) | ![Penampil SnapDesk](docs/ssan/penampil-021.png) |

<br />

## Batas saat ini

- Host yang diuji penuh adalah Windows 10/11 x64.
- Mode LAN memakai HTTP. Pakai hanya di jaringan tepercaya atau VPN.
- Linux masih X11. Wayland belum ada.
- macOS belum diuji di hardware.
- Ctrl+Alt+Del tingkat SYSTEM dan buka kunci layar belum ada.
- Tampilan virtual SnapDesk adalah layar perangkat lunak 1280x720 yang menampilkan meja host. Itu bukan monitor tambahan di Windows.
- WebRTC dipakai di jaringan lokal. Jika sambungan WebRTC gagal, penampil kembali ke WebSocket.

## Keamanan

Baca [SECURITY.md](SECURITY.md). Jangan buka port SnapDesk ke internet publik.

## Lisensi

SnapDesk dirilis di bawah GNU AGPL-3.0. Lihat [LICENSE](LICENSE).

Pustaka QR memakai qrcodegen (MIT). Penulis JPEG Linux/macOS memakai stb (domain publik / MIT). Lihat [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
