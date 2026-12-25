#include "../../media/audio.h"

#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <stdio.h>

#pragma comment(lib, "ole32.lib")

/* GUID WASAPI didefinisikan di sini agar tautan MSVC tidak bergantung pada uuid.lib. */
static const GUID SD_CLSID_MMDeviceEnumerator =
    {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const GUID SD_IID_IMMDeviceEnumerator =
    {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const GUID SD_IID_IAudioClient =
    {0x1CB9AD4C, 0xDBFA, 0x4c32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const GUID SD_IID_IAudioCaptureClient =
    {0xC8ADBD64, 0xE71E, 0x48a0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};

static IAudioClient *g_klien = NULL;
static IAudioCaptureClient *g_tangkap = NULL;
static WAVEFORMATEX *g_fmt = NULL;
static int g_jalan = 0;

int sd_audio_mulai(void)
{
    IMMDeviceEnumerator *pencacah = NULL;
    IMMDevice *perangkat = NULL;
    HRESULT hr;
    REFERENCE_TIME durasi = 10000000;

    if (g_jalan) return 0;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    hr = CoCreateInstance(&SD_CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                          &SD_IID_IMMDeviceEnumerator, (void **)&pencacah);
    if (FAILED(hr)) return -1;
    hr = pencacah->lpVtbl->GetDefaultAudioEndpoint(pencacah, eRender, eConsole, &perangkat);
    pencacah->lpVtbl->Release(pencacah);
    if (FAILED(hr)) return -1;
    hr = perangkat->lpVtbl->Activate(perangkat, &SD_IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&g_klien);
    perangkat->lpVtbl->Release(perangkat);
    if (FAILED(hr)) return -1;
    hr = g_klien->lpVtbl->GetMixFormat(g_klien, &g_fmt);
    if (FAILED(hr)) return -1;
    hr = g_klien->lpVtbl->Initialize(g_klien, AUDCLNT_SHAREMODE_SHARED,
                                    AUDCLNT_STREAMFLAGS_LOOPBACK, durasi, 0, g_fmt, NULL);
    if (FAILED(hr)) return -1;
    hr = g_klien->lpVtbl->GetService(g_klien, &SD_IID_IAudioCaptureClient, (void **)&g_tangkap);
    if (FAILED(hr)) return -1;
    hr = g_klien->lpVtbl->Start(g_klien);
    if (FAILED(hr)) return -1;
    g_jalan = 1;
    return 0;
}

void sd_audio_henti(void)
{
    if (g_klien) g_klien->lpVtbl->Stop(g_klien);
    if (g_tangkap) { g_tangkap->lpVtbl->Release(g_tangkap); g_tangkap = NULL; }
    if (g_klien) { g_klien->lpVtbl->Release(g_klien); g_klien = NULL; }
    if (g_fmt) { CoTaskMemFree(g_fmt); g_fmt = NULL; }
    g_jalan = 0;
}

int sd_audio_ambil(short *cuplik, int maks_cuplik, int *laju, int *kanal)
{
    UINT32 paket = 0;
    int ditulis = 0;
    if (!g_jalan || !g_tangkap || !g_fmt) return 0;
    if (laju) *laju = (int)g_fmt->nSamplesPerSec;
    if (kanal) *kanal = (int)g_fmt->nChannels;
    if (FAILED(g_tangkap->lpVtbl->GetNextPacketSize(g_tangkap, &paket))) return 0;
    while (paket > 0 && ditulis < maks_cuplik) {
        BYTE *data = NULL;
        UINT32 bingkai = 0;
        DWORD bendera = 0;
        UINT32 i, c;
        if (FAILED(g_tangkap->lpVtbl->GetBuffer(g_tangkap, &data, &bingkai, &bendera, NULL, NULL))) break;
        for (i = 0; i < bingkai && ditulis + g_fmt->nChannels <= (UINT32)maks_cuplik; i++) {
            for (c = 0; c < (UINT32)g_fmt->nChannels; c++) {
                float v = 0;
                if (bendera & AUDCLNT_BUFFERFLAGS_SILENT) v = 0;
                else if (g_fmt->wFormatTag == WAVE_FORMAT_IEEE_FLOAT ||
                         (g_fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE && g_fmt->wBitsPerSample == 32)) {
                    v = ((float *)data)[i * g_fmt->nChannels + c];
                } else if (g_fmt->wBitsPerSample == 16) {
                    v = ((short *)data)[i * g_fmt->nChannels + c] / 32768.0f;
                }
                if (v > 1) v = 1;
                if (v < -1) v = -1;
                cuplik[ditulis++] = (short)(v * 32767.0f);
            }
        }
        g_tangkap->lpVtbl->ReleaseBuffer(g_tangkap, bingkai);
        g_tangkap->lpVtbl->GetNextPacketSize(g_tangkap, &paket);
    }
    return ditulis;
}
