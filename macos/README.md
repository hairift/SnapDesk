# Host macOS SnapDesk

Sumber macOS memakai CoreGraphics untuk tangkap layar. Izin Screen Recording dan Accessibility harus diberikan di System Settings.

Bangun di Mac:

```sh
cc -O2 -o snapdesk macos/utama_macos.c src/inti/util.c src/jaringan/sandi.c \
  src/jaringan/jsonmini.c src/jaringan/qr.c pihak_ketiga/qrcodegen/qrcodegen.c \
  macos/tangkap_macos.c macos/masukan_macos.c linux/peladen_posix.c \
  -framework CoreGraphics -framework ApplicationServices -lm
```

Mesin Windows di proyek ini tidak bisa menandatangani atau menguji biner macOS.
