#ifndef SD_BERKAS_H
#define SD_BERKAS_H

#include <stddef.h>

int sd_folder_khusus(const char *jenis, char *keluar, size_t ukuran);
int sd_tulis_unggahan(const char *folder, const char *nama, const unsigned char *data, size_t ukuran);
int sd_daftar_berkas_json(const char *folder, char *keluar, size_t ukuran);
int sd_baca_berkas(const char *jalur, unsigned char **data, size_t *ukuran);
int sd_nama_aman(const char *nama);

#endif
