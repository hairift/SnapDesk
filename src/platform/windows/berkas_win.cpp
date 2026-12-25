#include "../../sesi/berkas.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int nama_perangkat(const char *nama)
{
    char dasar[16];
    int i = 0;
    while (nama[i] && nama[i] != '.' && i < 15) {
        char c = nama[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        dasar[i++] = c;
    }
    dasar[i] = 0;
    if (strcmp(dasar, "CON") == 0 || strcmp(dasar, "PRN") == 0 ||
        strcmp(dasar, "AUX") == 0 || strcmp(dasar, "NUL") == 0) return 1;
    if ((strncmp(dasar, "COM", 3) == 0 || strncmp(dasar, "LPT", 3) == 0) &&
        dasar[3] >= '1' && dasar[3] <= '9' && dasar[4] == 0) return 1;
    return 0;
}

int sd_nama_aman(const char *nama)
{
    const unsigned char *p;
    if (!nama || !nama[0]) return 0;
    if (strlen(nama) > 180) return 0;
    if (strstr(nama, "..") || strchr(nama, '/') || strchr(nama, '\\') || strchr(nama, ':')) return 0;
    if (strchr(nama, '<') || strchr(nama, '>') || strchr(nama, '"') || strchr(nama, '|') ||
        strchr(nama, '?') || strchr(nama, '*')) return 0;
    if (nama[0] == '.' || nama[strlen(nama) - 1] == '.' || nama[strlen(nama) - 1] == ' ') return 0;
    if (nama_perangkat(nama)) return 0;
    for (p = (const unsigned char *)nama; *p; p++) {
        if (*p < 32) return 0;
    }
    return 1;
}

int sd_folder_khusus(const char *jenis, char *keluar, size_t ukuran)
{
    char dasar[MAX_PATH];
    if (strcmp(jenis, "unduh") == 0 || strcmp(jenis, "downloads") == 0) {
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PROFILE, NULL, 0, dasar))) {
            snprintf(keluar, ukuran, "%s\\Downloads", dasar);
            return 0;
        }
    }
    if (strcmp(jenis, "desktop") == 0) {
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, dasar))) {
            strncpy(keluar, dasar, ukuran - 1);
            keluar[ukuran - 1] = 0;
            return 0;
        }
    }
    if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PROFILE, NULL, 0, dasar))) {
        snprintf(keluar, ukuran, "%s\\Downloads", dasar);
        return 0;
    }
    return -1;
}

int sd_tulis_unggahan(const char *folder, const char *nama, const unsigned char *data, size_t ukuran)
{
    char jalur[MAX_PATH];
    FILE *f;
    if (!sd_nama_aman(nama)) return -1;
    CreateDirectoryA(folder, NULL);
    snprintf(jalur, sizeof(jalur), "%s\\%s", folder, nama);
    f = fopen(jalur, "wb");
    if (!f) return -1;
    if (ukuran && fwrite(data, 1, ukuran, f) != ukuran) { fclose(f); return -1; }
    fclose(f);
    return 0;
}

int sd_daftar_berkas_json(const char *folder, char *keluar, size_t ukuran)
{
    WIN32_FIND_DATAA data;
    HANDLE cari;
    char pola[MAX_PATH];
    size_t pakai = 0;
    int pertama = 1;
    snprintf(pola, sizeof(pola), "%s\\*", folder);
    pakai += (size_t)snprintf(keluar + pakai, ukuran - pakai, "[");
    cari = FindFirstFileA(pola, &data);
    if (cari != INVALID_HANDLE_VALUE) {
        do {
            if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0) continue;
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            {
                char nama_aman[520];
                size_t i = 0, o = 0;
                while (data.cFileName[i] && o + 2 < sizeof(nama_aman)) {
                    if (data.cFileName[i] == '\\' || data.cFileName[i] == '"') nama_aman[o++] = '\\';
                    nama_aman[o++] = data.cFileName[i++];
                }
                nama_aman[o] = 0;
                if (!pertama) pakai += (size_t)snprintf(keluar + pakai, ukuran - pakai, ",");
                pertama = 0;
                pakai += (size_t)snprintf(keluar + pakai, ukuran - pakai,
                    "{\"nama\":\"%s\",\"ukuran\":%lu}", nama_aman, data.nFileSizeLow);
            }
            if (pakai + 80 >= ukuran) break;
        } while (FindNextFileA(cari, &data));
        FindClose(cari);
    }
    snprintf(keluar + pakai, ukuran - pakai, "]");
    return 0;
}

int sd_baca_berkas(const char *jalur, unsigned char **data, size_t *ukuran)
{
    FILE *f = fopen(jalur, "rb");
    long n;
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return -1; }
    *data = (unsigned char *)malloc((size_t)n + 1);
    if (!*data) { fclose(f); return -1; }
    if (n && fread(*data, 1, (size_t)n, f) != (size_t)n) { free(*data); fclose(f); return -1; }
    fclose(f);
    *ukuran = (size_t)n;
    return 0;
}
