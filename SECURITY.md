# Kebijakan keamanan SnapDesk

## Model ancaman

SnapDesk dipakai di LAN rumah, lab, atau VPN. Penyerang yang diasumsikan:

- Orang di jaringan yang sama yang mencoba menebak kode akses
- Halaman web lain yang mencoba memanggil host dari peramban korban
- Klien yang sudah masuk, lalu mengirim nama berkas atau pesan rusak
- Penyadap di Wi-Fi yang tidak dipercaya, karena mode bawaan masih HTTP

Yang tidak diasumsikan: host dibuka ke internet publik, atau penyerang sudah punya akun Windows di komputer host.

## Kontrol yang berlaku

- Kode akses baru 8 karakter dari 32 simbol. Entropi sekitar 40 bit. Kode lama 6 karakter tetap diterima sampai diputar.
- Panel Windows mengganti kode setiap 60 detik atau saat pengguna memilih **Ganti kode**. Rotasi ini mempertahankan token sesi. Pemeriksaan usia kode di inti memakai batas tujuh hari untuk host tanpa rotasi panel.
- Untuk mencabut akses lama, pilih **Keluar**, jalankan `snapdesk putar` lalu mulai ulang host. Jangan bagikan keluaran CLI yang memuat kode.
- Mode Windows `snapdesk lokal` hanya mendengarkan pada loopback IPv4. Kode dan token sesi ini hanya berada di memori. Pengguna yang berhasil masuk tetap memiliki akses ke desktop dan berkas.
- Token sesi 256 bit, disimpan di cookie `HttpOnly; SameSite=Lax`. Token tidak ditaruh di URL.
- Perbandingan kode dan token memakai `sd_banding_aman`, bukan `strcmp`.
- Lima kali gagal dari satu IP mengunci login IP itu selama 15 detik.
- Endpoint `/api/status`, `/api/papan`, `/api/berkas`, `/api/unggah`, `/api/qr`, `/ws`, `penampil.html`, dan `penampil.js` meminta cookie.
- Header `Origin`, jika ada, harus sama dengan `Host`.
- Paling banyak 8 koneksi bersamaan. Pesan WebSocket masuk paling besar 64 KiB. Header HTTP yang tidak lengkap ditolak. Baca HTTP dibatasi 5 detik.
- Nama berkas menolak `..`, pemisah jalur, karakter kontrol, dan nama perangkat Windows seperti `CON` atau `NUL`. Unggahan paling besar 40 MiB. Papan klip paling besar 64 KiB.
- SHA-1 hanya dipakai untuk jabat tangan WebSocket sesuai RFC 6455. Kode akses dan token tidak di-hash dengan SHA-1.

## HTTPS dan WSS di LAN

Mode bawaan tetap HTTP supaya HP dan laptop bisa membuka `http://IP:7455` tanpa memasang sertifikat.

Rencana mode aman, belum dinyalakan di rilis ini:

1. Host membuat sertifikat sendiri untuk IP LAN saat pertama kali mode aman dipilih.
2. Peladen berbicara TLS lewat Schannel di Windows, lalu HTTP dan WebSocket berjalan di atasnya.
3. Peramban akan memperingatkan sertifikat yang tidak dikenal. Pengguna harus membandingkan sidik jari yang ditampilkan panel host.
4. Mode ini tidak membuat SnapDesk aman untuk internet publik. Sertifikat sendiri tidak menggantikan nama domain, pembaruan, atau pembatasan port.

Jika sertifikat sendiri terasa merepotkan, pakai VPN seperti Tailscale atau WireGuard, lalu biarkan SnapDesk di HTTP di dalam terowongan itu.

## Di luar lingkup

- Membuka port ke internet publik
- Mengendalikan komputer orang lain tanpa izin
- Menyembunyikan host atau menonaktifkan panel
- Menganggap sertifikat sendiri setara dengan HTTPS publik

## Melapor

Laporkan celah lewat GitHub Security Advisory di repositori SnapDesk, jangan lewat isu publik.
