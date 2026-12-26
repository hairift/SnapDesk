# Identitas SnapDesk

[Logo vektor](docs/aset/logo.svg) · [Galeri tampilan](docs/GALERI.md)

Monitor putih dengan senyum dan kilau mint menjadi tanda aplikasi di panel Windows, baki sistem, peramban, dan halaman dokumentasi. Simpan ruang kosong di sekeliling ikon. Gunakan `python skrip/siapkan_aset.py` untuk membangun semua ukuran PNG dan ICO dari satu SVG.

| Fungsi | Warna |
| --- | --- |
| Aksi utama, kode akses | `#00675F` |
| Teks di permukaan terang | `#102F33` |
| Label sekunder | `#506568` |
| Garis pembatas | `#C3D3D0` |
| Kanvas penampil | `#080F14` |
| Teks pada tema gelap | `#F3FBFA` |

## Prinsip tampilan

- Gunakan Segoe UI dan font sistem pengganti. Angka status memakai lebar tetap agar pembacaan tidak bergeser.
- Di panel host, letakkan QR di sebelah alamat dan kode. Tampilkan hitung mundur dekat kode yang akan berubah.
- Di halaman masuk, utamakan satu isian dan satu aksi. Pada layar sempit, sembunyikan ilustrasi agar pilihan bahasa dan kode tetap mudah dijangkau.
- Letakkan bilah kendali di luar kanvas. Sisakan target sentuh 44 piksel untuk tombol penampil. Warna aktif harus disertai status aksesibilitas.
- Gunakan data contoh di media publik dan pisahkan hasil pengukuran dari tampilan demo.
