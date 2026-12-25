# Pengembangan SnapDesk

Panduan ini untuk membangun dari sumber. Pengguna paket rilis memakai [MULAI.md](MULAI.md).

## Windows

Butuh Visual Studio 2022, toolset x64.

```text
windows\bangun.cmd
keluaran\snapdesk.exe
keluaran\uji_inti.exe
```

Uji asap, setelah host hidup:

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

## Topik repo

Pakai hanya topik yang sesuai isi repo, misalnya `remote-desktop` dan `agpl-3.0`. Jangan pasang topik `webrtc` sebelum WebRTC benar-benar ada.
