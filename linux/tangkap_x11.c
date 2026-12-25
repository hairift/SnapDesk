#include "../src/media/tangkap.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../pihak_ketiga/stb/stb_image_write.h"

static Display *g_d;
static int g_lebar, g_tinggi;
static unsigned char *g_buf;
static unsigned char *g_jpeg;
static int g_jpeg_kap;

int sd_tangkap_siapkan(void)
{
    if (g_d) return 0;
    g_d = XOpenDisplay(NULL);
    if (!g_d) return -1;
    g_lebar = DisplayWidth(g_d, DefaultScreen(g_d));
    g_tinggi = DisplayHeight(g_d, DefaultScreen(g_d));
    g_buf = (unsigned char *)malloc((size_t)g_lebar * (size_t)g_tinggi * 4);
    return g_buf ? 0 : -1;
}

void sd_tangkap_tutup(void)
{
    free(g_buf); g_buf = NULL;
    free(g_jpeg); g_jpeg = NULL;
    if (g_d) { XCloseDisplay(g_d); g_d = NULL; }
}

int sd_daftar_layar(SdLayar *daftar, int maks)
{
    if (maks < 1) return 0;
    if (!g_d) sd_tangkap_siapkan();
    daftar[0].indeks = 0;
    daftar[0].lebar = g_lebar;
    daftar[0].tinggi = g_tinggi;
    strcpy(daftar[0].nama, "X11");
    return 1;
}

int sd_pilih_layar(int indeks) { (void)indeks; return 0; }

void sd_batas_tangkap(int *kiri, int *atas, int *lebar, int *tinggi)
{
    if (kiri) *kiri = 0;
    if (atas) *atas = 0;
    if (lebar) *lebar = g_lebar;
    if (tinggi) *tinggi = g_tinggi;
}

int sd_tangkap_bgra(unsigned char **piksel, int *lebar, int *tinggi, int *langkah)
{
    XImage *img;
    int x, y;
    if (!g_d && sd_tangkap_siapkan() != 0) return -1;
    img = XGetImage(g_d, DefaultRootWindow(g_d), 0, 0, (unsigned)g_lebar, (unsigned)g_tinggi, AllPlanes, ZPixmap);
    if (!img) return -1;
    for (y = 0; y < g_tinggi; y++) {
        for (x = 0; x < g_lebar; x++) {
            unsigned long p = XGetPixel(img, x, y);
            unsigned char *d = g_buf + (y * g_lebar + x) * 4;
            d[0] = (unsigned char)(p & 0xFF);
            d[1] = (unsigned char)((p >> 8) & 0xFF);
            d[2] = (unsigned char)((p >> 16) & 0xFF);
            d[3] = 255;
        }
    }
    XDestroyImage(img);
    *piksel = g_buf;
    *lebar = g_lebar;
    *tinggi = g_tinggi;
    *langkah = g_lebar * 4;
    return 0;
}

static void tulis_jpeg(void *konteks, void *data, int ukuran)
{
    unsigned char **tumbuh = (unsigned char **)konteks;
    (void)tumbuh;
    memcpy(g_jpeg + g_jpeg_kap, data, (size_t)ukuran);
    g_jpeg_kap += ukuran;
}

int sd_jpeg_dari_bgra(const unsigned char *bgra, int lebar, int tinggi, int langkah,
                      int kualitas, unsigned char **jpeg, size_t *ukuran_jpeg)
{
    unsigned char *rgb = (unsigned char *)malloc((size_t)lebar * (size_t)tinggi * 3);
    int x, y;
    if (!rgb) return -1;
    for (y = 0; y < tinggi; y++) {
        for (x = 0; x < lebar; x++) {
            const unsigned char *s = bgra + y * langkah + x * 4;
            unsigned char *d = rgb + (y * lebar + x) * 3;
            d[0] = s[2]; d[1] = s[1]; d[2] = s[0];
        }
    }
    free(g_jpeg);
    g_jpeg = (unsigned char *)malloc((size_t)lebar * (size_t)tinggi * 3 + 1024);
    g_jpeg_kap = 0;
    stbi_write_jpg_to_func(tulis_jpeg, NULL, lebar, tinggi, 3, rgb, kualitas);
    free(rgb);
    *jpeg = (unsigned char *)malloc((size_t)g_jpeg_kap);
    memcpy(*jpeg, g_jpeg, (size_t)g_jpeg_kap);
    *ukuran_jpeg = (size_t)g_jpeg_kap;
    return 0;
}

int sd_tangkap_berubah(void) { return 1; }
int sd_tangkap_metode(void) { return 1; }
int sd_kursor_baca(int *x, int *y, int *tampil)
{
    if (x) *x = 0;
    if (y) *y = 0;
    if (tampil) *tampil = 0;
    return -1;
}
int sd_skala_bgra(const unsigned char *src, int lebar, int tinggi, int langkah,
                  unsigned char *dst, int lebar_baru, int tinggi_baru)
{
    (void)src; (void)lebar; (void)tinggi; (void)langkah;
    (void)dst; (void)lebar_baru; (void)tinggi_baru;
    return -1;
}
int sd_ukur_tangkap(char *laporan, size_t ukuran)
{
    (void)laporan; (void)ukuran;
    return -1;
}
