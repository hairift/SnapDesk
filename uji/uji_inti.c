#include "../src/inti/snapdesk.h"
#include "../src/jaringan/jsonmini.h"
#include "../src/jaringan/sandi.h"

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
    char kunci[64];
    double angka = 0;
    SdPengaturan lokal;
    char token[65];
    sd_pengaturan_lokal(&lokal);
    harap(lokal.lokal_sementara && lokal.porto == 7455, "pengaturan lokal sementara");
    harap(strlen(lokal.kode_akses) == 8 && strlen(lokal.token_sesi) == 64, "rahasia lokal");
    strcpy(token, lokal.token_sesi);
    sd_putar_kode_akses(&lokal);
    harap(sd_kode_masih_berlaku(&lokal) && !strcmp(token, lokal.token_sesi), "rotasi mempertahankan sesi");

    harap(sd_json_teks("{\"kode\":\"ABC123\"}", "kode", teks, sizeof(teks)) == 0, "json teks");
    harap(strcmp(teks, "ABC123") == 0, "json isi");
    harap(sd_json_teks("{rusak", "kode", teks, sizeof(teks)) != 0, "json rusak");
    harap(sd_json_angka("{\"x\":7}", "x", &angka) == 0 && angka == 7, "json angka");
    harap(sd_banding_aman("AbC", "abc") == 1, "banding sama");
    harap(sd_banding_aman("abc", "abd") == 0, "banding beda");
    harap(sd_banding_aman("abc", "ab") == 0, "banding panjang");
    harap(sd_websocket_kunci("dGhlIHNhbXBsZSBub25jZQ==", kunci, sizeof(kunci)) > 0, "ws kunci");
    harap(strcmp(kunci, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=") == 0, "ws kunci rfc6455");

    if (gagal) {
        printf("inti gagal %d\n", gagal);
        return 1;
    }
    puts("inti lulus");
    return 0;
}
