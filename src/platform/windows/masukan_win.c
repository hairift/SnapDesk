#include "../../masukan/masukan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdlib.h>

static int g_kiri = 0, g_atas = 0, g_lebar = 0, g_tinggi = 0;
static int g_tombol_turun[256];

void sd_atur_batas_layar(int kiri, int atas, int lebar, int tinggi)
{
    g_kiri = kiri;
    g_atas = atas;
    g_lebar = lebar > 0 ? lebar : GetSystemMetrics(SM_CXSCREEN);
    g_tinggi = tinggi > 0 ? tinggi : GetSystemMetrics(SM_CYSCREEN);
}

static void kirim_tetikus(DWORD bendera, DWORD data)
{
    INPUT in;
    memset(&in, 0, sizeof(in));
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = bendera;
    in.mi.mouseData = data;
    SendInput(1, &in, sizeof(INPUT));
}

void sd_gerak_tetikus(float nx, float ny)
{
    INPUT in;
    int x, y, vx, vy, vw, vh;
    if (nx < 0) nx = 0;
    if (ny < 0) ny = 0;
    if (nx > 1) nx = 1;
    if (ny > 1) ny = 1;
    if (g_lebar <= 0) sd_atur_batas_layar(0, 0, 0, 0);
    x = g_kiri + (int)(nx * (g_lebar - 1));
    y = g_atas + (int)(ny * (g_tinggi - 1));
    vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    memset(&in, 0, sizeof(in));
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
    in.mi.dx = (LONG)(((x - vx) * 65535) / (vw > 1 ? vw - 1 : 1));
    in.mi.dy = (LONG)(((y - vy) * 65535) / (vh > 1 ? vh - 1 : 1));
    SendInput(1, &in, sizeof(INPUT));
}

void sd_tombol_tetikus(int tombol, int turun)
{
    DWORD b = 0;
    if (tombol == 0) b = turun ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    else if (tombol == 1) b = turun ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;
    else if (tombol == 2) b = turun ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
    else if (tombol == 3) {
        kirim_tetikus(MOUSEEVENTF_XDOWN, XBUTTON1);
        if (!turun) kirim_tetikus(MOUSEEVENTF_XUP, XBUTTON1);
        return;
    } else if (tombol == 4) {
        kirim_tetikus(turun ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP, XBUTTON2);
        return;
    }
    if (b) kirim_tetikus(b, 0);
}

void sd_roda_tetikus(int dx, int dy)
{
    if (dy) kirim_tetikus(MOUSEEVENTF_WHEEL, (DWORD)dy);
    if (dx) kirim_tetikus(MOUSEEVENTF_HWHEEL, (DWORD)dx);
}

static WORD vk_dari_kode(const char *kode)
{
    if (!kode) return 0;
    if (strncmp(kode, "Key", 3) == 0 && kode[3] && !kode[4]) return (WORD)kode[3];
    if (strncmp(kode, "Digit", 5) == 0 && kode[5]) return (WORD)kode[5];
    if (strcmp(kode, "Enter") == 0) return VK_RETURN;
    if (strcmp(kode, "Escape") == 0) return VK_ESCAPE;
    if (strcmp(kode, "Backspace") == 0) return VK_BACK;
    if (strcmp(kode, "Tab") == 0) return VK_TAB;
    if (strcmp(kode, "Space") == 0) return VK_SPACE;
    if (strcmp(kode, "ShiftLeft") == 0 || strcmp(kode, "ShiftRight") == 0) return VK_SHIFT;
    if (strcmp(kode, "ControlLeft") == 0 || strcmp(kode, "ControlRight") == 0) return VK_CONTROL;
    if (strcmp(kode, "AltLeft") == 0 || strcmp(kode, "AltRight") == 0) return VK_MENU;
    if (strcmp(kode, "MetaLeft") == 0 || strcmp(kode, "MetaRight") == 0) return VK_LWIN;
    if (strcmp(kode, "ArrowLeft") == 0) return VK_LEFT;
    if (strcmp(kode, "ArrowRight") == 0) return VK_RIGHT;
    if (strcmp(kode, "ArrowUp") == 0) return VK_UP;
    if (strcmp(kode, "ArrowDown") == 0) return VK_DOWN;
    if (strcmp(kode, "Delete") == 0) return VK_DELETE;
    if (strcmp(kode, "Home") == 0) return VK_HOME;
    if (strcmp(kode, "End") == 0) return VK_END;
    if (strcmp(kode, "PageUp") == 0) return VK_PRIOR;
    if (strcmp(kode, "PageDown") == 0) return VK_NEXT;
    if (strcmp(kode, "CapsLock") == 0) return VK_CAPITAL;
    if (kode[0] == 'F' && kode[1] >= '1' && kode[1] <= '9') {
        int n = atoi(kode + 1);
        if (n >= 1 && n <= 24) return (WORD)(VK_F1 + n - 1);
    }
    if (strcmp(kode, "Minus") == 0) return VK_OEM_MINUS;
    if (strcmp(kode, "Equal") == 0) return VK_OEM_PLUS;
    if (strcmp(kode, "Comma") == 0) return VK_OEM_COMMA;
    if (strcmp(kode, "Period") == 0) return VK_OEM_PERIOD;
    if (strcmp(kode, "Slash") == 0) return VK_OEM_2;
    if (strcmp(kode, "Semicolon") == 0) return VK_OEM_1;
    if (strcmp(kode, "Quote") == 0) return VK_OEM_7;
    if (strcmp(kode, "BracketLeft") == 0) return VK_OEM_4;
    if (strcmp(kode, "BracketRight") == 0) return VK_OEM_6;
    if (strcmp(kode, "Backslash") == 0) return VK_OEM_5;
    if (strcmp(kode, "Backquote") == 0) return VK_OEM_3;
    if (strcmp(kode, "ContextMenu") == 0) return VK_APPS;
    if (strcmp(kode, "PrintScreen") == 0) return VK_SNAPSHOT;
    if (strcmp(kode, "Insert") == 0) return VK_INSERT;
    return 0;
}

void sd_tombol_papan(const char *kode, int turun)
{
    INPUT in;
    WORD vk = vk_dari_kode(kode);
    if (!vk) return;
    memset(&in, 0, sizeof(in));
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.dwFlags = turun ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof(INPUT));
    if (vk < 256) g_tombol_turun[vk] = turun;
}

void sd_teks_papan_ketik(const char *teks)
{
    /* Teks Unicode dari papan ketik lunak HP. */
    const unsigned char *p = (const unsigned char *)teks;
    while (*p) {
        unsigned int cp = *p;
        INPUT in[2];
        if (cp < 0x80) { p++; }
        else if ((cp & 0xE0) == 0xC0 && p[1]) { cp = ((cp & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((cp & 0xF0) == 0xE0 && p[1] && p[2]) {
            cp = ((cp & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3;
        } else { p++; continue; }
        memset(in, 0, sizeof(in));
        in[0].type = INPUT_KEYBOARD;
        in[0].ki.wScan = (WORD)cp;
        in[0].ki.dwFlags = KEYEVENTF_UNICODE;
        in[1] = in[0];
        in[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
        SendInput(2, in, sizeof(INPUT));
    }
}

void sd_lepas_semua_tombol(void)
{
    int i;
    INPUT in;
    for (i = 0; i < 256; i++) {
        if (!g_tombol_turun[i]) continue;
        memset(&in, 0, sizeof(in));
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = (WORD)i;
        in.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &in, sizeof(INPUT));
        g_tombol_turun[i] = 0;
    }
    kirim_tetikus(MOUSEEVENTF_LEFTUP, 0);
    kirim_tetikus(MOUSEEVENTF_RIGHTUP, 0);
    kirim_tetikus(MOUSEEVENTF_MIDDLEUP, 0);
}
