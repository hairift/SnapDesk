#include "../../sesi/papan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

int sd_papan_baca(char *keluar, size_t ukuran)
{
    HANDLE data;
    wchar_t *lebar;
    int n;
    if (!OpenClipboard(NULL)) return -1;
    data = GetClipboardData(CF_UNICODETEXT);
    if (!data) { CloseClipboard(); keluar[0] = 0; return 0; }
    lebar = (wchar_t *)GlobalLock(data);
    if (!lebar) { CloseClipboard(); return -1; }
    n = WideCharToMultiByte(CP_UTF8, 0, lebar, -1, keluar, (int)ukuran, NULL, NULL);
    GlobalUnlock(data);
    CloseClipboard();
    return n > 0 ? 0 : -1;
}

int sd_papan_tulis(const char *teks)
{
    int n;
    HGLOBAL mem;
    wchar_t *lebar;
    if (!teks) return -1;
    n = MultiByteToWideChar(CP_UTF8, 0, teks, -1, NULL, 0);
    mem = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)n * sizeof(wchar_t));
    if (!mem) return -1;
    lebar = (wchar_t *)GlobalLock(mem);
    MultiByteToWideChar(CP_UTF8, 0, teks, -1, lebar, n);
    GlobalUnlock(mem);
    if (!OpenClipboard(NULL)) { GlobalFree(mem); return -1; }
    EmptyClipboard();
    SetClipboardData(CF_UNICODETEXT, mem);
    CloseClipboard();
    return 0;
}
