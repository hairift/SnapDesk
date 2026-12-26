<div align="center">

<img src="docs/aset/logo.png" width="84" height="84" alt="">

# SnapDesk

Kendalikan PC Windows dari peramban HP atau laptop di jaringan yang sama.

**[Unduh untuk Windows x64](https://github.com/hairift/SnapDesk/releases/latest/download/SnapDesk-windows-x64.zip)** · [Panduan](docs/MULAI.md) · [Galeri](docs/GALERI.md) · [Perbandingan](#perbandingan) · [English](docs/i18n/README.en.md)

[![CI](https://github.com/hairift/SnapDesk/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/hairift/SnapDesk/actions/workflows/ci.yml)
[![Rilis](https://img.shields.io/github/v/release/hairift/SnapDesk?color=00675f&label=rilis)](https://github.com/hairift/SnapDesk/releases/latest)
[![Lisensi AGPL-3.0](https://img.shields.io/badge/lisensi-AGPL--3.0-00675f)](LICENSE)

<img src="docs/aset/masuk.gif" width="960" alt="Masukkan kode dari panel untuk membuka presentasi contoh di penampil SnapDesk">

<sub>Demo antarmuka dengan data simulasi. Lihat juga [kontrol sesi](docs/aset/kontrol.gif) dan [pergantian slide](docs/aset/presentasi.gif).</sub>

</div>

## Sambungan pertama

1. Ekstrak [paket portable](https://github.com/hairift/SnapDesk/releases/latest) dan jalankan `snapdesk.exe`. Biarkan folder `web` di samping program.
2. Sambungkan HP ke jaringan privat yang sama. Pindai QR di panel Windows atau ketik alamat LAN yang tertera.
3. Masukkan kode delapan karakter dan pilih **Buka meja**. Kode di panel berganti setiap 60 detik. **Ganti kode** memperbaruinya seketika tanpa memutus sesi aktif.

> [!IMPORTANT]
> Gunakan LAN tepercaya atau VPN. HTTP bawaan tidak mengenkripsi lalu lintas. Jangan teruskan port 7455 ke internet. Untuk menghentikan host, pilih **Keluar**. Tombol × hanya menyembunyikan panel ke baki Windows.

Ingin mencoba di satu PC? Jalankan `.\snapdesk.exe lokal` dari PowerShell dan pilih **Buka penampil**. Mode ini hanya menerima koneksi melalui `127.0.0.1` dan membuat kode serta token sementara.

## Saat terhubung

| Panel Windows | Penampil di HP |
| --- | --- |
| ![Panel dengan QR dan kode contoh](docs/ssan/panel.png) | ![Penampil dengan tombol klik, seret dan ketik](docs/ssan/penampil-hp.png) |

- **Presentasi** — pilih layar, gunakan mode Teks untuk membaca dokumen, atau pindah ke Gerak untuk konten bergerak.
- **Kendali sentuh** — gunakan tombol klik kanan, seret, dan ketik dari HP. Di komputer, klik kanvas untuk kembali mengendalikan host setelah memakai bilah alat.
- **Pertukaran data** — kirim teks melalui papan klip dan pindahkan berkas ke Downloads atau Desktop. Batas unggahan Windows 40 MiB.
- **Pemantauan sesi** — periksa resolusi, laju bingkai, laju data, dan waktu bolak-balik ping di bilah atas.

[Semua tangkapan layar dan GIF](docs/GALERI.md) · [Pemecahan masalah](docs/MULAI.md#jika-sambungan-gagal)

## Perbandingan

| Proyek | Cara menghubungkan perangkat | Kapan dipilih |
| --- | --- | --- |
| **SnapDesk** | Panel portable Windows, QR atau alamat LAN, lalu kode akses | Anda ingin memakai peramban HP tanpa akun layanan atau server perantara di LAN. |
| [TailRemote](https://github.com/LewisOrton/tailremote) | Tailscale, LAN atau VPN dengan penampil web dan aplikasi native | Anda membutuhkan paket host lintas platform, termasuk Linux Wayland. |
| [RustDesk](https://github.com/rustdesk/rustdesk) | Server penghubung dan relay publik atau yang dikelola sendiri | Anda ingin mengelola infrastruktur koneksi perangkat sendiri. |
| [Chrome Remote Desktop](https://support.google.com/chrome/answer/1649523?hl=en) | Pasang komponen host melalui portal Google, lalu gunakan akses jarak jauh atau kode bantuan | Anda sudah menggunakan layanan Google untuk mengakses komputer dari luar jaringan. |

Tautan di tabel mengarah ke dokumentasi tiap proyek. Perbandingan ini mencakup alur penggunaan. Kami belum menguji kecepatan antarproduk pada kondisi yang sama.

### JPEG dan H.264 pada host yang sama

![Perbandingan laju data JPEG dan H.264](docs/aset/tolok.svg)

Dalam pengukuran terdahulu, H.264 memakai sekitar **83% lebih sedikit data video** dibanding JPEG saat tetikus bergerak, dengan selisih 0,75 bingkai/detik. Angka itu berasal dari satu mesin dan tidak mengukur kualitas gambar atau latensi ujung ke ujung.

[Metode dan batas pengukuran](docs/TOLAK_UKUR.md) · [Data JSON](docs/tolak-ukur-fase2.json) · [Spesifikasi mesin](docs/MESIN.md)

## Arsitektur

![Alur video, masukan dan berkas antara host C/C++ dengan penampil](docs/aset/arsitektur.svg)

Host Windows memakai **C** untuk tangkapan DXGI/GDI, JPEG dan audio WASAPI. **C++** menangani panel Win32, sesi, masukan, transfer berkas dan H.264 Media Foundation. Peramban memuat HTML, CSS, dan JavaScript dari host, dengan pilihan 24 bahasa.

| Platform | Status |
| --- | --- |
| [Windows x64](windows/README.md) | Paket rilis utama. Login, video lokal dan rotasi kode diuji di Windows. |
| [Linux X11](linux/README.md) | Build di CI. Wayland belum didukung. |
| [macOS](macos/README.md) | Build Swift di CI. Belum diuji langsung di Mac. |

Layar virtual 1280 × 720 menampilkan salinan desktop. Fitur ini tidak menambah monitor ke Windows. Layar terkunci dan Ctrl+Alt+Del tingkat sistem belum didukung.

## Pengembangan dan lisensi

[Panduan build](docs/PENGEMBANGAN.md) · [Keamanan](SECURITY.md) · [Catatan rilis](CHANGELOG.md) · [Lisensi AGPL-3.0](LICENSE) · [Pustaka pihak ketiga](THIRD_PARTY_LICENSES.md)

Dikelola oleh [hairift](https://github.com/hairift). SnapDesk dikembangkan dengan [TailRemote karya LewisOrton](https://github.com/LewisOrton/tailremote) sebagai proyek acuan.
