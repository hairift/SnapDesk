#ifndef SNAPDESK_H
#define SNAPDESK_H

/* SnapDesk - host remote desktop mandiri.
 * Hak cipta dilindungi AGPL-3.0. Lihat LICENSE. */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SNAPDESK_VERSI "0.3.0"
#define SNAPDESK_PORTO_BAWAAN 7455
#define SNAPDESK_NAMA "SnapDesk"

enum {
    SD_MODE_HEMAT = 0,
    SD_MODE_TAJAM = 1,
    SD_MODE_TEKS = 2,
    SD_MODE_SEIMBANG = 3,
    SD_MODE_GERAK = 4
};

typedef struct {
    int lebar;
    int tinggi;
    int indeks;
    char nama[128];
} SdLayar;

typedef struct {
    int porto;
    int mode_gambar;
    int kualitas_jpeg;
    int fps_target;
    int audio_aktif;
    int izinkan_kendali;
    int lokal_sementara;
    char kode_akses[16];
    char token_sesi[65];
    long kode_waktu;
    char folder_web[512];
    char folder_data[512];
} SdPengaturan;

typedef struct {
    int klien_aktif;
    int lebar;
    int tinggi;
    int fps_terukur;
    uint64_t bingkai_terkirim;
    uint64_t byte_terkirim;
    char url_lokal[256];
    char url_lan[256];
    char pesan_galat[256];
} SdStatusLangsung;

void sd_log(const char *fmt, ...);
void sd_jalur_data(char *keluar, size_t ukuran);
void sd_pengaturan_lokal(SdPengaturan *p);
int sd_muat_pengaturan(SdPengaturan *p);
int sd_simpan_pengaturan(const SdPengaturan *p);
void sd_buat_kode_acak(char *keluar, size_t panjang);
void sd_buat_token(char *keluar, size_t ukuran);
int sd_banding_aman(const char *a, const char *b);
int sd_kode_masih_berlaku(const SdPengaturan *p);
void sd_putar_rahasia(SdPengaturan *p);
void sd_putar_kode_akses(SdPengaturan *p);
void sd_dpi_siapkan(void);
void sd_crash_pasang(void);
int sd_instance_ambil(void);
void sd_instance_lepas(void);
int sd_autostart_baca(void);
int sd_autostart_tulis(int nyala);

#ifdef __cplusplus
}
#endif

#endif
