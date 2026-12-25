# Tolak ukur SnapDesk

Angka di bawah diukur pada 25 Desember 2026 di mesin pengembang Windows (`FIRA25`) dengan `python skrip/tolak_ukur.py`. Host mengirim JPEG 1920x1080 lewat WebSocket. Ini bukan perbandingan dengan produk lain.

| Ukuran | Nilai |
| --- | --- |
| Resolusi tangkap | 1920 x 1080 |
| Bingkai diukur | 20 |
| Durasi | 0.893 detik |
| Laju | 22.39 bingkai/detik |
| Ukuran JPEG rata-rata | 122675 byte |

Berkas mentah: [tolak-ukur.json](tolak-ukur.json)

Catatan: mode Tajam menargetkan sekitar 20 bingkai/detik. Hasil 22.39 muncul karena jeda penjadwal dan bingkai yang sudah siap di antrean soket.
