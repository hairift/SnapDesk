<div align="center">

<img src="docs/aset/logo.png" width="88" height="88" alt="Logo SnapDesk" />

# SnapDesk

**Meja kerja yang bisa dibuka dari jauh.** Host native untuk Windows, Linux, dan macOS. Penampil cukup peramban, termasuk HP.

<sub>
Bahasa Indonesia ·
<a href="docs/i18n/README.en.md">English</a>
</sub>

<br /><br />

<img src="docs/aset/hero.svg" width="900" alt="Alur SnapDesk dari host ke penampil" />

</div>

<br />

SnapDesk memasang host di komputer yang ingin dikendalikan. Dari perangkat lain pada jaringan yang sama, buka alamat LAN, masukkan kode akses, lalu layar muncul di peramban.

<br />

## Tolak ukur

<div align="center">
<img src="docs/aset/tolok.svg" width="900" alt="Tolak ukur SnapDesk pada mesin pengembang" />
</div>

Angka diukur pada 25 Desember 2026 di Windows, host mengirim JPEG 1920x1080 lewat WebSocket. Rincian ada di [docs/TOLAK_UKUR.md](docs/TOLAK_UKUR.md). Ini hasil mesin ini, bukan klaim juara.

| Ukuran | Nilai terukur |
| --- | ---: |
| Resolusi tangkap | 1920 x 1080 |
| Bingkai diukur | 20 |
| Durasi | 0.852 detik |
| Laju | 23.49 bingkai/detik |
| Ukuran JPEG rata-rata | 83560 byte |

<br />

## Cuplikan bergerak

<div align="center">
<img src="docs/aset/demo.gif" width="720" alt="Animasi panel SnapDesk, halaman masuk, dan penampil" />
</div>

<br />

## Mulai cepat

| Platform | Syarat | Cara |
| :--- | :--- | :--- |
| **Windows** | Windows 10/11 x64, Visual Studio 2022 | `.\windows\bangun.ps1` lalu `keluaran\snapdesk.exe` |
| **Linux** | X11, gcc, libX11, libXtst | lihat [linux/README.md](linux/README.md) |
| **macOS** | macOS 13+, Swift 5.9+ | lihat [macos/README.md](macos/README.md) |

1. Bangun dan jalankan host.
2. Catat alamat LAN dan kode akses di panel, atau dari `snapdesk status`.
3. Di HP atau komputer lain pada jaringan yang sama, buka alamat itu dan masukkan kode.

```text
snapdesk status
snapdesk mulai
snapdesk bangunkan AA:BB:CC:DD:EE:FF
snapdesk bantuan
```

<br />

## Perbandingan

<div align="center">
<img src="docs/aset/banding.svg" width="800" alt="Fitur SnapDesk yang sudah diuji" />
</div>

| | **SnapDesk** | TeamViewer | RustDesk | Chrome Remote Desktop |
| :--- | :---: | :---: | :---: | :---: |
| Penampil peramban | Ya | Berbayar / akun | Sebagian | Ya |
| Tanpa akun vendor | Ya | Tidak | Ya jika self-host | Tidak |
| Kode sumber AGPL-3.0 | Ya | Tidak | Ya | Tidak |
| Host Windows yang diuji di repo ini | Ya | Ya | Ya | Ya |
| Kontrol dari HP | Ya | Ya | Ya | Ya |
| Papan klip dan berkas | Ya | Ya | Ya | Terbatas |
| WebRTC / HEVC 120 fps | Belum | Tidak | Ya | Tidak |
| Tampilan virtual | Belum | Terbatas | Windows | Tidak |

Tabel ini hanya menandai kemampuan yang ada di SnapDesk saat ini. Kolom produk lain mengikuti dokumentasi publik masing-masing, tanpa angka kinerja.

<br />

## Di balik layar

<div align="center">
<img src="docs/aset/arsitektur.svg" width="900" alt="Tumpukan bahasa SnapDesk" />
</div>

- **Inti C**: pengaturan, SHA-1, JSON kecil, QR.
- **Windows C++**: panel Win32, peladen sesi, masukan, papan klip, berkas, Wake-on-LAN. Tangkap layar WIC dan suara WASAPI tetap di C karena COM.
- **macOS Swift**: peladen Network.framework, tangkap layar, masukan.
- **Linux C**: X11 dan XTest.
- **Penampil JavaScript**: masuk, kanvas, sentuh HP, 24 bahasa.
- **Python dan PowerShell**: bangun, uji asap, tolak ukur.

Port bawaan: `7455`.

<br />

## Cuplikan

| Panel host | Halaman masuk | Penampil |
| --- | --- | --- |
| ![Panel SnapDesk](docs/ssan/panel-host.png) | ![Masuk SnapDesk](docs/ssan/masuk.png) | ![Penampil SnapDesk](docs/ssan/penampil-sesi.png) |

<br />

## Batas saat ini

- Host yang diuji penuh di mesin pengembang adalah Windows 10/11 x64.
- Mode LAN memakai HTTP. Pakai hanya di jaringan tepercaya atau VPN.
- Ctrl+Alt+Del tingkat SYSTEM belum ada.
- Tampilan virtual dan buka kunci layar jarak jauh belum ada.

## Keamanan

Baca [SECURITY.md](SECURITY.md). Jangan buka port SnapDesk ke internet publik.

## Lisensi

SnapDesk dirilis di bawah GNU AGPL-3.0. Lihat [LICENSE](LICENSE).

Pustaka QR memakai qrcodegen (MIT). Penulis JPEG Linux/macOS memakai stb (domain publik / MIT). Lihat [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
