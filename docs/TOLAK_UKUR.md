# Tolak ukur SnapDesk

Mesin: lihat [MESIN.md](MESIN.md). Skrip ulang: `python skrip/tolak_ukur.py` setelah host hidup.

## Pengukuran 25 Desember 2026, layar diam

Hasil `docs/tolak-ukur.json` setelah DXGI menahan bingkai yang tidak berubah:

| Ukuran | Nilai |
| --- | --- |
| Resolusi | 1920 x 1080 |
| Bingkai video | 20 |
| Durasi | 20.627 detik |
| Laju | 0.97 bingkai/detik |
| Paket rata-rata | 157565 byte |

Laju rendah di layar diam memang diharapkan, karena host tidak mengirim ulang bingkai yang sama.

## Pengukuran FASE 2, gerak tetikus

![Laju data pada pengukuran lama](aset/tolok.svg)

[Data mentah](tolak-ukur-fase2.json) berasal dari pengukuran sebelum 0.3.0. Skrip `python uji/ukur_fase2.py` menguji dua pilihan kodek dalam kondisi diam dan bergerak selama empat detik per kondisi di loopback Windows. Skrip menggerakkan tetikus dan menulis ulang JSON. Jalankan di mesin uji dengan host biasa pada port bawaan.

Angka mencakup paket video yang diterima melalui WebSocket. Skrip mengelompokkan berdasarkan kodek yang diminta dan juga menghitung bingkai cadangan JPEG. Hasil tidak memisahkan kualitas visual, overhead jaringan, maupun latensi antarmesin.

| Kodek | fps | Mbps | Ukuran rata-rata |
| --- | --- | --- | --- |
| JPEG | 16.25 | 14.07 | 108264 byte |
| H.264 | 15.50 | 2.43 | 19627 byte |

## Tangkap layar

| Metode | Rata-rata |
| --- | --- |
| GDI | 37.41 ms |
| DXGI | 2.40 ms |

## Pengukuran lama

Sebelum FASE 2, JPEG di layar diam tercatat 23.49 bingkai/detik karena setiap bingkai dikirim ulang. Angka itu tidak dipakai lagi sebagai klaim utama.
