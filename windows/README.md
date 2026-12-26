# Host Windows SnapDesk

Host Windows memakai C++ untuk panel, peladen, dan sesi. Inti bersama, tangkap layar, dan suara tetap C.

## Bangun

```text
windows\bangun.cmd
windows\paket.cmd
windows\pasang.cmd
```

Hasil bangun ada di `keluaran\snapdesk.exe` bersama folder `web`. Paket portable ada di `keluaran\SnapDesk-windows-x64.zip`.

## Jalankan

Buka `keluaran\snapdesk.exe`. Panel jendela muncul tanpa terminal, lengkap dengan ikon, QR, alamat LAN, dan kode akses. Perintah CLI seperti `status` tetap mencetak teks di jendela perintah yang sudah terbuka.

Izinkan firewall Windows jika diminta, hanya untuk jaringan privat.

## CLI

```text
keluaran\snapdesk.exe lokal
keluaran\snapdesk.exe status
keluaran\snapdesk.exe mulai
keluaran\snapdesk.exe bangunkan AA-BB-CC-DD-EE-FF
keluaran\snapdesk.exe putar
keluaran\snapdesk.exe ukur-tangkap
keluaran\snapdesk.exe ukur-h264
keluaran\snapdesk.exe layar
keluaran\snapdesk.exe autostart status
```
