# Pengembangan SnapDesk

Panduan ini untuk membangun dari sumber. Pengguna paket rilis memakai [MULAI.md](MULAI.md).

## Windows

Pasang Visual Studio atau Build Tools dengan Desktop development with C++ dan Windows SDK. Skrip mencari toolset x64 melalui vswhere.

```text
windows\bangun.cmd
keluaran\snapdesk.exe
keluaran\uji_inti.exe
keluaran\uji_jsonmini.exe
```

Uji asap setelah host biasa hidup pada port bawaan. Skrip membaca konfigurasi host dari AppData sehingga tidak cocok untuk mode sementara.

```text
python uji\uji_asap.py
python skrip\tolak_ukur.py
```

Paket portable:

```text
windows\paket.cmd
```

## Susunan sumber

- `src/inti` pengaturan dan log
- `src/jaringan` SHA-1, JSON kecil, QR
- `src/media` tangkap layar dan suara
- `src/platform/windows` implementasi Win32
- `web/` penampil
- `linux/` dan `macos/` host untuk sistem itu
- `.github/workflows/ci.yml` bangun CI

Nama variabel memakai bahasa Indonesia. Nama API sistem tetap seperti aslinya.

## Linux

```sh
sudo apt install build-essential libx11-dev libxtst-dev
cc -O2 -o snapdesk linux/utama_linux.c src/inti/util.c src/jaringan/sandi.c \
  src/jaringan/jsonmini.c src/jaringan/qr.c pihak_ketiga/qrcodegen/qrcodegen.c \
  linux/tangkap_x11.c linux/masukan_x11.c linux/peladen_posix.c -lX11 -lXtst -lm
cc -O1 -g -fsanitize=address,undefined -o uji_inti uji/uji_inti.c src/inti/util.c src/jaringan/sandi.c src/jaringan/jsonmini.c
```

Host Linux belum diuji di hardware. Wayland belum ada.

## macOS

```sh
cd macos
swift build -c release
```

Host macOS belum diuji di Mac.

## Media dokumentasi

Dari akar repo, di lingkungan Python terpisah, jalankan

```text
python -m pip install "playwright>=1.48" Pillow
python -m playwright install chromium
python skrip/siapkan_aset.py
python skrip/rekam_demo.py
```

Skrip pertama membuat ikon dari SVG. Skrip kedua menjalankan halaman di Chromium tanpa jendela dan mengirim slide JPEG melalui WebSocket simulasi. Skrip hanya mengganti media web di `docs/ssan` dan `docs/aset`. Panel Win32 direkam terpisah dengan data contoh. Hindari menerbitkan kode aktif atau tampilan desktop pribadi.

## Rilis Windows

1. Perbarui `SNAPDESK_VERSI` di `src/inti/snapdesk.h`, catatan perubahan, dan panduan fitur terkait.
2. Bangun ulang ikon bila perlu, jalankan build dan kedua pengujian C, lalu uji login serta rotasi kode di mode lokal.
3. Jalankan `windows\paket.cmd`. Periksa isi ZIP dan SHA-256 sebelum menerbitkan.
4. Tunggu CI Windows, Linux dan macOS lulus pada commit rilis. Buat tag versi dan unggah ZIP serta checksum bersama catatan rilis.
