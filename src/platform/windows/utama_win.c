#include "../../inti/snapdesk.h"
#include "../../jaringan/peladen.h"
#include "../../jaringan/wol.h"
#include "../../panel/panel.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

static void cetak_bantuan(void)
{
    puts("SnapDesk " SNAPDESK_VERSI);
    puts("Pakai:");
    puts("  snapdesk                 buka panel");
    puts("  snapdesk mulai           nyalakan host tanpa panel");
    puts("  snapdesk status          cetak status");
    puts("  snapdesk bangunkan MAC   kirim Wake-on-LAN");
    puts("  snapdesk bantuan         tampilkan teks ini");
}

static int mode_cli(int argc, char **argv)
{
    SdPengaturan atur;
    SdStatusLangsung status;
    sd_muat_pengaturan(&atur);
    memset(&status, 0, sizeof(status));

    if (argc >= 2 && (strcmp(argv[1], "bantuan") == 0 || strcmp(argv[1], "--help") == 0)) {
        cetak_bantuan();
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "bangunkan") == 0) {
        if (argc < 3) { puts("MAC: (kosong)"); return 1; }
        if (sd_bangunkan(argv[2]) != 0) { puts("Hasil: gagal"); return 1; }
        puts("Hasil: paket terkirim");
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "status") == 0) {
        sd_isi_url(&atur, &status);
        printf("Nama: SnapDesk\n");
        printf("Versi: %s\n", SNAPDESK_VERSI);
        printf("Porto: %d\n", atur.porto);
        printf("URL: %s\n", status.url_lan);
        printf("Kode: %s\n", atur.kode_akses);
        printf("Kendali: %s\n", atur.izinkan_kendali ? "ya" : "tidak");
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "mulai") == 0) {
        if (sd_peladen_mulai(&atur, &status) != 0) {
            printf("Galat: %s\n", status.pesan_galat);
            return 1;
        }
        printf("URL: %s\n", status.url_lan);
        printf("Kode: %s\n", atur.kode_akses);
        printf("Tekan Enter untuk berhenti.\n");
        getchar();
        sd_peladen_henti();
        return 0;
    }
    return -1;
}

int main(int argc, char **argv)
{
    SdPengaturan atur;
    SdStatusLangsung status;
    int cli;

    if (argc >= 2) {
        cli = mode_cli(argc, argv);
        if (cli >= 0) return cli;
    }

    sd_muat_pengaturan(&atur);
    memset(&status, 0, sizeof(status));
    if (sd_peladen_mulai(&atur, &status) != 0) {
        MessageBoxA(NULL, status.pesan_galat, "SnapDesk", MB_ICONERROR);
        return 1;
    }
    return sd_panel_jalankan(&atur, &status);
}
