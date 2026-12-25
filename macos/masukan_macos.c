#include "../src/masukan/masukan.h"

#include <ApplicationServices/ApplicationServices.h>
#include <string.h>

static int g_lebar = 1, g_tinggi = 1;

void sd_atur_batas_layar(int kiri, int atas, int lebar, int tinggi)
{
    (void)kiri; (void)atas;
    if (lebar > 0) g_lebar = lebar;
    if (tinggi > 0) g_tinggi = tinggi;
}

void sd_gerak_tetikus(float nx, float ny)
{
    CGEventRef e = CGEventCreateMouseEvent(NULL, kCGEventMouseMoved,
        CGPointMake(nx * g_lebar, ny * g_tinggi), kCGMouseButtonLeft);
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
}

void sd_tombol_tetikus(int tombol, int turun)
{
    CGEventType jenis = turun ? kCGEventLeftMouseDown : kCGEventLeftMouseUp;
    CGMouseButton b = kCGMouseButtonLeft;
    CGEventRef e;
    if (tombol == 2) {
        jenis = turun ? kCGEventRightMouseDown : kCGEventRightMouseUp;
        b = kCGMouseButtonRight;
    }
    e = CGEventCreateMouseEvent(NULL, jenis, CGPointMake(0, 0), b);
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
}

void sd_roda_tetikus(int dx, int dy)
{
    CGEventRef e = CGEventCreateScrollWheelEvent(NULL, kCGScrollEventUnitPixel, 2, dy, dx);
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
}

void sd_tombol_papan(const char *kode, int turun)
{
    CGKeyCode vk = 0;
    CGEventRef e;
    if (!kode) return;
    if (strcmp(kode, "Enter") == 0) vk = 36;
    else if (strcmp(kode, "Escape") == 0) vk = 53;
    else if (strcmp(kode, "Space") == 0) vk = 49;
    e = CGEventCreateKeyboardEvent(NULL, vk, turun ? true : false);
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
}

void sd_teks_papan_ketik(const char *teks) { (void)teks; }
void sd_lepas_semua_tombol(void) {}
