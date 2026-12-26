#include "../../panel/panel.h"
#include "../../jaringan/peladen.h"
#include "../../jaringan/qr.h"
#include "../../jaringan/wol.h"
#include "resource.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

#define ID_SALIN_URL 102
#define ID_SALIN_KODE 107
#define ID_PUTAR 108
#define ID_BUKA 103
#define ID_BANGUN 104
#define ID_KELUAR 105
#define ID_AUTOSTART 106
#define ID_TRAY 200
#define ID_TRAY_TAMPIL 201
#define ID_TRAY_BUKA 202
#define ID_TRAY_KELUAR 203
#define WM_TRAY (WM_APP + 1)

static SdPengaturan *g_atur;
static SdStatusLangsung *g_status;
static HWND g_jendela;
static NOTIFYICONDATAA g_baki;
static unsigned char g_modul[64 * 64];
static int g_sisi_qr = 0;
static HBITMAP g_qr_bitmap = NULL;
static int g_qr_bitmap_px = 0;
static HFONT g_judul, g_teks, g_kecil, g_kode;
static HICON g_ikon, g_ikon_kecil;
static int g_dpi = 96;
static int g_terakhir_klien = -1;
static int g_terakhir_fps = -1;
static int g_terakhir_lebar = -1;
static int g_terakhir_tinggi = -1;
static int g_sisa_putar_kode = 60;
#define SD_PANEL_PUTAR_KODE_DETIK 60

static COLORREF WARNA_KERTAS = RGB(255, 255, 255);
static COLORREF WARNA_TINTA = RGB(15, 44, 47);
static COLORREF WARNA_TOSKA = RGB(0, 103, 95);
static COLORREF WARNA_REDAM = RGB(67, 94, 97);
static COLORREF WARNA_GARIS = RGB(198, 220, 217);
static COLORREF WARNA_KARTU = RGB(241, 248, 247);

static int px(int nilai)
{
    return MulDiv(nilai, g_dpi, 96);
}

static void gambar_qr(HDC hdc, int x, int y, int ukuran);

static void muat_qr(void)
{
    int dalam = px(216);
    HDC layar, mem;
    HBITMAP lama;
    HBRUSH kertas;
    RECT kotak;
    g_sisi_qr = sd_qr_buat(g_status->url_lan, g_modul, 64);
    if (g_qr_bitmap) {
        DeleteObject(g_qr_bitmap);
        g_qr_bitmap = NULL;
        g_qr_bitmap_px = 0;
    }
    if (g_sisi_qr <= 0 || dalam < 8) return;
    layar = GetDC(NULL);
    if (!layar) return;
    mem = CreateCompatibleDC(layar);
    if (mem) g_qr_bitmap = CreateCompatibleBitmap(layar, dalam, dalam);
    ReleaseDC(NULL, layar);
    if (!mem) return;
    if (!g_qr_bitmap) {
        DeleteDC(mem);
        return;
    }
    lama = (HBITMAP)SelectObject(mem, g_qr_bitmap);
    kertas = CreateSolidBrush(WARNA_KERTAS);
    kotak.left = 0;
    kotak.top = 0;
    kotak.right = dalam;
    kotak.bottom = dalam;
    FillRect(mem, &kotak, kertas);
    DeleteObject(kertas);
    gambar_qr(mem, 0, 0, dalam);
    SelectObject(mem, lama);
    DeleteDC(mem);
    g_qr_bitmap_px = dalam;
}

static int area_kena(const RECT *target, const RECT *clip)
{
    RECT potong;
    return IntersectRect(&potong, target, clip);
}

static void salin_qr_ke(HDC hdc, int x, int y, int ukuran)
{
    HDC mem;
    HGDIOBJ lama;
    if (g_qr_bitmap && g_qr_bitmap_px > 0) {
        mem = CreateCompatibleDC(hdc);
        lama = SelectObject(mem, g_qr_bitmap);
        SetStretchBltMode(hdc, HALFTONE);
        StretchBlt(hdc, x, y, ukuran, ukuran, mem, 0, 0, g_qr_bitmap_px, g_qr_bitmap_px, SRCCOPY);
        SelectObject(mem, lama);
        DeleteDC(mem);
        return;
    }
    gambar_qr(hdc, x, y, ukuran);
}

static void region_qr(RECT *keluar)
{
    int qr_ukuran = px(236);
    keluar->left = px(44);
    keluar->top = px(108);
    keluar->right = keluar->left + qr_ukuran;
    keluar->bottom = keluar->top + qr_ukuran;
}

static void region_kode_aktif(RECT *keluar)
{
    keluar->left = px(320);
    keluar->top = px(208);
    keluar->right = px(620);
    keluar->bottom = px(332);
}

static void region_status_sesi(RECT *keluar)
{
    keluar->left = px(320);
    keluar->top = px(332);
    keluar->right = px(620);
    keluar->bottom = px(372);
}

static void putar_kode_panel(HWND hwnd)
{
    sd_peladen_ganti_kode();
    g_sisa_putar_kode = SD_PANEL_PUTAR_KODE_DETIK;
    {
        RECT kode;
        region_kode_aktif(&kode);
        InvalidateRect(hwnd, &kode, FALSE);
    }
}

static void gambar_qr(HDC hdc, int x, int y, int ukuran)
{
    int i, j, sel, sisi_dalam, asal_x, asal_y;
    HBRUSH tinta = CreateSolidBrush(WARNA_TINTA);
    HBRUSH kertas = CreateSolidBrush(WARNA_KERTAS);
    RECT kotak = {x, y, x + ukuran, y + ukuran};
    FillRect(hdc, &kotak, kertas);
    if (g_sisi_qr <= 0) {
        DeleteObject(tinta);
        DeleteObject(kertas);
        return;
    }
    sel = ukuran / (g_sisi_qr + 8);
    if (sel < 2) sel = 2;
    sisi_dalam = sel * g_sisi_qr;
    asal_x = x + (ukuran - sisi_dalam) / 2;
    asal_y = y + (ukuran - sisi_dalam) / 2;
    for (j = 0; j < g_sisi_qr; j++) {
        for (i = 0; i < g_sisi_qr; i++) {
            RECT m;
            if (!g_modul[j * g_sisi_qr + i]) continue;
            m.left = asal_x + i * sel;
            m.top = asal_y + j * sel;
            m.right = m.left + sel;
            m.bottom = m.top + sel;
            FillRect(hdc, &m, tinta);
        }
    }
    DeleteObject(tinta);
    DeleteObject(kertas);
}

static void isi_bulat(HDC hdc, RECT kotak, int radius, COLORREF isi, COLORREF garis)
{
    HBRUSH kuas = CreateSolidBrush(isi);
    HPEN pena = CreatePen(PS_SOLID, 1, garis);
    HGDIOBJ kuas_lama = SelectObject(hdc, kuas);
    HGDIOBJ pena_lama = SelectObject(hdc, pena);
    RoundRect(hdc, kotak.left, kotak.top, kotak.right, kotak.bottom, radius, radius);
    SelectObject(hdc, kuas_lama);
    SelectObject(hdc, pena_lama);
    DeleteObject(kuas);
    DeleteObject(pena);
}

static void salin_teks(const char *teks)
{
    size_t n = strlen(teks) + 1;
    HGLOBAL mem;
    if (!OpenClipboard(g_jendela)) return;
    EmptyClipboard();
    mem = GlobalAlloc(GMEM_MOVEABLE, n);
    memcpy(GlobalLock(mem), teks, n);
    GlobalUnlock(mem);
    SetClipboardData(CF_TEXT, mem);
    CloseClipboard();
}

static void buat_huruf(void)
{
    if (g_judul) DeleteObject(g_judul);
    if (g_teks) DeleteObject(g_teks);
    if (g_kecil) DeleteObject(g_kecil);
    if (g_kode) DeleteObject(g_kode);
    g_judul = CreateFontA(-px(26), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    g_teks = CreateFontA(-px(16), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                         0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    g_kecil = CreateFontA(-px(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    g_kode = CreateFontA(-px(32), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                         0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
}

static void tata_kontrol(HWND hwnd)
{
    RECT klien;
    int lebar, tinggi, y_tombol, y_centang;
    GetClientRect(hwnd, &klien);
    lebar = klien.right;
    tinggi = klien.bottom;
    y_centang = tinggi - px(92);
    y_tombol = tinggi - px(56);
    SendDlgItemMessageA(hwnd, ID_AUTOSTART, WM_SETFONT, (WPARAM)g_kecil, TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_PUTAR), px(474), px(300), px(132), px(32), TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_AUTOSTART), px(28), y_centang, px(280), px(24), TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_BUKA), px(28), y_tombol, px(150), px(36), TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_BANGUN), px(186), y_tombol, px(140), px(36), TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_KELUAR), lebar - px(128), y_tombol, px(100), px(36), TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_SALIN_URL), px(332), px(176), px(132), px(32), TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_SALIN_KODE), px(332), px(300), px(132), px(32), TRUE);
}

static void sesuaikan_dpi(HWND hwnd)
{
    RECT bingkai, kerja;
    DWORD gaya = (DWORD)GetWindowLongA(hwnd, GWL_STYLE);
    int dpi = GetDpiForWindow(hwnd);
    if (dpi <= 0) dpi = 96;
    g_dpi = dpi;
    buat_huruf();
    muat_qr();
    bingkai.left = 0;
    bingkai.top = 0;
    bingkai.right = px(680);
    bingkai.bottom = px(526);
    AdjustWindowRect(&bingkai, gaya, FALSE);
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &kerja, 0);
    SetWindowPos(hwnd, NULL,
                 kerja.left + ((kerja.right - kerja.left) - (bingkai.right - bingkai.left)) / 2,
                 kerja.top + ((kerja.bottom - kerja.top) - (bingkai.bottom - bingkai.top)) / 2,
                 bingkai.right - bingkai.left, bingkai.bottom - bingkai.top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    tata_kontrol(hwnd);
}

static void gambar_tombol(DRAWITEMSTRUCT *gambar)
{
    RECT kotak = gambar->rcItem;
    int utama = gambar->CtlID == ID_BUKA;
    int ditekan = (gambar->itemState & ODS_SELECTED) != 0;
    COLORREF isi = utama ? WARNA_TOSKA : WARNA_KERTAS;
    COLORREF teks = utama ? RGB(255, 255, 255) : WARNA_TINTA;
    COLORREF garis = utama ? WARNA_TOSKA : WARNA_GARIS;
    char label[64];
    if (ditekan) {
        isi = utama ? RGB(0, 74, 70) : RGB(244, 244, 245);
    }
    isi_bulat(gambar->hDC, kotak, px(8), isi, garis);
    GetWindowTextA(gambar->hwndItem, label, sizeof(label));
    SetBkMode(gambar->hDC, TRANSPARENT);
    SetTextColor(gambar->hDC, teks);
    SelectObject(gambar->hDC, g_kecil);
    DrawTextA(gambar->hDC, label, -1, &kotak, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (gambar->itemState & ODS_FOCUS) {
        RECT fokus = kotak;
        InflateRect(&fokus, -px(3), -px(3));
        DrawFocusRect(gambar->hDC, &fokus);
    }
}

static LRESULT CALLBACK prosedur(HWND hwnd, UINT pesan, WPARAM w, LPARAM l)
{
    switch (pesan) {
    case WM_CREATE: {
        CreateWindowA("BUTTON", "Ganti kode", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                      0, 0, 0, 0, hwnd, (HMENU)ID_PUTAR, NULL, NULL);
        CreateWindowA("BUTTON", "Salin tautan", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                      0, 0, 0, 0, hwnd, (HMENU)ID_SALIN_URL, NULL, NULL);
        CreateWindowA("BUTTON", "Salin kode", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                      0, 0, 0, 0, hwnd, (HMENU)ID_SALIN_KODE, NULL, NULL);
        CreateWindowA("BUTTON", "Buka penampil", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                      0, 0, 0, 0, hwnd, (HMENU)ID_BUKA, NULL, NULL);
        CreateWindowA("BUTTON", "Wake-on-LAN", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                      0, 0, 0, 0, hwnd, (HMENU)ID_BANGUN, NULL, NULL);
        CreateWindowA("BUTTON", "Keluar", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                      0, 0, 0, 0, hwnd, (HMENU)ID_KELUAR, NULL, NULL);
        CreateWindowA("BUTTON", "Jalankan saat Windows mulai",
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                      0, 0, 0, 0, hwnd, (HMENU)ID_AUTOSTART, NULL, NULL);
        CheckDlgButton(hwnd, ID_AUTOSTART, sd_autostart_baca() ? BST_CHECKED : BST_UNCHECKED);
        tata_kontrol(hwnd);
        g_sisa_putar_kode = SD_PANEL_PUTAR_KODE_DETIK;
        SetTimer(hwnd, 1, 1000, NULL);
        return 0;
    }
    case WM_DPICHANGED: {
        RECT *saran = (RECT *)l;
        g_dpi = HIWORD(w);
        buat_huruf();
        muat_qr();
        SetWindowPos(hwnd, NULL, saran->left, saran->top,
                     saran->right - saran->left, saran->bottom - saran->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        tata_kontrol(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;
    }
    case WM_SIZE:
        tata_kontrol(hwnd);
        return 0;
    case WM_TIMER:
        if (w == 2) {
            KillTimer(hwnd, 2);
            SetWindowTextA(GetDlgItem(hwnd, ID_SALIN_URL), "Salin tautan");
            SetWindowTextA(GetDlgItem(hwnd, ID_SALIN_KODE), "Salin kode");
            return 0;
        }
        if (w == 1) {
            RECT status, kode;
            int status_berubah = 0;
            if (g_status->klien_aktif != g_terakhir_klien ||
                g_status->fps_terukur != g_terakhir_fps ||
                g_status->lebar != g_terakhir_lebar ||
                g_status->tinggi != g_terakhir_tinggi) {
                g_terakhir_klien = g_status->klien_aktif;
                g_terakhir_fps = g_status->fps_terukur;
                g_terakhir_lebar = g_status->lebar;
                g_terakhir_tinggi = g_status->tinggi;
                status_berubah = 1;
            }
            if (g_sisa_putar_kode > 0) g_sisa_putar_kode--;
            if (g_sisa_putar_kode <= 0) {
                putar_kode_panel(hwnd);
                return 0;
            }
            region_kode_aktif(&kode);
            InvalidateRect(hwnd, &kode, FALSE);
            if (status_berubah) {
                region_status_sesi(&status);
                InvalidateRect(hwnd, &status, FALSE);
            }
        }
        return 0;
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)w, WARNA_KERTAS);
        SetTextColor((HDC)w, WARNA_TINTA);
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_DRAWITEM:
        gambar_tombol((DRAWITEMSTRUCT *)l);
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(w) == ID_PUTAR) {
            putar_kode_panel(hwnd);
        } else if (LOWORD(w) == ID_SALIN_URL) {
            salin_teks(g_status->url_lan);
            SetWindowTextA(GetDlgItem(hwnd, ID_SALIN_URL), "Tersalin");
            SetTimer(hwnd, 2, 1500, NULL);
        } else if (LOWORD(w) == ID_SALIN_KODE) {
            salin_teks(g_atur->kode_akses);
            SetWindowTextA(GetDlgItem(hwnd, ID_SALIN_KODE), "Tersalin");
            SetTimer(hwnd, 2, 1500, NULL);
        } else if (LOWORD(w) == ID_BUKA) {
            ShellExecuteA(hwnd, "open", g_status->url_lokal, NULL, NULL, SW_SHOWNORMAL);
        } else if (LOWORD(w) == ID_BANGUN) {
            char mac[64] = {0};
            /* MAC diambil dari papan klip karena panel tidak punya kotak input terpisah. */
            if (OpenClipboard(hwnd)) {
                HANDLE h = GetClipboardData(CF_TEXT);
                if (h) strncpy(mac, (char *)GlobalLock(h), 63);
                if (h) GlobalUnlock(h);
                CloseClipboard();
            }
            if (sd_bangunkan(mac) == 0) MessageBoxA(hwnd, "Paket bangun dikirim ke siaran LAN.", "SnapDesk", MB_OK);
            else MessageBoxA(hwnd, "Salin alamat MAC ke papan klip, lalu tekan Wake-on-LAN lagi.", "SnapDesk", MB_OK);
        } else if (LOWORD(w) == ID_KELUAR) {
            DestroyWindow(hwnd);
        } else if (LOWORD(w) == ID_AUTOSTART) {
            sd_autostart_tulis(IsDlgButtonChecked(hwnd, ID_AUTOSTART) == BST_CHECKED);
        } else if (LOWORD(w) == ID_TRAY_TAMPIL) {
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
        } else if (LOWORD(w) == ID_TRAY_BUKA) {
            ShellExecuteA(hwnd, "open", g_status->url_lokal, NULL, NULL, SW_SHOWNORMAL);
        } else if (LOWORD(w) == ID_TRAY_KELUAR) {
            DestroyWindow(hwnd);
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT klien, kartu, qr_kotak, url_kotak, judul_kotak, kode_kotak, status_kotak;
        const RECT *clip = &ps.rcPaint;
        HBRUSH kertas = CreateSolidBrush(WARNA_KERTAS);
        char baris[256];
        int qr_ukuran;
        GetClientRect(hwnd, &klien);
        FillRect(hdc, clip, kertas);
        SetBkMode(hdc, TRANSPARENT);

        judul_kotak.left = 0;
        judul_kotak.top = 0;
        judul_kotak.right = klien.right;
        judul_kotak.bottom = px(80);
        if (area_kena(&judul_kotak, clip)) {
            if (g_ikon) DrawIconEx(hdc, px(28), px(22), g_ikon, px(44), px(44), 0, NULL, DI_NORMAL);
            SelectObject(hdc, g_judul);
            SetTextColor(hdc, WARNA_TINTA);
            TextOutA(hdc, px(84), px(22), "SnapDesk", 8);
            SelectObject(hdc, g_kecil);
            SetTextColor(hdc, WARNA_REDAM);
            const char *petunjuk = g_atur->lokal_sementara ? "Sesi sementara di komputer ini" : "Pindai QR di HP atau salin tautan LAN.";
            TextOutA(hdc, px(84), px(52), petunjuk, (int)strlen(petunjuk));
            snprintf(baris, sizeof(baris), "Versi %s", SNAPDESK_VERSI);
            TextOutA(hdc, klien.right - px(108), px(28), baris, (int)strlen(baris));
        }

        kartu.left = px(24);
        kartu.top = px(84);
        kartu.right = klien.right - px(24);
        kartu.bottom = klien.bottom - px(108);
        if (area_kena(&kartu, clip)) {
            isi_bulat(hdc, kartu, px(12), WARNA_KARTU, WARNA_GARIS);
        }

        qr_ukuran = px(236);
        qr_kotak.left = px(44);
        qr_kotak.top = px(108);
        qr_kotak.right = qr_kotak.left + qr_ukuran;
        qr_kotak.bottom = qr_kotak.top + qr_ukuran;
        if (area_kena(&qr_kotak, clip)) {
            isi_bulat(hdc, qr_kotak, px(10), WARNA_KERTAS, WARNA_GARIS);
            salin_qr_ke(hdc, qr_kotak.left + px(10), qr_kotak.top + px(10), qr_ukuran - px(20));
        }

        url_kotak.left = px(332);
        url_kotak.top = px(108);
        url_kotak.right = klien.right - px(44);
        url_kotak.bottom = px(176);
        if (area_kena(&url_kotak, clip)) {
            SelectObject(hdc, g_kecil);
            SetTextColor(hdc, WARNA_REDAM);
            TextOutA(hdc, px(332), px(112), g_atur->lokal_sementara ? "URL lokal " : "Alamat LAN", 10);
        }
        url_kotak.top = px(132);
        url_kotak.bottom = px(168);
        if (area_kena(&url_kotak, clip)) {
            isi_bulat(hdc, url_kotak, px(8), WARNA_KERTAS, WARNA_GARIS);
            SelectObject(hdc, g_kecil);
            SetTextColor(hdc, WARNA_TINTA);
            {
                RECT teks_url = url_kotak;
                teks_url.left += px(10);
                DrawTextA(hdc, g_status->url_lan, -1, &teks_url, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            }
        }

        kode_kotak.left = px(332);
        kode_kotak.top = px(208);
        kode_kotak.right = klien.right - px(44);
        kode_kotak.bottom = px(300);
        region_kode_aktif(&kode_kotak);
        if (area_kena(&kode_kotak, clip)) {
            RECT hapus = kode_kotak;
            HBRUSH kartu_kuas = CreateSolidBrush(WARNA_KARTU);
            FillRect(hdc, &hapus, kartu_kuas);
            DeleteObject(kartu_kuas);
            SelectObject(hdc, g_kecil);
            SetTextColor(hdc, WARNA_REDAM);
            TextOutA(hdc, px(332), px(220), "Kode akses", 10);
            SelectObject(hdc, g_kode);
            SetTextColor(hdc, WARNA_TOSKA);
            TextOutA(hdc, px(332), px(242), g_atur->kode_akses, (int)strlen(g_atur->kode_akses));
            SelectObject(hdc, g_kecil);
            SetTextColor(hdc, WARNA_REDAM);
            snprintf(baris, sizeof(baris), "Kode baru otomatis dalam %d detik", g_sisa_putar_kode);
            TextOutA(hdc, px(332), px(278), baris, (int)strlen(baris));
        }

        status_kotak.left = px(332);
        status_kotak.top = px(332);
        status_kotak.right = klien.right - px(44);
        status_kotak.bottom = px(380);
        if (area_kena(&status_kotak, clip)) {
            RECT hapus = status_kotak;
            HBRUSH kartu_kuas = CreateSolidBrush(WARNA_KARTU);
            FillRect(hdc, &hapus, kartu_kuas);
            DeleteObject(kartu_kuas);
            SelectObject(hdc, g_kecil);
            SetTextColor(hdc, WARNA_REDAM);
            snprintf(baris, sizeof(baris), "Sesi aktif %d   %dx%d   %d bingkai/dtk",
                     g_status->klien_aktif, g_status->lebar, g_status->tinggi, g_status->fps_terukur);
            if (!g_status->klien_aktif) strcpy(baris, "Menunggu sambungan");
            TextOutA(hdc, px(332), px(344), baris, (int)strlen(baris));
        }

        SelectObject(hdc, g_kecil);
        SetTextColor(hdc, WARNA_REDAM);
        if (clip->bottom >= qr_kotak.bottom) {
            TextOutA(hdc, px(44), qr_kotak.bottom + px(12), g_atur->lokal_sementara ? "Hanya untuk komputer ini" : "Pindai dari perangkat HP", 24);
        }

        if (clip->bottom >= klien.bottom - px(150)) {
            const char *info = g_atur->lokal_sementara ? "Akses LAN mati. Kode dan token sesi ini tidak disimpan." : "Gunakan jaringan tepercaya. Jangan buka port ini ke internet publik.";
            TextOutA(hdc, px(44), klien.bottom - px(143), info, (int)strlen(info));
        }
        DeleteObject(kertas);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_TRAY:
        if (l == WM_LBUTTONUP) {
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
        } else if (l == WM_RBUTTONUP) {
            HMENU menu = CreatePopupMenu();
            POINT titik;
            AppendMenuA(menu, MF_STRING, ID_TRAY_TAMPIL, "Tampilkan panel");
            AppendMenuA(menu, MF_STRING, ID_TRAY_BUKA, "Buka penampil");
            AppendMenuA(menu, MF_STRING, ID_TRAY_KELUAR, "Keluar");
            GetCursorPos(&titik);
            SetForegroundWindow(hwnd);
            TrackPopupMenu(menu, TPM_RIGHTBUTTON, titik.x, titik.y, 0, hwnd, NULL);
            DestroyMenu(menu);
        }
        return 0;
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    case WM_DESTROY:
        if (g_qr_bitmap) {
            DeleteObject(g_qr_bitmap);
            g_qr_bitmap = NULL;
        }
        Shell_NotifyIconA(NIM_DELETE, &g_baki);
        sd_peladen_henti();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, pesan, w, l);
}

int sd_panel_jalankan(SdPengaturan *pengaturan, SdStatusLangsung *status)
{
    WNDCLASSA kelas;
    MSG pesan;
    HINSTANCE inst = GetModuleHandleA(NULL);
    RECT kerja, bingkai;
    HDC layar;
    int lebar, tinggi, x, y;
    DWORD gaya = WS_CLIPCHILDREN | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    g_atur = pengaturan;
    g_status = status;
    sd_dpi_siapkan();

    layar = GetDC(NULL);
    g_dpi = layar ? GetDeviceCaps(layar, LOGPIXELSX) : 96;
    if (layar) ReleaseDC(NULL, layar);
    if (g_dpi <= 0) g_dpi = 96;
    buat_huruf();
    muat_qr();

    memset(&kelas, 0, sizeof(kelas));
    kelas.lpfnWndProc = prosedur;
    kelas.hInstance = inst;
    kelas.lpszClassName = "SnapDeskPanel";
    kelas.hbrBackground = CreateSolidBrush(WARNA_KERTAS);
    kelas.hCursor = LoadCursor(NULL, IDC_ARROW);
    g_ikon = (HICON)LoadImageA(inst, MAKEINTRESOURCEA(IDI_SNAPDESK), IMAGE_ICON, 48, 48, 0);
    g_ikon_kecil = (HICON)LoadImageA(inst, MAKEINTRESOURCEA(IDI_SNAPDESK), IMAGE_ICON, 16, 16, 0);
    if (!g_ikon) g_ikon = LoadIcon(NULL, IDI_APPLICATION);
    if (!g_ikon_kecil) g_ikon_kecil = g_ikon;
    kelas.hIcon = g_ikon;
    RegisterClassA(&kelas);

    SystemParametersInfoA(SPI_GETWORKAREA, 0, &kerja, 0);
    bingkai.left = 0;
    bingkai.top = 0;
    bingkai.right = px(680);
    bingkai.bottom = px(526);
    AdjustWindowRect(&bingkai, gaya, FALSE);
    lebar = bingkai.right - bingkai.left;
    tinggi = bingkai.bottom - bingkai.top;
    x = kerja.left + ((kerja.right - kerja.left) - lebar) / 2;
    y = kerja.top + ((kerja.bottom - kerja.top) - tinggi) / 2;

    g_jendela = CreateWindowA("SnapDeskPanel", "SnapDesk",
        gaya, x, y, lebar, tinggi,
        NULL, NULL, inst, NULL);
    SendMessageA(g_jendela, WM_SETICON, ICON_BIG, (LPARAM)g_ikon);
    SendMessageA(g_jendela, WM_SETICON, ICON_SMALL, (LPARAM)g_ikon_kecil);

    memset(&g_baki, 0, sizeof(g_baki));
    g_baki.cbSize = sizeof(g_baki);
    g_baki.hWnd = g_jendela;
    g_baki.uID = ID_TRAY;
    g_baki.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_baki.uCallbackMessage = WM_TRAY;
    g_baki.hIcon = g_ikon_kecil;
    strcpy(g_baki.szTip, "SnapDesk");
    Shell_NotifyIconA(NIM_ADD, &g_baki);

    ShowWindow(g_jendela, SW_SHOW);
    sesuaikan_dpi(g_jendela);
    UpdateWindow(g_jendela);

    while (GetMessageA(&pesan, NULL, 0, 0)) {
        if (IsDialogMessageA(g_jendela, &pesan)) continue;
        TranslateMessage(&pesan);
        DispatchMessageA(&pesan);
    }
    return 0;
}
