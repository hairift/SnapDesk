#include "snapdesk.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

void sd_log(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fputs("[SnapDesk] ", stdout);
    vfprintf(stdout, fmt, arg);
    fputc('\n', stdout);
    fflush(stdout);
    va_end(arg);
}

void sd_jalur_data(char *keluar, size_t ukuran)
{
#ifdef _WIN32
    char dasar[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, dasar))) {
        snprintf(keluar, ukuran, "%s\\SnapDesk", dasar);
        CreateDirectoryA(keluar, NULL);
        return;
    }
    snprintf(keluar, ukuran, ".\\data");
    CreateDirectoryA(keluar, NULL);
#else
    const char *rumah = getenv("HOME");
    if (!rumah) rumah = ".";
    snprintf(keluar, ukuran, "%s/.snapdesk", rumah);
    mkdir(keluar, 0700);
#endif
}

static void jalur_berkas_pengaturan(char *keluar, size_t ukuran)
{
    char folder[512];
    sd_jalur_data(folder, sizeof(folder));
#ifdef _WIN32
    snprintf(keluar, ukuran, "%s\\pengaturan.txt", folder);
#else
    snprintf(keluar, ukuran, "%s/pengaturan.txt", folder);
#endif
}

void sd_buat_kode_acak(char *keluar, size_t panjang)
{
    static const char abjad[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
    unsigned char acak[64];
    size_t i;
#ifdef _WIN32
    BCryptGenRandom(NULL, acak, (ULONG)panjang, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
#else
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) {
        fread(acak, 1, panjang, f);
        fclose(f);
    } else {
        srand((unsigned)time(NULL));
        for (i = 0; i < panjang; i++) acak[i] = (unsigned char)rand();
    }
#endif
    for (i = 0; i < panjang; i++) {
        keluar[i] = abjad[acak[i] % (sizeof(abjad) - 1)];
    }
    keluar[panjang] = 0;
}

void sd_buat_token(char *keluar, size_t ukuran)
{
    unsigned char acak[32];
    size_t i;
#ifdef _WIN32
    BCryptGenRandom(NULL, acak, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
#else
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) { fread(acak, 1, 32, f); fclose(f); }
#endif
    for (i = 0; i < 32 && (i * 2 + 1) < ukuran; i++) {
        sprintf(keluar + i * 2, "%02x", acak[i]);
    }
}

static void pengaturan_dasar(SdPengaturan *p)
{
    memset(p, 0, sizeof(*p));
    p->porto = SNAPDESK_PORTO_BAWAAN;
    p->mode_gambar = SD_MODE_TAJAM;
    p->kualitas_jpeg = 72;
    p->fps_target = 20;
    p->audio_aktif = 1;
    p->izinkan_kendali = 1;
}

void sd_pengaturan_lokal(SdPengaturan *p)
{
    pengaturan_dasar(p);
    p->lokal_sementara = 1;
    sd_putar_rahasia(p);
}

int sd_muat_pengaturan(SdPengaturan *p)
{
    char jalur[560];
    FILE *f;
    char baris[256];
    pengaturan_dasar(p);
    sd_jalur_data(p->folder_data, sizeof(p->folder_data));

    jalur_berkas_pengaturan(jalur, sizeof(jalur));
    f = fopen(jalur, "r");
    if (!f) {
        sd_buat_kode_acak(p->kode_akses, 8);
        sd_buat_token(p->token_sesi, sizeof(p->token_sesi));
        p->kode_waktu = (long)time(NULL);
        sd_simpan_pengaturan(p);
        return 0;
    }
    while (fgets(baris, sizeof(baris), f)) {
        char *nilai = strchr(baris, '=');
        if (!nilai) continue;
        *nilai++ = 0;
        nilai[strcspn(nilai, "\r\n")] = 0;
        if (strcmp(baris, "porto") == 0) p->porto = atoi(nilai);
        else if (strcmp(baris, "mode") == 0) p->mode_gambar = atoi(nilai);
        else if (strcmp(baris, "kualitas") == 0) p->kualitas_jpeg = atoi(nilai);
        else if (strcmp(baris, "fps") == 0) p->fps_target = atoi(nilai);
        else if (strcmp(baris, "audio") == 0) p->audio_aktif = atoi(nilai);
        else if (strcmp(baris, "kendali") == 0) p->izinkan_kendali = atoi(nilai);
        else if (strcmp(baris, "kode") == 0) strncpy(p->kode_akses, nilai, sizeof(p->kode_akses) - 1);
        else if (strcmp(baris, "token") == 0) strncpy(p->token_sesi, nilai, sizeof(p->token_sesi) - 1);
        else if (strcmp(baris, "kode_waktu") == 0) p->kode_waktu = atol(nilai);
    }
    fclose(f);
    if (p->kode_akses[0] == 0) sd_buat_kode_acak(p->kode_akses, 8);
    if (p->token_sesi[0] == 0) sd_buat_token(p->token_sesi, sizeof(p->token_sesi));
    if (p->kode_waktu <= 0) {
        p->kode_waktu = (long)time(NULL);
        sd_simpan_pengaturan(p);
    }
    if (p->porto <= 0 || p->porto > 65535) p->porto = SNAPDESK_PORTO_BAWAAN;
    if (p->fps_target < 4) p->fps_target = 4;
    if (p->fps_target > 60) p->fps_target = 60;
    return 0;
}

int sd_simpan_pengaturan(const SdPengaturan *p)
{
    char jalur[560];
    FILE *f;
    if (p->lokal_sementara) return 0;
    jalur_berkas_pengaturan(jalur, sizeof(jalur));
    f = fopen(jalur, "w");
    if (!f) return -1;
    fprintf(f, "porto=%d\n", p->porto);
    fprintf(f, "mode=%d\n", p->mode_gambar);
    fprintf(f, "kualitas=%d\n", p->kualitas_jpeg);
    fprintf(f, "fps=%d\n", p->fps_target);
    fprintf(f, "audio=%d\n", p->audio_aktif);
    fprintf(f, "kendali=%d\n", p->izinkan_kendali);
    fprintf(f, "kode=%s\n", p->kode_akses);
    fprintf(f, "token=%s\n", p->token_sesi);
    fprintf(f, "kode_waktu=%ld\n", p->kode_waktu);
    fclose(f);
    return 0;
}

int sd_banding_aman(const char *a, const char *b)
{
    size_t na, nb, n, i;
    unsigned char beda;
    if (!a || !b) return 0;
    na = strlen(a);
    nb = strlen(b);
    n = na > nb ? na : nb;
    beda = (unsigned char)(na ^ nb);
    for (i = 0; i < n; i++) {
        unsigned char ca = i < na ? (unsigned char)a[i] : 0;
        unsigned char cb = i < nb ? (unsigned char)b[i] : 0;
        if (ca >= 'a' && ca <= 'z') ca = (unsigned char)(ca - 32);
        if (cb >= 'a' && cb <= 'z') cb = (unsigned char)(cb - 32);
        beda |= (unsigned char)(ca ^ cb);
    }
    return beda == 0;
}

int sd_kode_masih_berlaku(const SdPengaturan *p)
{
    long sekarang;
    if (!p || p->kode_waktu <= 0) return 0;
    sekarang = (long)time(NULL);
    return (sekarang - p->kode_waktu) <= (7 * 24 * 3600);
}

void sd_putar_rahasia(SdPengaturan *p)
{
    sd_buat_kode_acak(p->kode_akses, 8);
    sd_buat_token(p->token_sesi, sizeof(p->token_sesi));
    p->kode_waktu = (long)time(NULL);
    sd_simpan_pengaturan(p);
}

void sd_putar_kode_akses(SdPengaturan *p)
{
    sd_buat_kode_acak(p->kode_akses, 8);
    p->kode_waktu = (long)time(NULL);
    sd_simpan_pengaturan(p);
}
