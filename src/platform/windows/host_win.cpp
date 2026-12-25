#include "../../inti/snapdesk.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

static HANDLE g_kunci_instance = NULL;

void sd_dpi_siapkan(void)
{
    HMODULE user = GetModuleHandleA("user32.dll");
    if (user) {
        typedef BOOL (WINAPI *AturSadar)(HANDLE);
        AturSadar atur = (AturSadar)GetProcAddress(user, "SetProcessDpiAwarenessContext");
        if (atur && atur((HANDLE)-4)) return;
    }
    SetProcessDPIAware();
}

static LONG WINAPI tulis_crash(EXCEPTION_POINTERS *info)
{
    char folder[512];
    char jalur[560];
    FILE *f;
    sd_jalur_data(folder, sizeof(folder));
    snprintf(jalur, sizeof(jalur), "%s\\crash.log", folder);
    f = fopen(jalur, "a");
    if (f) {
        fprintf(f, "kode=0x%08lx alamat=%p\n",
                info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionCode : 0,
                info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionAddress : NULL);
        fclose(f);
    }
    MessageBoxA(NULL,
        "SnapDesk berhenti mendadak. Catatan ada di folder data SnapDesk, tanpa kode akses.",
        "SnapDesk", MB_ICONERROR);
    return EXCEPTION_EXECUTE_HANDLER;
}

void sd_crash_pasang(void)
{
    SetUnhandledExceptionFilter(tulis_crash);
}

int sd_instance_ambil(void)
{
    g_kunci_instance = CreateMutexA(NULL, TRUE, "Local\\SnapDeskHost");
    if (!g_kunci_instance) return 0;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND jendela = FindWindowA("SnapDeskPanel", NULL);
        if (jendela) {
            ShowWindow(jendela, SW_RESTORE);
            SetForegroundWindow(jendela);
        }
        CloseHandle(g_kunci_instance);
        g_kunci_instance = NULL;
        return 0;
    }
    return 1;
}

void sd_instance_lepas(void)
{
    if (g_kunci_instance) {
        ReleaseMutex(g_kunci_instance);
        CloseHandle(g_kunci_instance);
        g_kunci_instance = NULL;
    }
}

int sd_autostart_baca(void)
{
    HKEY kunci;
    char nilai[MAX_PATH];
    DWORD ukuran = sizeof(nilai);
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_READ, &kunci) != ERROR_SUCCESS) return 0;
    if (RegQueryValueExA(kunci, "SnapDesk", NULL, NULL, (LPBYTE)nilai, &ukuran) != ERROR_SUCCESS) {
        RegCloseKey(kunci);
        return 0;
    }
    RegCloseKey(kunci);
    return nilai[0] ? 1 : 0;
}

int sd_autostart_tulis(int nyala)
{
    HKEY kunci;
    char exe[MAX_PATH];
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_SET_VALUE, &kunci) != ERROR_SUCCESS) return -1;
    if (!nyala) {
        RegDeleteValueA(kunci, "SnapDesk");
        RegCloseKey(kunci);
        return 0;
    }
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    if (RegSetValueExA(kunci, "SnapDesk", 0, REG_SZ, (BYTE *)exe, (DWORD)strlen(exe) + 1) != ERROR_SUCCESS) {
        RegCloseKey(kunci);
        return -1;
    }
    RegCloseKey(kunci);
    return 0;
}
