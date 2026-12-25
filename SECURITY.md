# Kebijakan keamanan SnapDesk

## Model

- Host hanya boleh dipakai pada komputer yang Anda miliki atau yang pemiliknya izinkan.
- Penampil harus memasukkan kode akses. Setelah lima kali gagal, host menolak percobaan baru selama 15 detik.
- Sesi memakai cookie `HttpOnly`.
- Mode LAN memakai HTTP biasa. Di jaringan yang tidak dipercaya, kode dan cookie bisa disadap. Pakai LAN rumah, lab, atau VPN.

## Di luar lingkup

- Membuka port ke internet publik
- Mengendalikan komputer orang lain tanpa izin
- Menyembunyikan host atau menonaktifkan panel

## Melapor

Laporkan celah lewat GitHub Security Advisory di repositori SnapDesk, jangan lewat isu publik.
