# Host Windows SnapDesk

Host Windows memakai C++ untuk panel, peladen, dan sesi. Inti bersama, tangkap layar, dan suara tetap C.

## Bangun

```powershell
.\windows\bangun.ps1
```

Hasil ada di `keluaran\snapdesk.exe` bersama folder `web`.

## Jalankan

Buka `keluaran\snapdesk.exe`. Panel menampilkan QR, alamat LAN, dan kode akses.

Izinkan firewall Windows jika diminta, hanya untuk jaringan privat.

## CLI

```text
keluaran\snapdesk.exe status
keluaran\snapdesk.exe mulai
keluaran\snapdesk.exe bangunkan AA-BB-CC-DD-EE-FF
```
