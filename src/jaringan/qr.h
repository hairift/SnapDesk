#ifndef SD_QR_H
#define SD_QR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Mengisi matriks modul 0/1. Mengembalikan ukuran sisi, atau -1. */
int sd_qr_buat(const char *teks, unsigned char *modul, int maks_sisi);

#ifdef __cplusplus
}
#endif

#endif
