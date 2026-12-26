#include "../src/masukan/masukan.h"

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <string.h>
#include <stdlib.h>

static Display *g_d;
static int g_lebar = 1, g_tinggi = 1;

static Display *layar(void)
{
    if (!g_d) {
        g_d = XOpenDisplay(NULL);
        if (g_d) {
            g_lebar = DisplayWidth(g_d, DefaultScreen(g_d));
            g_tinggi = DisplayHeight(g_d, DefaultScreen(g_d));
        }
    }
    return g_d;
}

void sd_atur_batas_layar(int kiri, int atas, int lebar, int tinggi)
{
    (void)kiri; (void)atas;
    if (lebar > 0) g_lebar = lebar;
    if (tinggi > 0) g_tinggi = tinggi;
}

void sd_gerak_tetikus(float nx, float ny)
{
    Display *d = layar();
    if (!d) return;
    XTestFakeMotionEvent(d, -1, (int)(nx * (g_lebar - 1)), (int)(ny * (g_tinggi - 1)), CurrentTime);
    XFlush(d);
}

void sd_tombol_tetikus(int tombol, int turun)
{
    Display *d = layar();
    int b = tombol == 2 ? 3 : tombol == 1 ? 2 : 1;
    if (!d) return;
    XTestFakeButtonEvent(d, (unsigned)b, turun ? True : False, CurrentTime);
    XFlush(d);
}

void sd_roda_tetikus(int dx, int dy)
{
    Display *d = layar();
    int tombol = dy > 0 ? 4 : 5;
    (void)dx;
    if (!d) return;
    XTestFakeButtonEvent(d, (unsigned)tombol, True, CurrentTime);
    XTestFakeButtonEvent(d, (unsigned)tombol, False, CurrentTime);
    XFlush(d);
}

void sd_tombol_papan(const char *kode, int turun)
{
    Display *d = layar();
    KeySym sim = NoSymbol;
    if (!d || !kode) return;
    if (strncmp(kode, "Key", 3) == 0 && kode[3]) sim = (KeySym)kode[3];
    else if (strcmp(kode, "Enter") == 0) sim = XK_Return;
    else if (strcmp(kode, "Escape") == 0) sim = XK_Escape;
    else if (strcmp(kode, "Backspace") == 0) sim = XK_BackSpace;
    else if (strcmp(kode, "Tab") == 0) sim = XK_Tab;
    else if (strcmp(kode, "Space") == 0) sim = XK_space;
    if (sim == NoSymbol) return;
    XTestFakeKeyEvent(d, XKeysymToKeycode(d, sim), turun ? True : False, CurrentTime);
    XFlush(d);
}

void sd_teks_papan_ketik(const char *teks)
{
    (void)teks;
}

void sd_lepas_semua_tombol(void) {}
