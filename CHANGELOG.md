# Catatan rilis SnapDesk

## 0.3.0 (2026-12-26)

- Panel Windows menambahkan **Ganti kode** dan memperbaiki ketajaman QR pada layar berskala tinggi.
- Perintah `snapdesk lokal` membuka sesi sementara di 127.0.0.1 tanpa menyimpan kode atau token.
- Logo vektor, panel, halaman masuk, dan penampil memakai palet toska. Bilah alat terpisah dari kanvas.
- Perbaikan fokus papan ketik, unggahan gagal, perpindahan folder, serta audio dan kursor saat video WebRTC aktif.
- Pencarian toolset Windows memakai vswhere. Build X11 menyertakan definisi tombol. CI Windows menjalankan pengujian JSON.
- [Galeri](docs/GALERI.md) memuat sembilan tangkapan layar dan tiga GIF baru. README menyertakan perbandingan bersumber, diagram sesi dan grafik pengukuran historis.

## 0.2.2 (2026-12-25)

- GIF demo direkam ulang lewat penampil penuh 960×600 (~48 bingkai): ketik jarak jauh, laci, layar virtual, seret mouse, Kalkulator

## 0.2.1 (2026-12-25)

- Logo dan ikon baru bergaya 3D ramah, plus diagram hero yang lebih rapi
- Panel host: QR tidak lagi berkedip setiap detik; kode akses berganti otomatis tiap 60 detik tanpa memutus sesi aktif
- Penampil peramban: bilah kaca, animasi laci, dan tipografi yang lebih nyaman
- Screenshot dokumentasi dan GIF demo diperbarui

## 0.2.0 (2026-12-25)

- WebRTC LAN untuk video H.264, dengan cadangan WebSocket
- Layar virtual 1280x720 yang bisa dipilih di penampil
- Paket rilis Windows diuji ulang dari zip
- Demo desktop diperbarui

## 0.1.7 (2026-12-25)

- Ikon aplikasi baru, tertanam di `snapdesk.exe`, tampil di jendela dan baki
- Panel QR host dirapikan: logo, kartu QR, salin tautan, dan salin kode
- Membuka panel tidak lagi memunculkan jendela terminal
- Nama layar di penampil memakai `Layar 1`, tanpa awalan `\\.\`

## 0.1.6 (2026-12-25)

- CI untuk Windows, Linux, dan macOS
- Uji inti C, termasuk sanitizer di Linux
- Skrip tolak ukur mencatat spek mesin
- README Indonesia dan Inggris diselaraskan
- Panduan mulai cepat dipisah dari panduan bangun

## 0.1.5 (2026-12-25)

- Satu instance, menu baki, dan autostart yang bisa dimatikan
- Log crash tanpa kode akses
- Paket portable zip, pemasang CMD, dan checksum SHA256
- Daftar monitor dan kesadaran DPI per monitor
- Catatan jujur batas Linux X11 dan macOS yang belum diuji

## 0.1.4 (2026-12-25)

- Penampil memakai toolbar melayang, ikon SVG, dan status fps, bitrate, resolusi, latensi
- Panel papan klip, berkas, dan pengaturan dirapikan
- Sambung ulang memakai jeda yang bertambah, dengan pesan host mati atau jaringan putus
- Halaman masuk mengarah ke penampil setelah kode benar

## 0.1.3 (2026-12-25)

- Frame lama dibuang saat soket belum siap kirim
- Tangkap Windows memakai DXGI Desktop Duplication, GDI tetap cadangan
- Kursor dikirim terpisah dari bingkai
- Mode Teks, Seimbang, dan Gerak, plus status fps dan bitrate di penampil
- Prototipe H.264 lewat Media Foundation, dengan fallback JPEG

## 0.1.2 (2026-12-25)

- Kode akses baru 8 karakter, berlaku 7 hari, dan bisa diputar
- Login dikunci per IP, perbandingan kode memakai waktu tetap
- Cookie wajib untuk status, QR, papan klip, berkas, dan WebSocket
- Origin diperiksa, koneksi dan ukuran pesan dibatasi
- Nama berkas berbahaya ditolak, parser diuji dengan masukan rusak
- Model ancaman dan rancangan HTTPS LAN ditulis di SECURITY.md

## 0.1.1 (2026-12-25)

- Latar putih pada panel dan penampil
- Host Windows memakai C++, host macOS memakai Swift
- README dilengkapi tolak ukur, perbandingan, dan diagram arsitektur
- Video demo diganti GIF

## 0.1.0 (2026-12-25)

Rilis pertama.

- Host Windows native dengan panel, QR, dan kode akses
- Penampil peramban untuk desktop dan HP
- Tangkap layar, masukan, papan klip, berkas, suara loopback
- CLI `status`, `mulai`, `bangunkan`
- 24 bahasa di penampil
- Dokumentasi berbahasa Indonesia
