# Pengembangan SnapDesk

## Windows

Butuh Visual Studio 2022 Community atau Build Tools, toolset x64.

```powershell
.\windows\bangun.ps1
.\keluaran\snapdesk.exe
```

Uji asap, setelah host hidup:

```powershell
python .\uji\uji_asap.py
```

## Susunan sumber

- `src/inti` pengaturan dan log
- `src/jaringan` SHA-1, JSON kecil, QR, peladen
- `src/media` tangkap layar dan suara
- `src/masukan` suntik tetikus dan papan ketik
- `src/platform/windows` implementasi Win32 dalam C++, kecuali tangkap layar dan suara yang tetap C
- `web/` penampil
- `linux/` dan `macos/` host untuk sistem itu

Nama variabel memakai bahasa Indonesia. Nama API sistem tetap seperti aslinya (`SendInput`, `socket`).

## Linux

```sh
cc -O2 -o snapdesk linux/utama_linux.c src/inti/util.c src/jaringan/sandi.c src/jaringan/jsonmini.c src/jaringan/qr.c pihak_ketiga/qrcodegen/qrcodegen.c linux/tangkap_x11.c linux/masukan_x11.c -lX11 -lXtst -lm
```

Paket: `libx11-dev`, `libxtst-dev`.

## macOS

Bangun di Mac dengan Command Line Tools. Lihat `macos/README.md`.
