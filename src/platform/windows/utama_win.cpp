#include "../../inti/snapdesk.h"
#include "../../jaringan/peladen.h"
#include "../../jaringan/wol.h"
#include "../../media/tangkap.h"
#include "../../media/h264.h"
#include "../../panel/panel.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void siapkan_konsol_cli(void)
{
    HANDLE keluar = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD jenis = keluar && keluar != INVALID_HANDLE_VALUE ? GetFileType(keluar) : FILE_TYPE_UNKNOWN;
    if (jenis == FILE_TYPE_PIPE || jenis == FILE_TYPE_DISK) return;
    if (jenis == FILE_TYPE_CHAR) return;
    if (!AttachConsole(ATTACH_PARENT_PROCESS)) return;
    freopen("CONOUT$", "w", stdout);
    freopen("CONOUT$", "w", stderr);
    freopen("CONIN$", "r", stdin);
}

static void cetak_bantuan(void)
{
    puts("SnapDesk " SNAPDESK_VERSI);
    puts("Pakai:");
    puts("  snapdesk                 buka panel");
    puts("  snapdesk lokal           panel sementara khusus 127.0.0.1");
    puts("  snapdesk mulai           nyalakan host tanpa panel");
    puts("  snapdesk status          cetak status");
    puts("  snapdesk bangunkan MAC   kirim Wake-on-LAN");
    puts("  snapdesk putar           ganti kode akses dan token");
    puts("  snapdesk ukur-tangkap    bandingkan GDI dan DXGI");
    puts("  snapdesk ukur-h264       uji encoder H.264");
    puts("  snapdesk layar           daftar monitor");
    puts("  snapdesk virtual tambah|hapus|status");
    puts("  snapdesk autostart nyala|mati|status");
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
    if (argc >= 2 && strcmp(argv[1], "ukur-h264") == 0) {
        unsigned char *bgra = NULL;
        unsigned char *keluar = NULL;
        size_t ukuran = 0;
        int lebar = 0, tinggi = 0, langkah = 0, kunci = 0;
        int i, ok = 0;
        if (sd_tangkap_siapkan() != 0 || sd_tangkap_bgra(&bgra, &lebar, &tinggi, &langkah) != 0) {
            puts("Tangkap gagal");
            return 1;
        }
        if (sd_h264_siapkan(lebar, tinggi, 20, 3500000) != 0) {
            puts("H264: encoder tidak siap");
            sd_tangkap_tutup();
            return 1;
        }
        for (i = 0; i < 12; i++) {
            int r;
            sd_tangkap_bgra(&bgra, &lebar, &tinggi, &langkah);
            r = sd_h264_dari_bgra(bgra, lebar, tinggi, langkah, &keluar, &ukuran, &kunci);
            printf("bingkai %d hasil %d ukuran %u kunci %d\n", i, r, (unsigned)ukuran, kunci);
            if (r == 0) ok++;
            free(keluar);
            keluar = NULL;
            ukuran = 0;
        }
        sd_h264_tutup();
        sd_tangkap_tutup();
        return ok ? 0 : 1;
    }
    if (argc >= 2 && strcmp(argv[1], "ukur-tangkap") == 0) {
        char laporan[256];
        if (sd_ukur_tangkap(laporan, sizeof(laporan)) != 0) {
            puts("Gagal mengukur tangkap layar.");
            return 1;
        }
        fputs(laporan, stdout);
        sd_tangkap_tutup();
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "putar") == 0) {
        sd_putar_rahasia(&atur);
        printf("Kode: %s\n", atur.kode_akses);
        puts("Mulai ulang host agar kode baru dipakai.");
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
    if (argc >= 2 && strcmp(argv[1], "uji-crash") == 0) {
        char folder[512];
        char jalur[560];
        FILE *f;
        sd_jalur_data(folder, sizeof(folder));
        snprintf(jalur, sizeof(jalur), "%s\\crash.log", folder);
        f = fopen(jalur, "a");
        if (!f) return 1;
        fprintf(f, "kode=0x00000000 alamat=uji\n");
        fclose(f);
        puts(jalur);
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "virtual") == 0) {
        sd_dpi_siapkan();
        sd_tangkap_siapkan();
        if (argc >= 3 && strcmp(argv[2], "tambah") == 0) {
            sd_virtual_tambah(1280, 720);
            puts("Layar virtual 1280x720 ditambahkan.");
            return 0;
        }
        if (argc >= 3 && strcmp(argv[2], "hapus") == 0) {
            sd_virtual_hapus();
            puts("Layar virtual dihapus.");
            return 0;
        }
        printf("Layar virtual: %s\n", sd_virtual_aktif() ? "aktif" : "mati");
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "layar") == 0) {
        SdLayar daftar[8];
        int n, i;
        sd_dpi_siapkan();
        n = sd_daftar_layar(daftar, 8);
        printf("Jumlah: %d\n", n);
        for (i = 0; i < n; i++) {
            printf("%d %s %dx%d\n", daftar[i].indeks, daftar[i].nama, daftar[i].lebar, daftar[i].tinggi);
        }
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "autostart") == 0) {
        if (argc < 3 || strcmp(argv[2], "status") == 0) {
            printf("Autostart: %s\n", sd_autostart_baca() ? "nyala" : "mati");
            return 0;
        }
        if (strcmp(argv[2], "nyala") == 0) return sd_autostart_tulis(1) == 0 ? 0 : 1;
        if (strcmp(argv[2], "mati") == 0) return sd_autostart_tulis(0) == 0 ? 0 : 1;
        puts("Pakai: snapdesk autostart nyala|mati|status");
        return 1;
    }
    if (argc >= 2 && strcmp(argv[1], "mulai") == 0) {
        if (!sd_instance_ambil()) {
            puts("SnapDesk sudah berjalan.");
            return 1;
        }
        if (sd_peladen_mulai(&atur, &status) != 0) {
            printf("Galat: %s\n", status.pesan_galat);
            sd_instance_lepas();
            return 1;
        }
        printf("URL: %s\n", status.url_lan);
        printf("Kode: %s\n", atur.kode_akses);
        printf("Tekan Enter untuk berhenti.\n");
        getchar();
        sd_peladen_henti();
        sd_instance_lepas();
        return 0;
    }
    return -1;
}

int main(int argc, char **argv)
{
    SdPengaturan atur;
    SdStatusLangsung status;
    int cli;

    int lokal = argc >= 2 && strcmp(argv[1], "lokal") == 0;
    if (argc >= 2 && !lokal) {
        siapkan_konsol_cli();
        cli = mode_cli(argc, argv);
        if (cli >= 0) return cli;
    }

    sd_dpi_siapkan();
    sd_crash_pasang();
    if (!sd_instance_ambil()) {
        MessageBoxA(NULL, "SnapDesk sudah berjalan. Buka panel dari ikon di baki.", "SnapDesk", MB_OK);
        return 0;
    }

    if (lokal) sd_pengaturan_lokal(&atur);
    else sd_muat_pengaturan(&atur);
    memset(&status, 0, sizeof(status));
    if (sd_peladen_mulai(&atur, &status) != 0) {
        MessageBoxA(NULL, status.pesan_galat, "SnapDesk", MB_ICONERROR);
        sd_instance_lepas();
        return 1;
    }
    cli = sd_panel_jalankan(&atur, &status);
    sd_instance_lepas();
    return cli;
}
