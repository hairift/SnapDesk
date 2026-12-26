#include "../../jaringan/peladen.h"
#include "../../jaringan/sandi.h"
#include "../../jaringan/jsonmini.h"
#include "../../jaringan/qr.h"
#include "../../jaringan/wol.h"
#include "../../media/tangkap.h"
#include "../../media/h264.h"
#include "../../media/audio.h"
#include "../../masukan/masukan.h"
#include "../../sesi/papan.h"
#include "../../sesi/berkas.h"
#include "../../jaringan/webrtc.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")

static SdPengaturan *g_atur = NULL;
static SdStatusLangsung *g_status = NULL;
static SOCKET g_dengar = INVALID_SOCKET;
static volatile int g_jalan = 0;
static HANDLE g_utas = NULL;
static CRITICAL_SECTION g_kunci;
static SRWLOCK kunci_pengaturan = SRWLOCK_INIT;

void sd_peladen_ganti_kode(void)
{
    AcquireSRWLockExclusive(&kunci_pengaturan);
    sd_putar_kode_akses(g_atur);
    ReleaseSRWLockExclusive(&kunci_pengaturan);
}
static char g_folder_web[MAX_PATH];
static volatile LONG g_koneksi = 0;
static int g_minta_h264 = 0;
static int g_minta_webrtc = 0;
static int g_h264_lebar = 0;
static int g_h264_tinggi = 0;
static SOCKET g_ws_aktif = INVALID_SOCKET;
static int g_skala_persen = 100;
static int g_kualitas_jalan = 74;
static int g_kirim_lambat = 0;
static int g_video_terkirim_sesi = 0;
enum { SD_MAKS_KONEKSI = 8, SD_MAKS_GAGAL = 32, SD_MAKS_PESAN_WS = 65536 };
static char g_ip_gagal[SD_MAKS_GAGAL][64];
static int g_hitung_gagal[SD_MAKS_GAGAL];
static DWORD g_kunci_ip[SD_MAKS_GAGAL];

static void kirim_semua(SOCKET s, const char *data, int n)
{
    int terkirim = 0;
    while (terkirim < n) {
        int k = send(s, data + terkirim, n - terkirim, 0);
        if (k <= 0) return;
        terkirim += k;
    }
}

static int soket_siap_kirim(SOCKET s)
{
    fd_set tulis;
    struct timeval tv;
    FD_ZERO(&tulis);
    FD_SET(s, &tulis);
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    return select(0, NULL, &tulis, NULL, &tv) > 0;
}

static void terapkan_mode(const char *nilai)
{
    AcquireSRWLockExclusive(&kunci_pengaturan);
    if (strcmp(nilai, "hemat") == 0 || strcmp(nilai, "gerak") == 0) {
        g_atur->mode_gambar = strcmp(nilai, "gerak") == 0 ? SD_MODE_GERAK : SD_MODE_HEMAT;
        g_atur->kualitas_jpeg = 50;
        g_atur->fps_target = 24;
        g_skala_persen = 75;
    } else if (strcmp(nilai, "teks") == 0) {
        g_atur->mode_gambar = SD_MODE_TEKS;
        g_atur->kualitas_jpeg = 82;
        g_atur->fps_target = 12;
        g_skala_persen = 100;
    } else if (strcmp(nilai, "seimbang") == 0) {
        g_atur->mode_gambar = SD_MODE_SEIMBANG;
        g_atur->kualitas_jpeg = 68;
        g_atur->fps_target = 18;
        g_skala_persen = 100;
    } else {
        g_atur->mode_gambar = SD_MODE_TAJAM;
        g_atur->kualitas_jpeg = 74;
        g_atur->fps_target = 20;
        g_skala_persen = 100;
    }
    g_kualitas_jalan = g_atur->kualitas_jpeg;
    g_kirim_lambat = 0;
    sd_simpan_pengaturan(g_atur);
    ReleaseSRWLockExclusive(&kunci_pengaturan);
}

static void kirim_http(SOCKET s, int kode, const char *jenis, const char *ekstra,
                       const char *tubuh, int n_tubuh)
{
    char kepala[1024];
    const char *pesan = kode == 200 ? "OK" : kode == 401 ? "Unauthorized" :
                        kode == 404 ? "Not Found" : kode == 429 ? "Too Many Requests" : "Error";
    int n = snprintf(kepala, sizeof(kepala),
        "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %d\r\n"
        "Cache-Control: no-store\r\nConnection: close\r\n%s\r\n",
        kode, pesan, jenis, n_tubuh, ekstra ? ekstra : "");
    kirim_semua(s, kepala, n);
    if (n_tubuh > 0) kirim_semua(s, tubuh, n_tubuh);
}

static const char *cari_header(const char *req, const char *nama);

static int baca_http(SOCKET s, char *buf, int maks)
{
    int n = 0;
    char *pisah;
    int panjang = 0;
    const char *cl;
    while (n < maks - 1) {
        int k = recv(s, buf + n, 1, 0);
        if (k <= 0) break;
        n += k;
        buf[n] = 0;
        if (n >= 4 && strstr(buf, "\r\n\r\n")) break;
    }
    pisah = strstr(buf, "\r\n\r\n");
    if (!pisah) return -1;
    cl = cari_header(buf, "Content-Length");
    if (cl) panjang = atoi(cl);
    if (panjang < 0) panjang = 0;
    if (panjang > 0 && n + panjang < maks) {
        int sudah = n - (int)(pisah + 4 - buf);
        while (sudah < panjang) {
            int k = recv(s, buf + n, panjang - sudah, 0);
            if (k <= 0) break;
            n += k;
            sudah += k;
        }
        buf[n] = 0;
    }
    return n;
}

static const char *cari_header(const char *req, const char *nama)
{
    const char *p = req;
    const char *akhir = strstr(req, "\r\n\r\n");
    size_t n = strlen(nama);
    while (p && *p) {
        if (akhir && p >= akhir) break;
        if (_strnicmp(p, nama, n) == 0 && p[n] == ':') {
            p += n + 1;
            while (*p == ' ') p++;
            return p;
        }
        p = strstr(p, "\r\n");
        if (!p) break;
        p += 2;
    }
    return NULL;
}

static int cookie_sah(const char *req)
{
    const char *c = cari_header(req, "Cookie");
    char nilai[80];
    int i = 0;
    if (!c || !g_atur) return 0;
    {
        const char *p = c;
        c = NULL;
        while (p && *p && *p != '\r') {
            while (*p == ' ') p++;
            if (strncmp(p, "snapdesk=", 9) == 0) { c = p; break; }
            p = strchr(p, ';');
            if (p) p++;
        }
        if (!c) return 0;
        c += 9;
    }
    while (c[i] && c[i] != ';' && c[i] != '\r' && i < 79) {
        nilai[i] = c[i];
        i++;
    }
    nilai[i] = 0;
    return sd_banding_aman(nilai, g_atur->token_sesi);
}

static int origin_sah(const char *req)
{
    const char *asal = cari_header(req, "Origin");
    const char *host = cari_header(req, "Host");
    char host_bersih[128];
    int i = 0;
    if (!asal) return 1;
    if (!host) return 0;
    while (host[i] && host[i] != '\r' && i < 127) {
        host_bersih[i] = host[i];
        i++;
    }
    host_bersih[i] = 0;
    {
        char harap_http[160];
        char harap_https[160];
        char asal_bersih[160];
        int j = 0;
        while (asal[j] && asal[j] != '\r' && j < 159) {
            asal_bersih[j] = asal[j];
            j++;
        }
        asal_bersih[j] = 0;
        snprintf(harap_http, sizeof(harap_http), "http://%s", host_bersih);
        snprintf(harap_https, sizeof(harap_https), "https://%s", host_bersih);
        if (strcmp(asal_bersih, harap_http) == 0 || strcmp(asal_bersih, harap_https) == 0) return 1;
    }
    return 0;
}

static void tutup_klien(SOCKET s)
{
    closesocket(s);
    InterlockedDecrement(&g_koneksi);
}

static void url_urai(const char *masuk, char *keluar, size_t ukuran)
{
    size_t i = 0, o = 0;
    while (masuk[i] && masuk[i] != '&' && masuk[i] != ' ' && o + 1 < ukuran) {
        if (masuk[i] == '%' && masuk[i + 1] && masuk[i + 2]) {
            char hex[3];
            hex[0] = masuk[i + 1];
            hex[1] = masuk[i + 2];
            hex[2] = 0;
            keluar[o++] = (char)strtol(hex, NULL, 16);
            i += 3;
        } else {
            keluar[o++] = masuk[i++];
        }
    }
    keluar[o] = 0;
}

static int jenis_folder_sah(const char *jenis)
{
    return strcmp(jenis, "unduh") == 0 || strcmp(jenis, "downloads") == 0 || strcmp(jenis, "desktop") == 0;
}

static void ip_klien(SOCKET s, char *keluar, size_t ukuran)
{
    struct sockaddr_in alamat;
    int panjang = sizeof(alamat);
    unsigned char *b;
    keluar[0] = 0;
    if (getpeername(s, (struct sockaddr *)&alamat, &panjang) != 0) {
        strncpy(keluar, "tidak-diketahui", ukuran - 1);
        return;
    }
    b = (unsigned char *)&alamat.sin_addr;
    snprintf(keluar, ukuran, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
}

static int ip_terkunci(const char *ip)
{
    int i;
    DWORD sekarang = GetTickCount();
    for (i = 0; i < SD_MAKS_GAGAL; i++) {
        if (g_ip_gagal[i][0] && strcmp(g_ip_gagal[i], ip) == 0) {
            if (g_kunci_ip[i] && sekarang < g_kunci_ip[i]) return 1;
            if (g_kunci_ip[i] && sekarang >= g_kunci_ip[i]) {
                g_hitung_gagal[i] = 0;
                g_kunci_ip[i] = 0;
            }
            return 0;
        }
    }
    return 0;
}

static void catat_gagal(const char *ip)
{
    int i, kosong = -1;
    DWORD sekarang = GetTickCount();
    for (i = 0; i < SD_MAKS_GAGAL; i++) {
        if (g_ip_gagal[i][0] && strcmp(g_ip_gagal[i], ip) == 0) {
            g_hitung_gagal[i]++;
            if (g_hitung_gagal[i] >= 5) g_kunci_ip[i] = sekarang + 15000;
            return;
        }
        if (!g_ip_gagal[i][0] && kosong < 0) kosong = i;
    }
    if (kosong >= 0) {
        strncpy(g_ip_gagal[kosong], ip, sizeof(g_ip_gagal[kosong]) - 1);
        g_hitung_gagal[kosong] = 1;
    }
}

static void catat_berhasil(const char *ip)
{
    int i;
    for (i = 0; i < SD_MAKS_GAGAL; i++) {
        if (g_ip_gagal[i][0] && strcmp(g_ip_gagal[i], ip) == 0) {
            g_hitung_gagal[i] = 0;
            g_kunci_ip[i] = 0;
            return;
        }
    }
}

static void mime_dari_nama(const char *nama, char *mime, size_t n)
{
    const char *titik = strrchr(nama, '.');
    if (!titik) { strncpy(mime, "application/octet-stream", n); return; }
    if (_stricmp(titik, ".html") == 0) strncpy(mime, "text/html; charset=utf-8", n);
    else if (_stricmp(titik, ".css") == 0) strncpy(mime, "text/css; charset=utf-8", n);
    else if (_stricmp(titik, ".js") == 0) strncpy(mime, "application/javascript; charset=utf-8", n);
    else if (_stricmp(titik, ".json") == 0) strncpy(mime, "application/json; charset=utf-8", n);
    else if (_stricmp(titik, ".png") == 0) strncpy(mime, "image/png", n);
    else if (_stricmp(titik, ".jpg") == 0 || _stricmp(titik, ".jpeg") == 0) strncpy(mime, "image/jpeg", n);
    else if (_stricmp(titik, ".svg") == 0) strncpy(mime, "image/svg+xml", n);
    else if (_stricmp(titik, ".ico") == 0) strncpy(mime, "image/x-icon", n);
    else if (_stricmp(titik, ".webmanifest") == 0) strncpy(mime, "application/manifest+json", n);
    else strncpy(mime, "application/octet-stream", n);
}

static int sajikan_berkas(SOCKET s, const char *rel)
{
    char jalur[MAX_PATH];
    unsigned char *data = NULL;
    size_t ukuran = 0;
    char mime[80];
    if (strstr(rel, "..") || strchr(rel, '\\') || strchr(rel, ':')) {
        kirim_http(s, 404, "text/plain", NULL, "tidak ada", 9);
        return -1;
    }
    snprintf(jalur, sizeof(jalur), "%s\\%s", g_folder_web, rel);
    if (sd_baca_berkas(jalur, &data, &ukuran) != 0) {
        kirim_http(s, 404, "text/plain; charset=utf-8", NULL, "Berkas tidak ditemukan", 22);
        return -1;
    }
    mime_dari_nama(rel, mime, sizeof(mime));
    kirim_http(s, 200, mime, NULL, (char *)data, (int)ukuran);
    free(data);
    return 0;
}

static int ws_kirim(SOCKET s, int opcode, const unsigned char *data, int n)
{
    unsigned char kepala[10];
    int h = 0;
    kepala[0] = (unsigned char)(0x80 | opcode);
    if (n < 126) {
        kepala[1] = (unsigned char)n;
        h = 2;
    } else if (n < 65536) {
        kepala[1] = 126;
        kepala[2] = (unsigned char)(n >> 8);
        kepala[3] = (unsigned char)n;
        h = 4;
    } else {
        kepala[1] = 127;
        memset(kepala + 2, 0, 4);
        kepala[6] = (unsigned char)(n >> 24);
        kepala[7] = (unsigned char)(n >> 16);
        kepala[8] = (unsigned char)(n >> 8);
        kepala[9] = (unsigned char)n;
        h = 10;
    }
    kirim_semua(s, (char *)kepala, h);
    if (n) kirim_semua(s, (char *)data, n);
    return 0;
}

static int ws_terima(SOCKET s, unsigned char *keluar, int maks, int *opcode)
{
    unsigned char h[2];
    unsigned char topeng[4];
    int n, i, dapat = 0;
    if (recv(s, (char *)h, 2, 0) != 2) return -1;
    *opcode = h[0] & 0x0F;
    n = h[1] & 0x7F;
    if (n == 126) {
        unsigned char e[2];
        if (recv(s, (char *)e, 2, 0) != 2) return -1;
        n = (e[0] << 8) | e[1];
    } else if (n == 127) {
        return -1;
    }
    if (h[1] & 0x80) {
        if (recv(s, (char *)topeng, 4, 0) != 4) return -1;
    } else {
        memset(topeng, 0, 4);
    }
    if (!(h[1] & 0x80)) return -1;
    if (n > maks || n > SD_MAKS_PESAN_WS) return -1;
    while (dapat < n) {
        int k = recv(s, (char *)keluar + dapat, n - dapat, 0);
        if (k <= 0) return -1;
        dapat += k;
    }
    if (h[1] & 0x80) {
        for (i = 0; i < n; i++) keluar[i] ^= topeng[i & 3];
    }
    return n;
}

static void proses_webrtc(SOCKET s, const char *json);

static void proses_pesan(const char *json)
{
    char jenis[32] = {0};
    if (sd_json_teks(json, "jenis", jenis, sizeof(jenis)) != 0) return;
    if (!g_atur->izinkan_kendali && strcmp(jenis, "mode") != 0 && strcmp(jenis, "layar") != 0) return;

    if (strcmp(jenis, "gerak") == 0) {
        double x = 0, y = 0;
        sd_json_angka(json, "x", &x);
        sd_json_angka(json, "y", &y);
        sd_gerak_tetikus((float)x, (float)y);
    } else if (strcmp(jenis, "tombol") == 0) {
        double t = 0, turun = 0, x = 0, y = 0;
        sd_json_angka(json, "tombol", &t);
        sd_json_angka(json, "turun", &turun);
        if (sd_json_angka(json, "x", &x) == 0) {
            sd_json_angka(json, "y", &y);
            sd_gerak_tetikus((float)x, (float)y);
        }
        sd_tombol_tetikus((int)t, (int)turun);
    } else if (strcmp(jenis, "roda") == 0) {
        double dx = 0, dy = 0;
        sd_json_angka(json, "dx", &dx);
        sd_json_angka(json, "dy", &dy);
        sd_roda_tetikus((int)dx, (int)dy);
    } else if (strcmp(jenis, "papan") == 0) {
        char kode[40] = {0};
        double turun = 0;
        sd_json_teks(json, "kode", kode, sizeof(kode));
        sd_json_angka(json, "turun", &turun);
        sd_tombol_papan(kode, (int)turun);
    } else if (strcmp(jenis, "teks") == 0) {
        char teks[512] = {0};
        sd_json_teks(json, "nilai", teks, sizeof(teks));
        sd_teks_papan_ketik(teks);
    } else if (strcmp(jenis, "salin") == 0) {
        char teks[65536] = {0};
        sd_json_teks(json, "nilai", teks, sizeof(teks));
        if (strlen(teks) > 65535) return;
        sd_papan_tulis(teks);
    } else if (strcmp(jenis, "mode") == 0) {
        char nilai[16] = {0};
        sd_json_teks(json, "nilai", nilai, sizeof(nilai));
        terapkan_mode(nilai);
    } else if (strcmp(jenis, "kodek") == 0) {
        char nilai[16] = {0};
        sd_json_teks(json, "nilai", nilai, sizeof(nilai));
        g_minta_h264 = strcmp(nilai, "h264") == 0;
    } else if (strcmp(jenis, "layar") == 0) {
        double indeks = 0;
        int kiri, atas, lebar, tinggi;
        sd_json_angka(json, "indeks", &indeks);
        sd_pilih_layar((int)indeks);
        sd_batas_tangkap(&kiri, &atas, &lebar, &tinggi);
        sd_atur_batas_layar(kiri, atas, lebar, tinggi);
    } else if (strcmp(jenis, "audio") == 0) {
        double nyala = 1;
        sd_json_angka(json, "nyala", &nyala);
        g_atur->audio_aktif = (int)nyala;
    } else if (strcmp(jenis, "virtual") == 0) {
        char nilai[16] = {0};
        double lebar = 1280, tinggi = 720;
        sd_json_teks(json, "nilai", nilai, sizeof(nilai));
        sd_json_angka(json, "lebar", &lebar);
        sd_json_angka(json, "tinggi", &tinggi);
        if (strcmp(nilai, "tambah") == 0) sd_virtual_tambah((int)lebar, (int)tinggi);
        else if (strcmp(nilai, "hapus") == 0) sd_virtual_hapus();
    } else if (strcmp(jenis, "cad") == 0) {
        /* Ctrl+Alt+Del tidak bisa disuntik dari sesi pengguna biasa. Kirim Ctrl+Shift+Esc. */
        sd_tombol_papan("ControlLeft", 1);
        sd_tombol_papan("ShiftLeft", 1);
        sd_tombol_papan("Escape", 1);
        sd_tombol_papan("Escape", 0);
        sd_tombol_papan("ShiftLeft", 0);
        sd_tombol_papan("ControlLeft", 0);
    }
}

static void layani_ws(SOCKET s)
{
    unsigned char *jpeg = NULL;
    size_t ukuran_jpeg = 0;
    unsigned char *bgra = NULL;
    int lebar, tinggi, langkah;
    DWORD terakhir = 0;
    DWORD hitung_fps = GetTickCount();
    int bingkai_detik = 0;
    DWORD batas_baca = 12;
    DWORD batas_kirim = 8000;
    short cuplik[4096];

    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&batas_baca, sizeof(batas_baca));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (char *)&batas_kirim, sizeof(batas_kirim));
    {
        BOOL nodelay = TRUE;
        int kirim_buf = 96 * 1024;
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char *)&nodelay, sizeof(nodelay));
        setsockopt(s, SOL_SOCKET, SO_SNDBUF, (char *)&kirim_buf, sizeof(kirim_buf));
    }
    InterlockedIncrement((LONG *)&g_status->klien_aktif);
    sd_tangkap_siapkan();
    g_kualitas_jalan = g_atur->kualitas_jpeg;
    g_minta_h264 = 0;
    g_video_terkirim_sesi = 0;
    {
        int kiri, atas, l, t;
        sd_batas_tangkap(&kiri, &atas, &l, &t);
        sd_atur_batas_layar(kiri, atas, l, t);
    }
    if (g_atur->audio_aktif) sd_audio_mulai();

    while (g_jalan) {
        unsigned char pesan[SD_MAKS_PESAN_WS];
        int opcode = 0;
        int n;
        DWORD sekarang = GetTickCount();
        int jeda = 1000 / (g_atur->fps_target > 0 ? g_atur->fps_target : 12);

        {
            int i;
            for (i = 0; i < 8; i++) sd_webrtc_layani();
        }
        n = ws_terima(s, pesan, sizeof(pesan) - 1, &opcode);
        if (n >= 0) {
            if (opcode == 8) break;
            if (opcode == 1) {
                pesan[n] = 0;
                if (strstr((char *)pesan, "\"ping\"")) {
                    ws_kirim(s, 1, pesan, n);
                } else if (strstr((char *)pesan, "webrtc-")) {
                    proses_webrtc(s, (char *)pesan);
                } else {
                    proses_pesan((char *)pesan);
                }
            } else if (opcode == 9) {
                ws_kirim(s, 10, pesan, n);
            }
        } else {
            int galat = WSAGetLastError();
            if (galat != WSAEWOULDBLOCK && galat != WSAETIMEDOUT) break;
        }

        if (sekarang - terakhir >= (DWORD)jeda) {
            unsigned char *paket;
            unsigned char kursor_paket[6];
            int kx = 0, ky = 0, ktampil = 0;
            DWORD mulai_kirim;
            if (!soket_siap_kirim(s)) {
                g_kirim_lambat++;
                terakhir = sekarang;
            } else {
            EnterCriticalSection(&g_kunci);
            if (sd_tangkap_bgra(&bgra, &lebar, &tinggi, &langkah) == 0) {
                unsigned char *sumber = bgra;
                int lebar_kirim = lebar;
                int tinggi_kirim = tinggi;
                int langkah_kirim = langkah;
                unsigned char *skala = NULL;
                if (g_skala_persen < 100) {
                    lebar_kirim = (lebar * g_skala_persen / 100) & ~1;
                    tinggi_kirim = (tinggi * g_skala_persen / 100) & ~1;
                    if (lebar_kirim < 16) lebar_kirim = 16;
                    if (tinggi_kirim < 16) tinggi_kirim = 16;
                    skala = (unsigned char *)malloc((size_t)lebar_kirim * (size_t)tinggi_kirim * 4);
                    if (skala && sd_skala_bgra(bgra, lebar, tinggi, langkah, skala, lebar_kirim, tinggi_kirim) == 0) {
                        sumber = skala;
                        langkah_kirim = lebar_kirim * 4;
                    }
                }
                if (g_minta_h264 && (!sd_h264_siap() || g_h264_lebar != lebar_kirim || g_h264_tinggi != tinggi_kirim)) {
                    sd_h264_siapkan(lebar_kirim, tinggi_kirim, g_atur->fps_target, 3500000);
                    g_h264_lebar = lebar_kirim;
                    g_h264_tinggi = tinggi_kirim;
                }
                mulai_kirim = GetTickCount();
                if (sd_tangkap_berubah() || g_video_terkirim_sesi == 0) {
                    int terkirim_h264 = 0;
                    if (g_minta_h264 && sd_h264_siap()) {
                        unsigned char *h264 = NULL;
                        size_t ukuran_h264 = 0;
                        int kunci = 0;
                        int rh = sd_h264_dari_bgra(sumber, lebar_kirim, tinggi_kirim, langkah_kirim, &h264, &ukuran_h264, &kunci);
                        if (rh == 0 && h264) {
                            if (g_minta_webrtc && sd_webrtc_siap_kirim()) {
                                sd_webrtc_kirim_h264(h264, (int)ukuran_h264, kunci);
                                g_status->byte_terkirim += ukuran_h264;
                                g_video_terkirim_sesi = 1;
                                terkirim_h264 = 1;
                                free(h264);
                                h264 = NULL;
                            }
                            if (h264) {
                                paket = (unsigned char *)malloc(ukuran_h264 + 8);
                                if (paket) {
                                    paket[0] = 4;
                                    paket[1] = (unsigned char)kunci;
                                    paket[2] = (unsigned char)(lebar_kirim >> 8);
                                    paket[3] = (unsigned char)lebar_kirim;
                                    paket[4] = (unsigned char)(tinggi_kirim >> 8);
                                    paket[5] = (unsigned char)tinggi_kirim;
                                    memcpy(paket + 6, h264, ukuran_h264);
                                    ws_kirim(s, 2, paket, (int)ukuran_h264 + 6);
                                    g_status->bingkai_terkirim++;
                                    g_status->byte_terkirim += ukuran_h264;
                                    g_video_terkirim_sesi++;
                                    free(paket);
                                    terkirim_h264 = 1;
                                }
                                free(h264);
                            }
                        } else if (rh == 1) {
                            terkirim_h264 = 1;
                            free(h264);
                        } else if (rh < 0) {
                            sd_h264_tutup();
                            g_minta_h264 = 0;
                        }
                    }
                    if (!terkirim_h264 &&
                        sd_jpeg_dari_bgra(sumber, lebar_kirim, tinggi_kirim, langkah_kirim, g_kualitas_jalan, &jpeg, &ukuran_jpeg) == 0) {
                        paket = (unsigned char *)malloc(ukuran_jpeg + 8);
                        if (paket) {
                            paket[0] = 1;
                            paket[1] = (unsigned char)(lebar_kirim >> 8);
                            paket[2] = (unsigned char)lebar_kirim;
                            paket[3] = (unsigned char)(tinggi_kirim >> 8);
                            paket[4] = (unsigned char)tinggi_kirim;
                            memcpy(paket + 5, jpeg, ukuran_jpeg);
                            ws_kirim(s, 2, paket, (int)ukuran_jpeg + 5);
                            g_status->bingkai_terkirim++;
                            g_status->byte_terkirim += ukuran_jpeg;
                            g_video_terkirim_sesi++;
                            free(paket);
                        }
                        free(jpeg);
                        jpeg = NULL;
                    }
                }
                g_status->lebar = lebar_kirim;
                g_status->tinggi = tinggi_kirim;
                if (sd_kursor_baca(&kx, &ky, &ktampil) == 0) {
                    if (g_skala_persen < 100 && lebar > 0 && tinggi > 0) {
                        kx = kx * lebar_kirim / lebar;
                        ky = ky * tinggi_kirim / tinggi;
                    }
                    kursor_paket[0] = 3;
                    kursor_paket[1] = (unsigned char)(kx >> 8);
                    kursor_paket[2] = (unsigned char)kx;
                    kursor_paket[3] = (unsigned char)(ky >> 8);
                    kursor_paket[4] = (unsigned char)ky;
                    kursor_paket[5] = (unsigned char)ktampil;
                    ws_kirim(s, 2, kursor_paket, 6);
                }
                if (GetTickCount() - mulai_kirim > 80) {
                    g_kirim_lambat++;
                    if (g_kualitas_jalan > 40) g_kualitas_jalan -= 6;
                    else if (g_skala_persen > 50) g_skala_persen = 50;
                } else if (g_kirim_lambat > 0) {
                    g_kirim_lambat--;
                    if (g_kirim_lambat == 0 && g_kualitas_jalan < g_atur->kualitas_jpeg) g_kualitas_jalan += 2;
                }
                free(skala);
                bingkai_detik++;
            }
            LeaveCriticalSection(&g_kunci);
            terakhir = sekarang;
            }
        }

        if (g_atur->audio_aktif) {
            int laju = 48000, kanal = 2;
            int dapat = sd_audio_ambil(cuplik, 4096, &laju, &kanal);
            if (dapat > 0) {
                unsigned char *paket = (unsigned char *)malloc((size_t)dapat * 2 + 6);
                if (paket) {
                    paket[0] = 2;
                    paket[1] = (unsigned char)(laju >> 8);
                    paket[2] = (unsigned char)laju;
                    paket[3] = (unsigned char)kanal;
                    memcpy(paket + 4, cuplik, (size_t)dapat * 2);
                    ws_kirim(s, 2, paket, dapat * 2 + 4);
                    free(paket);
                }
            }
        }

        if (sekarang - hitung_fps >= 1000) {
            g_status->fps_terukur = bingkai_detik;
            bingkai_detik = 0;
            hitung_fps = sekarang;
        }
        Sleep(2);
    }

    sd_h264_tutup();
    sd_webrtc_tutup();
    g_minta_webrtc = 0;
    sd_lepas_semua_tombol();
    InterlockedDecrement((LONG *)&g_status->klien_aktif);
}

static void json_aman(const char *masuk, char *keluar, size_t ukuran)
{
    size_t i = 0, o = 0;
    while (masuk[i] && o + 2 < ukuran) {
        if (masuk[i] == '\\' || masuk[i] == '"') keluar[o++] = '\\';
        else if (masuk[i] == '\n') {
            if (o + 3 >= ukuran) break;
            keluar[o++] = '\\';
            keluar[o++] = 'n';
            i++;
            continue;
        } else if (masuk[i] == '\r') {
            i++;
            continue;
        }
        keluar[o++] = masuk[i++];
    }
    keluar[o] = 0;
}

static void proses_webrtc(SOCKET s, const char *json)
{
    char jenis[32] = {0};
    char sdp[16384];
    char jawab[4096];
    char aman[8192];
    char pesan[9000];
    if (g_atur->lokal_sementara) {
        const char galat[] = "{\"jenis\":\"webrtc-galat\"}";
        ws_kirim(s, 1, (const unsigned char *)galat, sizeof(galat) - 1);
        return;
    }
    sd_json_teks(json, "jenis", jenis, sizeof(jenis));
    if (strcmp(jenis, "webrtc-tawar") == 0) {
        if (sd_json_teks(json, "sdp", sdp, sizeof(sdp)) != 0) return;
        {
            char ip[64] = "127.0.0.1";
            const char *awal = strstr(g_status->url_lan, "://");
            if (awal) {
                const char *titik;
                awal += 3;
                titik = strchr(awal, ':');
                if (titik && (size_t)(titik - awal) < sizeof(ip)) {
                    memcpy(ip, awal, (size_t)(titik - awal));
                    ip[titik - awal] = 0;
                }
            }
            sd_webrtc_atur_ip(ip);
            sd_webrtc_atur_ip_lokal("127.0.0.1");
        }
        if (sd_webrtc_jawab(sdp, jawab, sizeof(jawab)) != 0) {
            const char *galat = "{\"jenis\":\"webrtc-galat\"}";
            ws_kirim(s, 1, (const unsigned char *)galat, (int)strlen(galat));
            return;
        }
        json_aman(jawab, aman, sizeof(aman));
        snprintf(pesan, sizeof(pesan), "{\"jenis\":\"webrtc-jawab\",\"sdp\":\"%s\"}", aman);
        ws_kirim(s, 1, (unsigned char *)pesan, (int)strlen(pesan));
        g_minta_webrtc = 1;
        g_minta_h264 = 1;
    } else if (strcmp(jenis, "webrtc-ice") == 0) {
        char kandidat[512] = {0};
        if (sd_json_teks(json, "kandidat", kandidat, sizeof(kandidat)) == 0) {
            sd_webrtc_ice_jauh(kandidat);
        }
    }
}

static void jawab_status(SOCKET s)
{
    char json[2048];
    SdLayar layar[8];
    int n, i;
    int pakai;
    n = sd_daftar_layar(layar, 8);
    pakai = snprintf(json, sizeof(json),
        "{\"nama\":\"SnapDesk\",\"versi\":\"%s\",\"porto\":%d,\"klien\":%d,"
        "\"lebar\":%d,\"tinggi\":%d,\"fps\":%d,\"mode\":%d,\"kendali\":%d,\"webrtc\":%d,\"virtual\":%d,\"layar\":[",
        SNAPDESK_VERSI, g_atur->porto, g_status->klien_aktif,
        g_status->lebar, g_status->tinggi, g_status->fps_terukur,
        g_atur->mode_gambar, g_atur->izinkan_kendali, !g_atur->lokal_sementara, sd_virtual_aktif());
    for (i = 0; i < n; i++) {
        char nama[256];
        json_aman(layar[i].nama, nama, sizeof(nama));
        pakai += snprintf(json + pakai, sizeof(json) - (size_t)pakai,
            "%s{\"indeks\":%d,\"lebar\":%d,\"tinggi\":%d,\"nama\":\"%s\"}",
            i ? "," : "", layar[i].indeks, layar[i].lebar, layar[i].tinggi, nama);
    }
    snprintf(json + pakai, sizeof(json) - (size_t)pakai, "]}");
    kirim_http(s, 200, "application/json; charset=utf-8", NULL, json, (int)strlen(json));
}

static DWORD WINAPI layani_klien(LPVOID arg)
{
    SOCKET s = (SOCKET)(uintptr_t)arg;
    char req[16384];
    char metode[8] = {0}, jalur[512] = {0};
    char ip[64];
    DWORD batas_http = 5000;
    int n;

    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&batas_http, sizeof(batas_http));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (char *)&batas_http, sizeof(batas_http));
    n = baca_http(s, req, sizeof(req));
    if (n <= 0) { tutup_klien(s); return 0; }
    sscanf(req, "%7s %511s", metode, jalur);
    ip_klien(s, ip, sizeof(ip));
    if (!origin_sah(req)) {
        kirim_http(s, 403, "text/plain", NULL, "origin ditolak", 14);
        tutup_klien(s);
        return 0;
    }

    if (strcmp(metode, "GET") == 0 && strncmp(jalur, "/ws", 3) == 0) {
        const char *kunci = cari_header(req, "Sec-WebSocket-Key");
        char kunci_bersih[80] = {0};
        char terima[80];
        char jawab[256];
        int i = 0;
        if (!cookie_sah(req) || !kunci) {
            kirim_http(s, 401, "text/plain", NULL, "perlu masuk", 11);
            tutup_klien(s);
            return 0;
        }
        while (kunci[i] && kunci[i] != '\r' && i < 79) { kunci_bersih[i] = kunci[i]; i++; }
        sd_websocket_kunci(kunci_bersih, terima, sizeof(terima));
        snprintf(jawab, sizeof(jawab),
            "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
            "Connection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n", terima);
        kirim_semua(s, jawab, (int)strlen(jawab));
        layani_ws(s);
        tutup_klien(s);
        return 0;
    }

    if (strcmp(metode, "POST") == 0 && strcmp(jalur, "/api/masuk") == 0) {
        const char *tubuh = strstr(req, "\r\n\r\n");
        char kode[32] = {0};
        char ekstra[256];
        AcquireSRWLockShared(&kunci_pengaturan);
        SdPengaturan saat_masuk = *g_atur;
        ReleaseSRWLockShared(&kunci_pengaturan);
        if (ip_terkunci(ip) || !sd_kode_masih_berlaku(&saat_masuk)) {
            kirim_http(s, 429, "application/json", NULL, "{\"ok\":false,\"pesan\":\"coba lagi nanti\"}", 38);
            tutup_klien(s);
            return 0;
        }
        if (tubuh) {
            tubuh += 4;
            if (tubuh[0] == '{') sd_json_teks(tubuh, "kode", kode, sizeof(kode));
            else {
                const char *p = strstr(tubuh, "kode=");
                if (p) strncpy(kode, p + 5, sizeof(kode) - 1);
            }
        }
        if (sd_banding_aman(kode, saat_masuk.kode_akses)) {
            catat_berhasil(ip);
            snprintf(ekstra, sizeof(ekstra),
                "Set-Cookie: snapdesk=%s; HttpOnly; SameSite=Lax; Path=/\r\n", g_atur->token_sesi);
            kirim_http(s, 200, "application/json", ekstra, "{\"ok\":true}", 11);
        } else {
            catat_gagal(ip);
            kirim_http(s, 401, "application/json", NULL, "{\"ok\":false}", 12);
        }
        tutup_klien(s);
        return 0;
    }

    if (strcmp(jalur, "/api/status") == 0) {
        if (!cookie_sah(req)) kirim_http(s, 401, "application/json", NULL, "{\"ok\":false}", 12);
        else jawab_status(s);
        tutup_klien(s);
        return 0;
    }

    if (strcmp(jalur, "/api/papan") == 0) {
        char *teks = (char *)malloc(65537);
        if (!cookie_sah(req)) { kirim_http(s, 401, "text/plain", NULL, "auth", 4); tutup_klien(s); return 0; }
        if (!teks) { kirim_http(s, 500, "text/plain", NULL, "mem", 3); tutup_klien(s); return 0; }
        teks[0] = 0;
        if (strcmp(metode, "GET") == 0) {
            sd_papan_baca(teks, 65537);
            kirim_http(s, 200, "text/plain; charset=utf-8", NULL, teks, (int)strlen(teks));
        }
        free(teks);
        tutup_klien(s);
        return 0;
    }

    if (strncmp(jalur, "/api/berkas", 11) == 0) {
        char folder[MAX_PATH];
        char json[8192];
        char jenis[32] = "unduh";
        const char *jenis_q = strstr(jalur, "jenis=");
        if (!cookie_sah(req)) { kirim_http(s, 401, "text/plain", NULL, "auth", 4); tutup_klien(s); return 0; }
        if (jenis_q) url_urai(jenis_q + 6, jenis, sizeof(jenis));
        if (!jenis_folder_sah(jenis)) { kirim_http(s, 400, "text/plain", NULL, "jenis", 5); tutup_klien(s); return 0; }
        sd_folder_khusus(jenis, folder, sizeof(folder));
        if (strcmp(metode, "GET") == 0 && strstr(jalur, "unduhnama=")) {
            char nama[200] = {0};
            char path[MAX_PATH];
            unsigned char *data = NULL;
            size_t ukuran = 0;
            const char *p = strstr(jalur, "unduhnama=");
            url_urai(p + 10, nama, sizeof(nama));
            if (!sd_nama_aman(nama)) { kirim_http(s, 400, "text/plain", NULL, "nama", 4); tutup_klien(s); return 0; }
            snprintf(path, sizeof(path), "%s\\%s", folder, nama);
            if (sd_baca_berkas(path, &data, &ukuran) == 0) {
                kirim_http(s, 200, "application/octet-stream", NULL, (char *)data, (int)ukuran);
                free(data);
            } else kirim_http(s, 404, "text/plain", NULL, "hilang", 6);
        } else {
            sd_daftar_berkas_json(folder, json, sizeof(json));
            kirim_http(s, 200, "application/json; charset=utf-8", NULL, json, (int)strlen(json));
        }
        tutup_klien(s);
        return 0;
    }

    if (strcmp(metode, "POST") == 0 && strcmp(jalur, "/api/unggah") == 0) {
        const char *cl = cari_header(req, "Content-Length");
        const char *nama_h = cari_header(req, "X-Nama-Berkas");
        const char *jenis_h = cari_header(req, "X-Jenis-Folder");
        int panjang = cl ? atoi(cl) : 0;
        char nama[200] = {0};
        char jenis[32] = "unduh";
        char folder[MAX_PATH];
        unsigned char *data;
        int sudah = 0;
        const char *awal = strstr(req, "\r\n\r\n");
        if (!cookie_sah(req) || panjang <= 0 || panjang > 40 * 1024 * 1024 || !nama_h) {
            kirim_http(s, 400, "application/json", NULL, "{\"ok\":false}", 12);
            tutup_klien(s);
            return 0;
        }
        while (nama_h[sudah] && nama_h[sudah] != '\r' && sudah < 199) { nama[sudah] = nama_h[sudah]; sudah++; }
        nama[sudah] = 0;
        sudah = 0;
        if (jenis_h) while (jenis_h[sudah] && jenis_h[sudah] != '\r' && sudah < 31) { jenis[sudah] = jenis_h[sudah]; sudah++; }
        jenis[sudah] = 0;
        if (!sd_nama_aman(nama) || !jenis_folder_sah(jenis)) {
            kirim_http(s, 400, "application/json", NULL, "{\"ok\":false}", 12);
            tutup_klien(s);
            return 0;
        }
        data = (unsigned char *)malloc((size_t)panjang);
        if (!data) {
            kirim_http(s, 500, "application/json", NULL, "{\"ok\":false}", 12);
            tutup_klien(s);
            return 0;
        }
        sudah = 0;
        if (awal) {
            awal += 4;
            sudah = n - (int)(awal - req);
            if (sudah > panjang) sudah = panjang;
            memcpy(data, awal, (size_t)sudah);
        }
        while (sudah < panjang) {
            int k = recv(s, (char *)data + sudah, panjang - sudah, 0);
            if (k <= 0) break;
            sudah += k;
        }
        sd_folder_khusus(jenis, folder, sizeof(folder));
        if (sudah == panjang && sd_tulis_unggahan(folder, nama, data, (size_t)panjang) == 0)
            kirim_http(s, 200, "application/json", NULL, "{\"ok\":true}", 11);
        else
            kirim_http(s, 400, "application/json", NULL, "{\"ok\":false}", 12);
        free(data);
        tutup_klien(s);
        return 0;
    }

    if (strcmp(jalur, "/api/qr") == 0) {
        unsigned char modul[64 * 64];
        int sisi;
        char svg[24000];
        int x, y, pakai = 0;
        if (!cookie_sah(req)) { kirim_http(s, 401, "text/plain", NULL, "auth", 4); tutup_klien(s); return 0; }
        sisi = sd_qr_buat(g_status->url_lan, modul, 64);
        if (sisi < 0) { kirim_http(s, 500, "text/plain", NULL, "qr", 2); tutup_klien(s); return 0; }
        pakai += snprintf(svg + pakai, sizeof(svg) - (size_t)pakai,
            "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 %d %d' shape-rendering='crispEdges'>",
            sisi + 2, sisi + 2);
        pakai += snprintf(svg + pakai, sizeof(svg) - (size_t)pakai, "<rect width='100%%' height='100%%' fill='#F3EDE3'/>");
        for (y = 0; y < sisi; y++) {
            for (x = 0; x < sisi; x++) {
                if (modul[y * sisi + x]) {
                    pakai += snprintf(svg + pakai, sizeof(svg) - (size_t)pakai,
                        "<rect x='%d' y='%d' width='1' height='1' fill='#1C2430'/>", x + 1, y + 1);
                    if (pakai > 23000) break;
                }
            }
        }
        pakai += snprintf(svg + pakai, sizeof(svg) - (size_t)pakai, "</svg>");
        kirim_http(s, 200, "image/svg+xml", NULL, svg, pakai);
        tutup_klien(s);
        return 0;
    }

    if (strcmp(jalur, "/") == 0 || strcmp(jalur, "/index.html") == 0) {
        sajikan_berkas(s, cookie_sah(req) ? "penampil.html" : "masuk.html");
        tutup_klien(s);
        return 0;
    }

    if (jalur[0] == '/') {
        const char *rel = jalur + 1;
        if ((_stricmp(rel, "penampil.html") == 0 || _stricmp(rel, "penampil.js") == 0) && !cookie_sah(req)) {
            kirim_http(s, 401, "text/plain", NULL, "perlu masuk", 11);
        } else {
            sajikan_berkas(s, rel);
        }
    } else {
        kirim_http(s, 404, "text/plain", NULL, "tidak ada", 9);
    }
    tutup_klien(s);
    return 0;
}

static DWORD WINAPI utas_dengar(LPVOID arg)
{
    (void)arg;
    while (g_jalan) {
        SOCKET k = accept(g_dengar, NULL, NULL);
        HANDLE utas;
        if (k == INVALID_SOCKET) {
            if (!g_jalan) break;
            Sleep(20);
            continue;
        }
        if (InterlockedIncrement(&g_koneksi) > SD_MAKS_KONEKSI) {
            InterlockedDecrement(&g_koneksi);
            closesocket(k);
            continue;
        }
        utas = CreateThread(NULL, 0, layani_klien, (LPVOID)(uintptr_t)k, 0, NULL);
        if (!utas) {
            tutup_klien(k);
            continue;
        }
        CloseHandle(utas);
    }
    return 0;
}

static void cari_folder_web(void)
{
    char exe[MAX_PATH];
    char *garis;
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    garis = strrchr(exe, '\\');
    if (garis) *garis = 0;
    snprintf(g_folder_web, sizeof(g_folder_web), "%s\\web", exe);
    if (GetFileAttributesA(g_folder_web) != INVALID_FILE_ATTRIBUTES) return;
    snprintf(g_folder_web, sizeof(g_folder_web), "%s\\..\\web", exe);
    if (GetFileAttributesA(g_folder_web) != INVALID_FILE_ATTRIBUTES) return;
    snprintf(g_folder_web, sizeof(g_folder_web), "%s\\..\\..\\web", exe);
    if (GetFileAttributesA(g_folder_web) != INVALID_FILE_ATTRIBUTES) return;
    GetCurrentDirectoryA(MAX_PATH, g_folder_web);
    strcat(g_folder_web, "\\web");
}

void sd_isi_url(SdPengaturan *p, SdStatusLangsung *s)
{
    ULONG ukuran = 0;
    IP_ADAPTER_ADDRESSES *daftar = NULL, *a;
    snprintf(s->url_lokal, sizeof(s->url_lokal), "http://127.0.0.1:%d", p->porto);
    snprintf(s->url_lan, sizeof(s->url_lan), "http://127.0.0.1:%d", p->porto);
    if (p->lokal_sementara) return;
    GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST, NULL, NULL, &ukuran);
    daftar = (IP_ADAPTER_ADDRESSES *)malloc(ukuran);
    if (!daftar) return;
    if (GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST, NULL, daftar, &ukuran) == NO_ERROR) {
        for (a = daftar; a; a = a->Next) {
            IP_ADAPTER_UNICAST_ADDRESS *u;
            if (a->OperStatus != IfOperStatusUp) continue;
            if (a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
            for (u = a->FirstUnicastAddress; u; u = u->Next) {
                struct sockaddr_in *sin = (struct sockaddr_in *)u->Address.lpSockaddr;
                char ip[64];
                unsigned char *b = (unsigned char *)&sin->sin_addr;
                if (b[0] == 127 || (b[0] == 169 && b[1] == 254)) continue;
                sprintf(ip, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
                snprintf(s->url_lan, sizeof(s->url_lan), "http://%s:%d", ip, p->porto);
                free(daftar);
                return;
            }
        }
    }
    free(daftar);
}

int sd_peladen_mulai(SdPengaturan *pengaturan, SdStatusLangsung *status)
{
    WSADATA wsa;
    struct sockaddr_in addr;
    BOOL ya = TRUE;
    if (g_jalan) return 0;
    g_atur = pengaturan;
    g_status = status;
    InitializeCriticalSection(&g_kunci);
    WSAStartup(MAKEWORD(2, 2), &wsa);
    cari_folder_web();
    sd_isi_url(pengaturan, status);
    g_dengar = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    setsockopt(g_dengar, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (char *)&ya, sizeof(ya));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)pengaturan->porto);
    addr.sin_addr.s_addr = htonl(pengaturan->lokal_sementara ? INADDR_LOOPBACK : INADDR_ANY);
    if (bind(g_dengar, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        snprintf(status->pesan_galat, sizeof(status->pesan_galat),
                 "Port %d sedang dipakai. Tutup SnapDesk yang lain, lalu buka lagi.", pengaturan->porto);
        closesocket(g_dengar);
        return -1;
    }
    listen(g_dengar, 16);
    g_jalan = 1;
    g_utas = CreateThread(NULL, 0, utas_dengar, NULL, 0, NULL);
    sd_log("Peladen siap di %s", status->url_lan);
    return 0;
}

void sd_peladen_henti(void)
{
    g_jalan = 0;
    if (g_dengar != INVALID_SOCKET) {
        closesocket(g_dengar);
        g_dengar = INVALID_SOCKET;
    }
    if (g_utas) {
        WaitForSingleObject(g_utas, 2000);
        CloseHandle(g_utas);
        g_utas = NULL;
    }
    sd_audio_henti();
    sd_tangkap_tutup();
}

int sd_peladen_berjalan(void)
{
    return g_jalan;
}
