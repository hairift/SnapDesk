#ifndef SD_TANGKAP_H
#define SD_TANGKAP_H

#include "../inti/snapdesk.h"

#ifdef __cplusplus
extern "C" {
#endif

int sd_tangkap_siapkan(void);
void sd_tangkap_tutup(void);
int sd_daftar_layar(SdLayar *daftar, int maks);
int sd_pilih_layar(int indeks);
int sd_tangkap_bgra(unsigned char **piksel, int *lebar, int *tinggi, int *langkah);
int sd_tangkap_berubah(void);
int sd_tangkap_metode(void);
int sd_kursor_baca(int *x, int *y, int *tampil);
int sd_skala_bgra(const unsigned char *src, int lebar, int tinggi, int langkah,
                  unsigned char *dst, int lebar_baru, int tinggi_baru);
int sd_jpeg_dari_bgra(const unsigned char *bgra, int lebar, int tinggi, int langkah,
                      int kualitas, unsigned char **jpeg, size_t *ukuran_jpeg);
void sd_batas_tangkap(int *kiri, int *atas, int *lebar, int *tinggi);
int sd_ukur_tangkap(char *laporan, size_t ukuran);
int sd_virtual_tambah(int lebar, int tinggi);
int sd_virtual_hapus(void);
int sd_virtual_aktif(void);
int sd_virtual_indeks(void);

#ifdef __cplusplus
}
#endif

#endif
