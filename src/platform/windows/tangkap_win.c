#include "../../media/tangkap.h"

#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

static int g_siap = 0;
static int g_indeks = 0;
static int g_kiri = 0, g_atas = 0, g_lebar = 0, g_tinggi = 0;
static unsigned char *g_buf = NULL;
static int g_kapasitas = 0;
static IWICImagingFactory *g_wic = NULL;
static int g_berubah = 1;
static int g_metode = 0;
static int g_dxgi_dicoba = 0;
static int g_ada_isi = 0;
static int g_virtual_aktif = 0;
static int g_virtual_lebar = 1280;
static int g_virtual_tinggi = 720;
static int g_fisik_jumlah = 0;
static unsigned char *g_skala = NULL;
static int g_skala_kapasitas = 0;
static void muat_virtual(void);

int sd_dxgi_siapkan(int kiri, int atas, int lebar, int tinggi);
void sd_dxgi_tutup(void);
int sd_dxgi_tangkap(unsigned char *tujuan, int lebar, int tinggi, int *berubah);

static SdLayar *g_daftar = NULL;
static int g_jumlah = 0;
static int g_maks = 0;
static int g_cari = 0;
static HMONITOR g_ketemu = NULL;

static BOOL CALLBACK kumpul_monitor(HMONITOR mon, HDC hdc, LPRECT rc, LPARAM lp)
{
    MONITORINFOEXA info;
    (void)hdc; (void)rc; (void)lp;
    if (!g_daftar || g_jumlah >= g_maks) return FALSE;
    info.cbSize = sizeof(info);
    GetMonitorInfoA(mon, (MONITORINFO *)&info);
    g_daftar[g_jumlah].indeks = g_jumlah;
    g_daftar[g_jumlah].lebar = info.rcMonitor.right - info.rcMonitor.left;
    g_daftar[g_jumlah].tinggi = info.rcMonitor.bottom - info.rcMonitor.top;
    {
        const char *mentah = info.szDevice;
        if (strncmp(mentah, "\\\\.\\DISPLAY", 11) == 0) {
            snprintf(g_daftar[g_jumlah].nama, sizeof(g_daftar[g_jumlah].nama), "Layar %s", mentah + 11);
        } else {
            while (*mentah == '\\') mentah++;
            strncpy(g_daftar[g_jumlah].nama, mentah, sizeof(g_daftar[g_jumlah].nama) - 1);
            g_daftar[g_jumlah].nama[sizeof(g_daftar[g_jumlah].nama) - 1] = 0;
        }
    }
    g_jumlah++;
    return TRUE;
}

static BOOL CALLBACK cari_monitor(HMONITOR mon, HDC hdc, LPRECT rc, LPARAM lp)
{
    (void)hdc; (void)rc; (void)lp;
    if (g_cari == g_indeks) {
        g_ketemu = mon;
        return FALSE;
    }
    g_cari++;
    return TRUE;
}

int sd_daftar_layar(SdLayar *daftar, int maks)
{
    g_daftar = daftar;
    g_jumlah = 0;
    g_maks = maks;
    muat_virtual();
    EnumDisplayMonitors(NULL, NULL, kumpul_monitor, 0);
    if (g_jumlah == 0) {
        daftar[0].indeks = 0;
        daftar[0].lebar = GetSystemMetrics(SM_CXSCREEN);
        daftar[0].tinggi = GetSystemMetrics(SM_CYSCREEN);
        strcpy(daftar[0].nama, "Utama");
        g_jumlah = 1;
    }
    g_fisik_jumlah = g_jumlah;
    if (g_virtual_aktif && g_jumlah < maks) {
        daftar[g_jumlah].indeks = g_jumlah;
        daftar[g_jumlah].lebar = g_virtual_lebar;
        daftar[g_jumlah].tinggi = g_virtual_tinggi;
        strcpy(daftar[g_jumlah].nama, "Layar virtual");
        g_jumlah++;
    }
    return g_jumlah;
}

static void jalur_virtual(char *keluar, size_t ukuran)
{
    char folder[512];
    sd_jalur_data(folder, sizeof(folder));
    snprintf(keluar, ukuran, "%s\\virtual.txt", folder);
}

static void simpan_virtual(void)
{
    char jalur[560];
    FILE *f;
    jalur_virtual(jalur, sizeof(jalur));
    f = fopen(jalur, "w");
    if (!f) return;
    fprintf(f, "aktif=%d\nlebar=%d\ntinggi=%d\n", g_virtual_aktif, g_virtual_lebar, g_virtual_tinggi);
    fclose(f);
}

static void muat_virtual(void)
{
    char jalur[560];
    char baris[64];
    FILE *f;
    jalur_virtual(jalur, sizeof(jalur));
    f = fopen(jalur, "r");
    if (!f) return;
    while (fgets(baris, sizeof(baris), f)) {
        if (strncmp(baris, "aktif=", 6) == 0) g_virtual_aktif = atoi(baris + 6);
        if (strncmp(baris, "lebar=", 6) == 0) g_virtual_lebar = atoi(baris + 6);
        if (strncmp(baris, "tinggi=", 7) == 0) g_virtual_tinggi = atoi(baris + 7);
    }
    fclose(f);
}

int sd_virtual_tambah(int lebar, int tinggi)
{
    if (lebar < 640) lebar = 640;
    if (tinggi < 360) tinggi = 360;
    if (lebar > 3840) lebar = 3840;
    if (tinggi > 2160) tinggi = 2160;
    g_virtual_lebar = lebar;
    g_virtual_tinggi = tinggi;
    g_virtual_aktif = 1;
    simpan_virtual();
    return 0;
}

int sd_virtual_hapus(void)
{
    g_virtual_aktif = 0;
    simpan_virtual();
    if (g_fisik_jumlah > 0 && g_indeks >= g_fisik_jumlah) sd_pilih_layar(0);
    return 0;
}

int sd_virtual_aktif(void)
{
    muat_virtual();
    return g_virtual_aktif;
}

int sd_virtual_indeks(void)
{
    return g_virtual_aktif ? g_fisik_jumlah : -1;
}

int sd_pilih_layar(int indeks)
{
    MONITORINFO info;
    SdLayar daftar[8];
    int n = sd_daftar_layar(daftar, 8);
    if (indeks < 0 || indeks >= n) indeks = 0;
    g_indeks = indeks;
    g_dxgi_dicoba = 0;
    g_cari = 0;
    g_ketemu = NULL;
    if (g_virtual_aktif && indeks == g_fisik_jumlah) {
        g_kiri = 0;
        g_atas = 0;
        g_lebar = GetSystemMetrics(SM_CXSCREEN);
        g_tinggi = GetSystemMetrics(SM_CYSCREEN);
        return 0;
    }
    EnumDisplayMonitors(NULL, NULL, cari_monitor, 0);
    if (g_ketemu) {
        info.cbSize = sizeof(info);
        GetMonitorInfoA(g_ketemu, &info);
        g_kiri = info.rcMonitor.left;
        g_atas = info.rcMonitor.top;
        g_lebar = info.rcMonitor.right - info.rcMonitor.left;
        g_tinggi = info.rcMonitor.bottom - info.rcMonitor.top;
    } else {
        g_kiri = 0;
        g_atas = 0;
        g_lebar = GetSystemMetrics(SM_CXSCREEN);
        g_tinggi = GetSystemMetrics(SM_CYSCREEN);
    }
    return 0;
}

int sd_tangkap_siapkan(void)
{
    HRESULT hr;
    if (g_siap) return 0;
    sd_dpi_siapkan();
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    hr = CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                          &IID_IWICImagingFactory, (void **)&g_wic);
    if (FAILED(hr)) return -1;
    sd_pilih_layar(0);
    g_siap = 1;
    return 0;
}

void sd_tangkap_tutup(void)
{
    sd_dxgi_tutup();
    if (g_wic) { g_wic->lpVtbl->Release(g_wic); g_wic = NULL; }
    free(g_buf);
    g_buf = NULL;
    free(g_skala);
    g_skala = NULL;
    g_skala_kapasitas = 0;
    g_siap = 0;
    g_dxgi_dicoba = 0;
}

void sd_batas_tangkap(int *kiri, int *atas, int *lebar, int *tinggi)
{
    if (kiri) *kiri = g_kiri;
    if (atas) *atas = g_atas;
    if (lebar) *lebar = g_lebar;
    if (tinggi) *tinggi = g_tinggi;
}

int sd_tangkap_berubah(void)
{
    return g_berubah;
}

int sd_tangkap_metode(void)
{
    return g_metode;
}

int sd_kursor_baca(int *x, int *y, int *tampil)
{
    CURSORINFO kursor;
    kursor.cbSize = sizeof(kursor);
    if (!GetCursorInfo(&kursor)) return -1;
    if (x) *x = kursor.ptScreenPos.x - g_kiri;
    if (y) *y = kursor.ptScreenPos.y - g_atas;
    if (g_virtual_aktif && g_indeks == g_fisik_jumlah && g_lebar > 0 && g_tinggi > 0) {
        if (x) *x = (*x) * g_virtual_lebar / g_lebar;
        if (y) *y = (*y) * g_virtual_tinggi / g_tinggi;
    }
    if (tampil) *tampil = (kursor.flags & CURSOR_SHOWING) ? 1 : 0;
    return 0;
}

int sd_skala_bgra(const unsigned char *src, int lebar, int tinggi, int langkah,
                  unsigned char *dst, int lebar_baru, int tinggi_baru)
{
    int x, y;
    if (!src || !dst || lebar <= 0 || tinggi <= 0 || lebar_baru <= 0 || tinggi_baru <= 0) return -1;
    for (y = 0; y < tinggi_baru; y++) {
        int sy = y * tinggi / tinggi_baru;
        const unsigned char *baris = src + sy * langkah;
        unsigned char *keluar = dst + y * lebar_baru * 4;
        for (x = 0; x < lebar_baru; x++) {
            int sx = x * lebar / lebar_baru;
            memcpy(keluar + x * 4, baris + sx * 4, 4);
        }
    }
    return 0;
}

static int tangkap_gdi(void)
{
    HDC layar, mem;
    HBITMAP bmp, lama;
    BITMAPINFO bi;

    layar = GetDC(NULL);
    mem = CreateCompatibleDC(layar);
    bmp = CreateCompatibleBitmap(layar, g_lebar, g_tinggi);
    lama = (HBITMAP)SelectObject(mem, bmp);
    BitBlt(mem, 0, 0, g_lebar, g_tinggi, layar, g_kiri, g_atas, SRCCOPY | CAPTUREBLT);

    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = g_lebar;
    bi.bmiHeader.biHeight = -g_tinggi;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    GetDIBits(mem, bmp, 0, (UINT)g_tinggi, g_buf, &bi, DIB_RGB_COLORS);

    SelectObject(mem, lama);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(NULL, layar);
    g_metode = 1;
    g_berubah = 1;
    g_ada_isi = 1;
    return 0;
}

int sd_tangkap_bgra(unsigned char **piksel, int *lebar, int *tinggi, int *langkah)
{
    int perlu;
    int berubah = 1;

    if (!g_siap && sd_tangkap_siapkan() != 0) return -1;
    if (g_lebar <= 0 || g_tinggi <= 0) sd_pilih_layar(g_indeks);

    perlu = g_lebar * g_tinggi * 4;
    if (perlu > g_kapasitas) {
        unsigned char *baru = (unsigned char *)realloc(g_buf, (size_t)perlu);
        if (!baru) return -1;
        g_buf = baru;
        g_kapasitas = perlu;
    }

    if (!g_dxgi_dicoba) {
        g_dxgi_dicoba = 1;
        if (sd_dxgi_siapkan(g_kiri, g_atas, g_lebar, g_tinggi) != 0) g_metode = 1;
    }
    if (g_metode != 1 && sd_dxgi_tangkap(g_buf, g_lebar, g_tinggi, &berubah) == 0) {
        g_metode = 2;
        g_berubah = berubah;
        if (!g_ada_isi) {
            if (tangkap_gdi() != 0) return -1;
            g_metode = 2;
        } else if (berubah) {
            g_ada_isi = 1;
        }
    } else if (tangkap_gdi() != 0) {
        return -1;
    }

    if (g_virtual_aktif && g_indeks == g_fisik_jumlah) {
        int perlu_skala = g_virtual_lebar * g_virtual_tinggi * 4;
        if (perlu_skala > g_skala_kapasitas) {
            unsigned char *baru = (unsigned char *)realloc(g_skala, (size_t)perlu_skala);
            if (!baru) return -1;
            g_skala = baru;
            g_skala_kapasitas = perlu_skala;
        }
        if (sd_skala_bgra(g_buf, g_lebar, g_tinggi, g_lebar * 4, g_skala, g_virtual_lebar, g_virtual_tinggi) != 0) {
            return -1;
        }
        *piksel = g_skala;
        *lebar = g_virtual_lebar;
        *tinggi = g_virtual_tinggi;
        *langkah = g_virtual_lebar * 4;
        return 0;
    }

    *piksel = g_buf;
    *lebar = g_lebar;
    *tinggi = g_tinggi;
    *langkah = g_lebar * 4;
    return 0;
}

int sd_ukur_tangkap(char *laporan, size_t ukuran)
{
    unsigned char *piksel = NULL;
    int lebar = 0, tinggi = 0, langkah = 0;
    int i;
    LARGE_INTEGER frek, a, b;
    double gdi_ms = 0, dxgi_ms = 0;
    int dxgi_ok = 0;

    if (sd_tangkap_siapkan() != 0) return -1;
    QueryPerformanceFrequency(&frek);

    g_metode = 1;
    g_dxgi_dicoba = 1;
    sd_dxgi_tutup();
    QueryPerformanceCounter(&a);
    for (i = 0; i < 20; i++) {
        if (sd_tangkap_bgra(&piksel, &lebar, &tinggi, &langkah) != 0) return -1;
    }
    QueryPerformanceCounter(&b);
    gdi_ms = (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)frek.QuadPart / 20.0;

    g_dxgi_dicoba = 0;
    g_metode = 0;
    QueryPerformanceCounter(&a);
    for (i = 0; i < 20; i++) {
        if (sd_tangkap_bgra(&piksel, &lebar, &tinggi, &langkah) != 0) return -1;
    }
    QueryPerformanceCounter(&b);
    dxgi_ms = (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)frek.QuadPart / 20.0;
    dxgi_ok = sd_tangkap_metode() == 2;

    snprintf(laporan, ukuran,
        "lebar=%d\ntinggi=%d\ngdi_ms=%.2f\ndxgi_ms=%.2f\ndxgi=%s\nmetode=%s\n",
        lebar, tinggi, gdi_ms, dxgi_ms, dxgi_ok ? "ya" : "tidak",
        sd_tangkap_metode() == 2 ? "dxgi" : "gdi");
    return 0;
}

int sd_jpeg_dari_bgra(const unsigned char *bgra, int lebar, int tinggi, int langkah,
                      int kualitas, unsigned char **jpeg, size_t *ukuran_jpeg)
{
    IWICBitmap *bitmap = NULL;
    IWICBitmapEncoder *encoder = NULL;
    IWICBitmapFrameEncode *bingkai = NULL;
    IWICStream *aliran = NULL;
    IPropertyBag2 *properti = NULL;
    IStream *stm = NULL;
    HGLOBAL mem = NULL;
    HRESULT hr;
    UINT ukuran = 0;
    void *terkunci = NULL;
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    unsigned char *bgr = NULL;
    int x, y;

    if (!g_wic) return -1;
    if (kualitas < 30) kualitas = 30;
    if (kualitas > 95) kualitas = 95;

    bgr = (unsigned char *)malloc((size_t)lebar * (size_t)tinggi * 3);
    if (!bgr) return -1;
    for (y = 0; y < tinggi; y++) {
        const unsigned char *src = bgra + y * langkah;
        unsigned char *dst = bgr + y * lebar * 3;
        for (x = 0; x < lebar; x++) {
            dst[x * 3 + 0] = src[x * 4 + 0];
            dst[x * 3 + 1] = src[x * 4 + 1];
            dst[x * 3 + 2] = src[x * 4 + 2];
        }
    }

    hr = g_wic->lpVtbl->CreateBitmapFromMemory(g_wic, (UINT)lebar, (UINT)tinggi,
        &GUID_WICPixelFormat24bppBGR, (UINT)(lebar * 3), (UINT)(lebar * tinggi * 3), bgr, &bitmap);
    free(bgr);
    if (FAILED(hr)) return -1;

    hr = CreateStreamOnHGlobal(NULL, TRUE, &stm);
    if (FAILED(hr)) { bitmap->lpVtbl->Release(bitmap); return -1; }
    hr = g_wic->lpVtbl->CreateStream(g_wic, &aliran);
    if (SUCCEEDED(hr)) hr = aliran->lpVtbl->InitializeFromIStream(aliran, stm);
    if (FAILED(hr)) {
        stm->lpVtbl->Release(stm);
        bitmap->lpVtbl->Release(bitmap);
        return -1;
    }

    hr = g_wic->lpVtbl->CreateEncoder(g_wic, &GUID_ContainerFormatJpeg, NULL, &encoder);
    if (SUCCEEDED(hr)) hr = encoder->lpVtbl->Initialize(encoder, (IStream *)aliran, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = encoder->lpVtbl->CreateNewFrame(encoder, &bingkai, &properti);
    if (SUCCEEDED(hr) && properti) {
        PROPBAG2 opsi;
        VARIANT nilai;
        memset(&opsi, 0, sizeof(opsi));
        opsi.pstrName = L"ImageQuality";
        VariantInit(&nilai);
        nilai.vt = VT_R4;
        nilai.fltVal = (float)kualitas / 100.0f;
        properti->lpVtbl->Write(properti, 1, &opsi, &nilai);
    }
    if (SUCCEEDED(hr)) hr = bingkai->lpVtbl->Initialize(bingkai, properti);
    if (SUCCEEDED(hr)) hr = bingkai->lpVtbl->SetSize(bingkai, (UINT)lebar, (UINT)tinggi);
    if (SUCCEEDED(hr)) hr = bingkai->lpVtbl->SetPixelFormat(bingkai, &format);
    if (SUCCEEDED(hr)) hr = bingkai->lpVtbl->WriteSource(bingkai, (IWICBitmapSource *)bitmap, NULL);
    if (SUCCEEDED(hr)) hr = bingkai->lpVtbl->Commit(bingkai);
    if (SUCCEEDED(hr)) hr = encoder->lpVtbl->Commit(encoder);

    if (SUCCEEDED(hr)) {
        GetHGlobalFromStream(stm, &mem);
        ukuran = (UINT)GlobalSize(mem);
        terkunci = GlobalLock(mem);
        *jpeg = (unsigned char *)malloc(ukuran);
        if (*jpeg && terkunci) {
            memcpy(*jpeg, terkunci, ukuran);
            *ukuran_jpeg = ukuran;
            hr = S_OK;
        } else {
            hr = E_FAIL;
        }
        if (terkunci) GlobalUnlock(mem);
    }

    if (properti) properti->lpVtbl->Release(properti);
    if (bingkai) bingkai->lpVtbl->Release(bingkai);
    if (encoder) encoder->lpVtbl->Release(encoder);
    if (aliran) aliran->lpVtbl->Release(aliran);
    stm->lpVtbl->Release(stm);
    bitmap->lpVtbl->Release(bitmap);
    return SUCCEEDED(hr) ? 0 : -1;
}
