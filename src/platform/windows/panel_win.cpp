#include "../../panel/panel.h"
#include "../../jaringan/peladen.h"
#include "../../jaringan/qr.h"
#include "../../jaringan/wol.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

#define ID_MULAI 101
#define ID_SALIN 102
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
static HFONT g_judul, g_teks, g_kecil;

static COLORREF WARNA_KERTAS = RGB(255, 255, 255);
static COLORREF WARNA_TINTA = RGB(28, 36, 48);
static COLORREF WARNA_TEMBAGA = RGB(196, 101, 45);
static COLORREF WARNA_REDAM = RGB(92, 92, 92);

static void gambar_qr(HDC hdc, int x, int y, int ukuran)
{
    int i, j, sel;
    HBRUSH tinta = CreateSolidBrush(WARNA_TINTA);
    HBRUSH kertas = CreateSolidBrush(RGB(255, 255, 255));
    RECT kotak = {x, y, x + ukuran, y + ukuran};
    FillRect(hdc, &kotak, kertas);
    if (g_sisi_qr <= 0) {
        DeleteObject(tinta);
        DeleteObject(kertas);
        return;
    }
    sel = ukuran / (g_sisi_qr + 2);
    if (sel < 2) sel = 2;
    for (j = 0; j < g_sisi_qr; j++) {
        for (i = 0; i < g_sisi_qr; i++) {
            if (!g_modul[j * g_sisi_qr + i]) continue;
            RECT m = {x + (i + 1) * sel, y + (j + 1) * sel,
                      x + (i + 2) * sel, y + (j + 2) * sel};
            FillRect(hdc, &m, tinta);
        }
    }
    DeleteObject(tinta);
    DeleteObject(kertas);
}

static void muat_qr(void)
{
    g_sisi_qr = sd_qr_buat(g_status->url_lan, g_modul, 64);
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

static LRESULT CALLBACK prosedur(HWND hwnd, UINT pesan, WPARAM w, LPARAM l)
{
    switch (pesan) {
    case WM_CREATE: {
        CreateWindowA("BUTTON", "Salin URL", WS_CHILD | WS_VISIBLE,
                      28, 322, 120, 32, hwnd, (HMENU)ID_SALIN, NULL, NULL);
        CreateWindowA("BUTTON", "Buka penampil", WS_CHILD | WS_VISIBLE,
                      156, 322, 140, 32, hwnd, (HMENU)ID_BUKA, NULL, NULL);
        CreateWindowA("BUTTON", "Wake-on-LAN", WS_CHILD | WS_VISIBLE,
                      304, 322, 120, 32, hwnd, (HMENU)ID_BANGUN, NULL, NULL);
        CreateWindowA("BUTTON", "Keluar", WS_CHILD | WS_VISIBLE,
                      432, 322, 100, 32, hwnd, (HMENU)ID_KELUAR, NULL, NULL);
        CreateWindowA("BUTTON", "Jalankan saat Windows mulai", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                      28, 292, 250, 24, hwnd, (HMENU)ID_AUTOSTART, NULL, NULL);
        CheckDlgButton(hwnd, ID_AUTOSTART, sd_autostart_baca() ? BST_CHECKED : BST_UNCHECKED);
        SetTimer(hwnd, 1, 1000, NULL);
        return 0;
    }
    case WM_TIMER:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)w, WARNA_KERTAS);
        SetTextColor((HDC)w, WARNA_TINTA);
        return (LRESULT)GetStockObject(NULL_BRUSH);
    case WM_COMMAND:
        if (LOWORD(w) == ID_SALIN) salin_teks(g_status->url_lan);
        else if (LOWORD(w) == ID_BUKA) ShellExecuteA(hwnd, "open", g_status->url_lokal, NULL, NULL, SW_SHOWNORMAL);
        else if (LOWORD(w) == ID_BANGUN) {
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
        } else if (LOWORD(w) == ID_KELUAR) DestroyWindow(hwnd);
        else if (LOWORD(w) == ID_AUTOSTART) {
            sd_autostart_tulis(IsDlgButtonChecked(hwnd, ID_AUTOSTART) == BST_CHECKED);
        } else if (LOWORD(w) == ID_TRAY_TAMPIL) {
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
        } else if (LOWORD(w) == ID_TRAY_BUKA) {
            ShellExecuteA(hwnd, "open", g_status->url_lokal, NULL, NULL, SW_SHOWNORMAL);
        } else if (LOWORD(w) == ID_TRAY_KELUAR) DestroyWindow(hwnd);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT klien;
        HBRUSH kertas = CreateSolidBrush(WARNA_KERTAS);
        char baris[256];
        GetClientRect(hwnd, &klien);
        FillRect(hdc, &klien, kertas);
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_judul);
        SetTextColor(hdc, WARNA_TINTA);
        TextOutA(hdc, 28, 22, "SnapDesk", 8);
        SelectObject(hdc, g_kecil);
        SetTextColor(hdc, WARNA_REDAM);
        TextOutA(hdc, 28, 58, "Meja kerja yang bisa dibuka dari jauh", 38);
        gambar_qr(hdc, 28, 92, 220);
        SelectObject(hdc, g_teks);
        SetTextColor(hdc, WARNA_TINTA);
        TextOutA(hdc, 270, 100, "Alamat LAN", 10);
        SelectObject(hdc, g_kecil);
        TextOutA(hdc, 270, 124, g_status->url_lan, (int)strlen(g_status->url_lan));
        SelectObject(hdc, g_teks);
        TextOutA(hdc, 270, 164, "Kode akses", 10);
        SelectObject(hdc, g_judul);
        SetTextColor(hdc, WARNA_TEMBAGA);
        TextOutA(hdc, 270, 190, g_atur->kode_akses, (int)strlen(g_atur->kode_akses));
        SelectObject(hdc, g_kecil);
        SetTextColor(hdc, WARNA_REDAM);
        snprintf(baris, sizeof(baris), "Sesi aktif: %d    Bingkai/dtk: %d    %dx%d",
                 g_status->klien_aktif, g_status->fps_terukur, g_status->lebar, g_status->tinggi);
        TextOutA(hdc, 270, 250, baris, (int)strlen(baris));
        {
            RECT teks1 = {270, 268, 620, 288};
            RECT teks2 = {270, 288, 620, 308};
            DrawTextA(hdc, "Pakai kode ini di HP atau komputer lain.", -1, &teks1, DT_LEFT | DT_WORDBREAK);
            DrawTextA(hdc, "Jangan buka port ini ke internet publik.", -1, &teks2, DT_LEFT | DT_WORDBREAK);
        }
        snprintf(baris, sizeof(baris), "Versi %s", SNAPDESK_VERSI);
        TextOutA(hdc, 430, 22, baris, (int)strlen(baris));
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
    HICON ikon;
    g_atur = pengaturan;
    g_status = status;
    sd_dpi_siapkan();
    muat_qr();

    g_judul = CreateFontA(28, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    g_teks = CreateFontA(18, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
                         0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    g_kecil = CreateFontA(15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");

    memset(&kelas, 0, sizeof(kelas));
    kelas.lpfnWndProc = prosedur;
    kelas.hInstance = GetModuleHandleA(NULL);
    kelas.lpszClassName = "SnapDeskPanel";
    kelas.hbrBackground = CreateSolidBrush(WARNA_KERTAS);
    kelas.hCursor = LoadCursor(NULL, IDC_ARROW);
    ikon = (HICON)LoadImageA(NULL, "docs\\aset\\snapdesk.ico", IMAGE_ICON, 32, 32, LR_LOADFROMFILE);
    if (!ikon) ikon = LoadIcon(NULL, IDI_APPLICATION);
    kelas.hIcon = ikon;
    RegisterClassA(&kelas);

    g_jendela = CreateWindowA("SnapDeskPanel", "SnapDesk",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 720, 500,
        NULL, NULL, kelas.hInstance, NULL);

    memset(&g_baki, 0, sizeof(g_baki));
    g_baki.cbSize = sizeof(g_baki);
    g_baki.hWnd = g_jendela;
    g_baki.uID = ID_TRAY;
    g_baki.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_baki.uCallbackMessage = WM_TRAY;
    g_baki.hIcon = ikon;
    strcpy(g_baki.szTip, "SnapDesk");
    Shell_NotifyIconA(NIM_ADD, &g_baki);

    ShowWindow(g_jendela, SW_SHOW);
    UpdateWindow(g_jendela);

    while (GetMessageA(&pesan, NULL, 0, 0)) {
        TranslateMessage(&pesan);
        DispatchMessageA(&pesan);
    }
    return 0;
}
