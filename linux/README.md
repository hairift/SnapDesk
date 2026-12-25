# Host Linux SnapDesk

Host ini memakai X11 untuk tangkap layar dan XTest untuk masukan. Wayland penuh belum ada. Rencana ada di [WAYLAND.md](WAYLAND.md). Host Linux belum diuji di hardware pada rilis ini.

## Bangun

```sh
sudo apt install build-essential libx11-dev libxtst-dev
cc -O2 -o snapdesk linux/utama_linux.c src/inti/util.c src/jaringan/sandi.c \
  src/jaringan/jsonmini.c src/jaringan/qr.c pihak_ketiga/qrcodegen/qrcodegen.c \
  linux/tangkap_x11.c linux/masukan_x11.c linux/peladen_posix.c -lX11 -lXtst -lm
```

Jalankan `./snapdesk`, lalu buka URL yang dicetak.
