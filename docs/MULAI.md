# Membuka komputer dari HP

## Siapkan Windows

1. Unduh [ZIP Windows x64 dan checksum](https://github.com/hairift/SnapDesk/releases/latest) ke folder yang sama. Jalankan perintah berikut di PowerShell dari folder unduhan.

   ```powershell
   $aktual = (Get-FileHash .\SnapDesk-windows-x64.zip -Algorithm SHA256).Hash
   $acuan = (Get-Content .\SnapDesk-windows-x64.zip.sha256 -Raw).Split(' ')[0]
   if ($aktual -ne $acuan) { throw "Checksum berbeda. Unduh ulang paket." }
   ```

2. Ekstrak seluruh ZIP ke folder baru. Buka `snapdesk.exe`. Izinkan Windows Firewall hanya untuk jaringan privat.
3. Pindai QR dari HP yang tersambung ke LAN yang sama. Alternatifnya, ketik alamat panel lengkap dengan `http://` dan nomor port.
4. Ketik delapan karakter yang sedang tampil. Pilih **Buka meja**.

![Panel Windows dengan alamat dan kode fiktif](ssan/panel.png)

Kode berganti setiap menit selama panel berjalan. **Ganti kode** memperbaruinya lebih awal. Sesi yang sudah masuk tetap memiliki akses. Untuk menghentikan semua koneksi dan mencabut token lama, pilih **Keluar**, jalankan `.\snapdesk.exe putar` di PowerShell, lalu buka kembali aplikasi.

## Uji di komputer sendiri

Tutup host yang sedang berjalan melalui menu baki. Jalankan `.\snapdesk.exe lokal` dari folder hasil ekstrak. Klik **Buka penampil** dan masukkan kode panel. Alamat `127.0.0.1` hanya berlaku di komputer itu. Mode ini memakai WebSocket dengan kode dan token sementara. Menutup aplikasi mengakhiri sesi lokal.

## Jika sambungan gagal

| Gejala | Langkah |
| --- | --- |
| HP tidak bisa membuka halaman | Periksa alamat LAN dan port. Wi-Fi tamu dapat memisahkan perangkat. Pastikan Anda tidak menjalankan mode lokal. |
| Kode ditolak | Periksa hitung mundur dan gunakan kode terbaru. Setelah lima kegagalan, tunggu 15 detik. |
| Halaman tanpa gaya atau ikon | Ekstrak ulang ZIP dan pastikan folder `web` tetap berada di samping `snapdesk.exe`. |
| Video diam | Gerakkan tetikus. Host dapat menahan bingkai yang tidak berubah. Bila koneksi lambat, coba mode Gerak. |
| Panel menghilang | Klik ikon SnapDesk di baki Windows. Tombol × menyembunyikan panel. Pilih **Keluar** untuk berhenti. |

Jangan buka port 7455 ke internet. Lihat [batas keamanan](../SECURITY.md) sebelum berbagi akses dan [galeri penampil](GALERI.md) untuk kontrol sesi.
