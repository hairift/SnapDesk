#ifndef SD_MASUKAN_H
#define SD_MASUKAN_H

void sd_gerak_tetikus(float nx, float ny);
void sd_tombol_tetikus(int tombol, int turun);
void sd_roda_tetikus(int dx, int dy);
void sd_tombol_papan(const char *kode, int turun);
void sd_teks_papan_ketik(const char *teks);
void sd_lepas_semua_tombol(void);
void sd_atur_batas_layar(int kiri, int atas, int lebar, int tinggi);

#endif
