#include "../src/jaringan/jsonmini.h"

#include <stdio.h>
#include <string.h>

static int gagal = 0;

static void harap(int syarat, const char *nama)
{
    if (!syarat) {
        printf("GAGAL %s\n", nama);
        gagal++;
    } else {
        printf("OK %s\n", nama);
    }
}

int main(void)
{
    char teks[32];
    double angka = 0;
    int bendera = 0;

    harap(sd_json_teks(NULL, "kode", teks, sizeof(teks)) != 0, "json null");
    harap(sd_json_teks("{\"kode\":\"ABC\"}", NULL, teks, sizeof(teks)) != 0, "kunci null");
    harap(sd_json_teks("{\"kode\":\"ABC\"}", "kode", NULL, 8) != 0, "keluar null");
    harap(sd_json_teks("{\"kode\":\"ABC\"}", "kode", teks, 0) != 0, "ukuran nol");
    harap(sd_json_teks("{rusak", "kode", teks, sizeof(teks)) != 0, "json rusak");
    harap(sd_json_teks("{\"kode\":\"ABC", "kode", teks, sizeof(teks)) == 0, "teks terpotong tidak crash");
    harap(sd_json_teks("{\"kode\":\"ABCDEFGHIJKLMNOPQRSTUVWXYZ\"}", "kode", teks, 8) == 0, "teks dipotong");
    harap(strlen(teks) < 8, "teks tidak melewati buffer");
    harap(sd_json_angka("{\"x\":12.5}", "x", &angka) == 0 && angka > 12.0, "angka sah");
    harap(sd_json_angka("bukan json", "x", &angka) != 0, "angka hilang");
    harap(sd_json_bool("{\"nyala\":true}", "nyala", &bendera) == 0 && bendera == 1, "bool sah");
    harap(sd_json_teks("{\"kode\":\"A\\nB\"}", "kode", teks, sizeof(teks)) == 0, "escape tidak crash");
    harap(teks[1] == '\n', "escape baris baru");

    if (gagal) {
        printf("jsonmini gagal %d\n", gagal);
        return 1;
    }
    puts("jsonmini lulus");
    return 0;
}
