# Arah desain SnapDesk

Reading this as: alat remote desktop untuk mahasiswa dan pengguna rumahan, bahasa visual kertas hangat + tinta + tembaga, dial ENERGY 2 / RHYTHM 2 / MOTION 1.

## Identitas

SnapDesk adalah meja kerja yang bisa dibuka dari jauh. Logo memakai monitor krem di atas garis meja, dengan iris rana kamera tembaga di layar. Maskot Meja adalah monitor yang duduk di bangku kayu.

## Palet

- Tinta `#1C2430` untuk teks utama dan panel gelap
- Kertas `#F3EDE3` untuk latar terang
- Tembaga `#C4652D` sebagai aksen tunggal (status aktif, tombol utama, iris logo)
- Netral: putih, abu hangat

Alasan: kertas dan tinta terasa seperti meja belajar, tembaga menandai "sesi hidup" tanpa palet neon.

## Tipografi

- UI: "Segoe UI" di Windows, "IBM Plex Sans" jika tersedia di web. Alasan: terbaca di panel native dan di HP, bukan font display.
- Angka status: tabular, ukuran sedang.

## Dial

- ENERGY 2: sapaan jelas, bukan poster.
- RHYTHM 2: panel host rapat; viewer memberi ruang pada layar jarak jauh.
- MOTION 1: hover dan transisi pendek. Tidak ada loop dekoratif.

## Motif

Iris rana tembaga muncul di logo, favicon, dan indikator sesi. Garis meja tipis muncul di footer panel.

## Alasan keputusan

- Latar kertas: sesi remote sering dibuka di ruangan terang, kontras teks tinta di atas kertas lolos WCAG AA.
- Aksen tembaga hanya di aksi utama dan status terhubung, supaya mata langsung ke sesi.
- Viewer menaruh layar remote sebagai satu titik fokus; kontrol mengambang di tepi.
- Mode gelap tersedia karena sesi malam hari; kedua tema wajib utuh.
