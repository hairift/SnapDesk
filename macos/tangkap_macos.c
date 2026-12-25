#include "../src/media/tangkap.h"

#include <CoreGraphics/CoreGraphics.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../pihak_ketiga/stb/stb_image_write.h"

static int g_lebar, g_tinggi;
static unsigned char *g_buf;
static unsigned char *g_jpeg;
static int g_tulis;

int sd_tangkap_siapkan(void)
{
    CGDirectDisplayID layar = CGMainDisplayID();
    g_lebar = (int)CGDisplayPixelsWide(layar);
    g_tinggi = (int)CGDisplayPixelsHigh(layar);
    g_buf = (unsigned char *)malloc((size_t)g_lebar * (size_t)g_tinggi * 4);
    return g_buf ? 0 : -1;
}

void sd_tangkap_tutup(void)
{
    free(g_buf); g_buf = NULL;
    free(g_jpeg); g_jpeg = NULL;
}

int sd_daftar_layar(SdLayar *daftar, int maks)
{
    if (maks < 1) return 0;
    if (!g_buf) sd_tangkap_siapkan();
    daftar[0].indeks = 0;
    daftar[0].lebar = g_lebar;
    daftar[0].tinggi = g_tinggi;
    strcpy(daftar[0].nama, "Utama");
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
    CGImageRef gambar;
    CGContextRef ctx;
    CGColorSpaceRef ruang;
    if (!g_buf && sd_tangkap_siapkan() != 0) return -1;
    gambar = CGDisplayCreateImage(CGMainDisplayID());
    if (!gambar) return -1;
    ruang = CGColorSpaceCreateDeviceRGB();
    ctx = CGBitmapContextCreate(g_buf, (size_t)g_lebar, (size_t)g_tinggi, 8, (size_t)g_lebar * 4,
                                ruang, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGContextDrawImage(ctx, CGRectMake(0, 0, g_lebar, g_tinggi), gambar);
    CGContextRelease(ctx);
    CGColorSpaceRelease(ruang);
    CGImageRelease(gambar);
    *piksel = g_buf;
    *lebar = g_lebar;
    *tinggi = g_tinggi;
    *langkah = g_lebar * 4;
    return 0;
}

static void tulis_jpeg(void *konteks, void *data, int ukuran)
{
    (void)konteks;
    memcpy(g_jpeg + g_tulis, data, (size_t)ukuran);
    g_tulis += ukuran;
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
    g_tulis = 0;
    stbi_write_jpg_to_func(tulis_jpeg, NULL, lebar, tinggi, 3, rgb, kualitas);
    free(rgb);
    *jpeg = (unsigned char *)malloc((size_t)g_tulis);
    memcpy(*jpeg, g_jpeg, (size_t)g_tulis);
    *ukuran_jpeg = (size_t)g_tulis;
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
