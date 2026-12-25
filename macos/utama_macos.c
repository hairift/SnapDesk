#include "../src/inti/snapdesk.h"
#include "../src/jaringan/peladen.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    SdPengaturan atur;
    SdStatusLangsung status;
    sd_muat_pengaturan(&atur);
    memset(&status, 0, sizeof(status));
    if (argc >= 2 && strcmp(argv[1], "status") == 0) {
        sd_isi_url(&atur, &status);
        printf("Nama: SnapDesk\nVersi: %s\nURL: %s\nKode: %s\n", SNAPDESK_VERSI, status.url_lan, atur.kode_akses);
        return 0;
    }
    if (sd_peladen_mulai(&atur, &status) != 0) {
        fprintf(stderr, "Gagal membuka porto %d\n", atur.porto);
        return 1;
    }
    printf("URL: %s\nKode: %s\n", status.url_lan, atur.kode_akses);
    printf("Berikan izin Screen Recording dan Accessibility jika macOS meminta.\n");
    while (sd_peladen_berjalan()) sleep(1);
    return 0;
}
