#include "jsonmini.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *cari_kunci(const char *json, const char *kunci)
{
    char pola[80];
    const char *p;
    if (!json || !kunci) return NULL;
    snprintf(pola, sizeof(pola), "\"%s\"", kunci);
    p = strstr(json, pola);
    if (!p) return NULL;
    p = strchr(p + strlen(pola), ':');
    if (!p) return NULL;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    return p;
}

int sd_json_teks(const char *json, const char *kunci, char *keluar, int ukuran)
{
    const char *p;
    int i = 0;
    if (!json || !kunci || !keluar || ukuran <= 0) return -1;
    keluar[0] = 0;
    p = cari_kunci(json, kunci);
    if (!p || *p != '"') return -1;
    p++;
    while (*p && *p != '"' && i < ukuran - 1) {
        if (*p == '\\' && p[1]) {
            p++;
            if (*p == 'n') { keluar[i++] = '\n'; p++; continue; }
            if (*p == 'r') { keluar[i++] = '\r'; p++; continue; }
            if (*p == 't') { keluar[i++] = '\t'; p++; continue; }
        }
        keluar[i++] = *p++;
    }
    keluar[i] = 0;
    return 0;
}

int sd_json_angka(const char *json, const char *kunci, double *keluar)
{
    const char *p;
    if (!json || !kunci || !keluar) return -1;
    p = cari_kunci(json, kunci);
    if (!p) return -1;
    *keluar = atof(p);
    return 0;
}

int sd_json_bool(const char *json, const char *kunci, int *keluar)
{
    const char *p;
    if (!json || !kunci || !keluar) return -1;
    p = cari_kunci(json, kunci);
    if (!p) return -1;
    if (strncmp(p, "true", 4) == 0) { *keluar = 1; return 0; }
    if (strncmp(p, "false", 5) == 0) { *keluar = 0; return 0; }
    *keluar = atoi(p);
    return 0;
}
