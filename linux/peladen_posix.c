#include "../src/jaringan/peladen.h"
#include "../src/jaringan/sandi.h"
#include "../src/jaringan/jsonmini.h"
#include "../src/media/tangkap.h"
#include "../src/masukan/masukan.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

static SdPengaturan *g_atur;
static SdStatusLangsung *g_status;
static int g_dengar = -1;
static volatile int g_jalan = 0;

static const char *cari_header(const char *req, const char *nama)
{
    const char *p = req;
    const char *akhir = strstr(req, "\r\n\r\n");
    size_t n = strlen(nama);
    while (p && *p) {
        if (akhir && p >= akhir) break;
        if (strncasecmp(p, nama, n) == 0 && p[n] == ':') {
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
    const char *p;
    if (!c || !g_atur) return 0;
    p = c;
    c = NULL;
    while (p && *p && *p != '\r') {
        while (*p == ' ') p++;
        if (strncmp(p, "snapdesk=", 9) == 0) { c = p; break; }
        p = strchr(p, ';');
        if (p) p++;
    }
    if (!c) return 0;
    c += 9;
    while (c[i] && c[i] != ';' && c[i] != '\r' && i < 79) {
        nilai[i] = c[i];
        i++;
    }
    nilai[i] = 0;
    return sd_banding_aman(nilai, g_atur->token_sesi);
}

static void kirim_semua(int s, const char *data, int n)
{
    int t = 0;
    while (t < n) {
        int k = (int)send(s, data + t, (size_t)(n - t), 0);
        if (k <= 0) return;
        t += k;
    }
}

static void kirim_http(int s, int kode, const char *jenis, const char *tubuh, int n)
{
    char kepala[512];
    int h = snprintf(kepala, sizeof(kepala),
        "HTTP/1.1 %d OK\r\nContent-Type: %s\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",
        kode, jenis, n);
    kirim_semua(s, kepala, h);
    if (n) kirim_semua(s, tubuh, n);
}

static int ws_kirim(int s, const unsigned char *data, int n)
{
    unsigned char kepala[4];
    kepala[0] = 0x82;
    if (n < 126) {
        kepala[1] = (unsigned char)n;
        kirim_semua(s, (char *)kepala, 2);
    } else {
        kepala[1] = 126;
        kepala[2] = (unsigned char)(n >> 8);
        kepala[3] = (unsigned char)n;
        kirim_semua(s, (char *)kepala, 4);
    }
    kirim_semua(s, (char *)data, n);
    return 0;
}

static void *layani(void *arg)
{
    int s = (int)(intptr_t)arg;
    char req[8192];
    int n = (int)recv(s, req, sizeof(req) - 1, 0);
    char metode[8] = {0}, jalur[256] = {0};
    if (n <= 0) { close(s); return NULL; }
    req[n] = 0;
    sscanf(req, "%7s %255s", metode, jalur);

    if (strncmp(jalur, "/ws", 3) == 0) {
        char *k = strstr(req, "Sec-WebSocket-Key:");
        char kunci[80] = {0}, terima[80], jawab[256];
        int i = 0;
        unsigned char *bgra, *jpeg = NULL;
        size_t ukuran = 0;
        int lebar, tinggi, langkah;
        if (!cookie_sah(req) || !k) { close(s); return NULL; }
        k += 18;
        while (*k == ' ') k++;
        while (k[i] && k[i] != '\r' && i < 79) { kunci[i] = k[i]; i++; }
        sd_websocket_kunci(kunci, terima, sizeof(terima));
        snprintf(jawab, sizeof(jawab),
            "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n",
            terima);
        kirim_semua(s, jawab, (int)strlen(jawab));
        sd_tangkap_siapkan();
        while (g_jalan) {
            unsigned char paket_kepala[2];
            int r = (int)recv(s, paket_kepala, 2, MSG_DONTWAIT);
            if (r == 0) break;
            if (sd_tangkap_bgra(&bgra, &lebar, &tinggi, &langkah) == 0 &&
                sd_jpeg_dari_bgra(bgra, lebar, tinggi, langkah, g_atur->kualitas_jpeg, &jpeg, &ukuran) == 0) {
                unsigned char *paket = (unsigned char *)malloc(ukuran + 5);
                paket[0] = 1;
                paket[1] = (unsigned char)(lebar >> 8);
                paket[2] = (unsigned char)lebar;
                paket[3] = (unsigned char)(tinggi >> 8);
                paket[4] = (unsigned char)tinggi;
                memcpy(paket + 5, jpeg, ukuran);
                ws_kirim(s, paket, (int)ukuran + 5);
                free(paket);
                free(jpeg);
            }
            usleep(50000);
        }
        close(s);
        return NULL;
    }

    if (strcmp(jalur, "/api/masuk") == 0) {
        char *tubuh = strstr(req, "\r\n\r\n");
        char kode[32] = {0};
        if (tubuh) sd_json_teks(tubuh + 4, "kode", kode, sizeof(kode));
        if (sd_kode_masih_berlaku(g_atur) && sd_banding_aman(kode, g_atur->kode_akses)) {
            char jawab[256];
            int h = snprintf(jawab, sizeof(jawab),
                "HTTP/1.1 200 OK\r\nSet-Cookie: snapdesk=%s; HttpOnly; Path=/\r\nContent-Type: application/json\r\nContent-Length: 11\r\nConnection: close\r\n\r\n{\"ok\":true}",
                g_atur->token_sesi);
            kirim_semua(s, jawab, h);
        } else {
            kirim_http(s, 401, "application/json", "{\"ok\":false}", 12);
        }
        close(s);
        return NULL;
    }

    if (strcmp(jalur, "/") == 0) {
        const char *html = cookie_sah(req) ? "penampil.html" : "masuk.html";
        char path[512];
        FILE *f;
        long ukuran;
        char *isi;
        snprintf(path, sizeof(path), "web/%s", html);
        f = fopen(path, "rb");
        if (!f) { kirim_http(s, 404, "text/plain", "hilang", 6); close(s); return NULL; }
        fseek(f, 0, SEEK_END); ukuran = ftell(f); fseek(f, 0, SEEK_SET);
        isi = (char *)malloc((size_t)ukuran);
        fread(isi, 1, (size_t)ukuran, f);
        fclose(f);
        kirim_http(s, 200, "text/html; charset=utf-8", isi, (int)ukuran);
        free(isi);
        close(s);
        return NULL;
    }

    {
        char path[512];
        FILE *f;
        long ukuran;
        char *isi;
        {
            const char *rel = jalur[0] == '/' ? jalur + 1 : jalur;
            if (strstr(rel, "..")) { kirim_http(s, 404, "text/plain", "hilang", 6); close(s); return NULL; }
            if ((strcmp(rel, "penampil.html") == 0 || strcmp(rel, "penampil.js") == 0) && !cookie_sah(req)) {
                kirim_http(s, 401, "text/plain", "auth", 4);
                close(s);
                return NULL;
            }
            snprintf(path, sizeof(path), "web/%s", rel);
        }
        f = fopen(path, "rb");
        if (!f) { kirim_http(s, 404, "text/plain", "hilang", 6); close(s); return NULL; }
        fseek(f, 0, SEEK_END); ukuran = ftell(f); fseek(f, 0, SEEK_SET);
        isi = (char *)malloc((size_t)ukuran);
        fread(isi, 1, (size_t)ukuran, f);
        fclose(f);
        kirim_http(s, 200, "application/octet-stream", isi, (int)ukuran);
        free(isi);
    }
    close(s);
    return NULL;
}

static void *utas_dengar(void *arg)
{
    (void)arg;
    while (g_jalan) {
        int k = accept(g_dengar, NULL, NULL);
        pthread_t t;
        if (k < 0) continue;
        pthread_create(&t, NULL, layani, (void *)(intptr_t)k);
        pthread_detach(t);
    }
    return NULL;
}

void sd_isi_url(SdPengaturan *p, SdStatusLangsung *s)
{
    snprintf(s->url_lokal, sizeof(s->url_lokal), "http://127.0.0.1:%d", p->porto);
    snprintf(s->url_lan, sizeof(s->url_lan), "http://127.0.0.1:%d", p->porto);
}

int sd_peladen_mulai(SdPengaturan *pengaturan, SdStatusLangsung *status)
{
    struct sockaddr_in addr;
    pthread_t t;
    int ya = 1;
    g_atur = pengaturan;
    g_status = status;
    sd_isi_url(pengaturan, status);
    g_dengar = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(g_dengar, SOL_SOCKET, SO_REUSEADDR, &ya, sizeof(ya));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)pengaturan->porto);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(g_dengar, (struct sockaddr *)&addr, sizeof(addr)) != 0) return -1;
    listen(g_dengar, 16);
    g_jalan = 1;
    pthread_create(&t, NULL, utas_dengar, NULL);
    pthread_detach(t);
    sd_log("Peladen POSIX siap di porto %d", pengaturan->porto);
    (void)g_status;
    return 0;
}

void sd_peladen_henti(void)
{
    g_jalan = 0;
    if (g_dengar >= 0) close(g_dengar);
    sd_tangkap_tutup();
}

int sd_peladen_berjalan(void) { return g_jalan; }
