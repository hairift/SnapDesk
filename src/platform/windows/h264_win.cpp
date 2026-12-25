#include "../../media/h264.h"

#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mftransform.h>
#include <mferror.h>
#include <codecapi.h>
#include <wmcodecdsp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mf.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "wmcodecdspuuid.lib")
#pragma comment(lib, "ole32.lib")

static IMFTransform *g_enc = NULL;
static int g_lebar = 0;
static int g_tinggi = 0;
static int g_siap = 0;
static LONGLONG g_waktu = 0;
static DWORD g_aliran_masuk = 0;
static DWORD g_aliran_keluar = 0;

static void bgra_ke_nv12(const unsigned char *bgra, int lebar, int tinggi, int langkah, unsigned char *nv12)
{
    int x, y;
    unsigned char *yplane = nv12;
    unsigned char *uv = nv12 + lebar * tinggi;
    for (y = 0; y < tinggi; y++) {
        for (x = 0; x < lebar; x++) {
            const unsigned char *p = bgra + y * langkah + x * 4;
            int b = p[0], g = p[1], r = p[2];
            int yy = ((66 * r + 129 * g + 25 * b + 128) >> 8) + 16;
            yplane[y * lebar + x] = (unsigned char)(yy < 0 ? 0 : yy > 255 ? 255 : yy);
        }
    }
    for (y = 0; y < tinggi; y += 2) {
        for (x = 0; x < lebar; x += 2) {
            const unsigned char *p = bgra + y * langkah + x * 4;
            int b = p[0], g = p[1], r = p[2];
            int u = ((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128;
            int v = ((112 * r - 94 * g - 18 * b + 128) >> 8) + 128;
            int i = (y / 2) * lebar + x;
            uv[i] = (unsigned char)(u < 0 ? 0 : u > 255 ? 255 : u);
            uv[i + 1] = (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v);
        }
    }
}

static int pilih_encoder(void)
{
    IMFActivate **aktif = NULL;
    UINT32 jumlah = 0;
    MFT_REGISTER_TYPE_INFO masuk = { MFMediaType_Video, MFVideoFormat_NV12 };
    MFT_REGISTER_TYPE_INFO keluar = { MFMediaType_Video, MFVideoFormat_H264 };
    HRESULT hr;
    UINT32 i;
    UINT32 bendera[2] = {
        MFT_ENUM_FLAG_HARDWARE | MFT_ENUM_FLAG_SORTANDFILTER,
        MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_SORTANDFILTER
    };
    for (i = 0; i < 2; i++) {
        hr = MFTEnumEx(MFT_CATEGORY_VIDEO_ENCODER, bendera[i], &masuk, &keluar, &aktif, &jumlah);
        if (SUCCEEDED(hr) && jumlah > 0) {
            hr = aktif[0]->ActivateObject(IID_IMFTransform, (void **)&g_enc);
            if (SUCCEEDED(hr) && g_enc) {
                IMFAttributes *atr = NULL;
                if (SUCCEEDED(g_enc->GetAttributes(&atr)) && atr) {
                    atr->SetUINT32(MF_TRANSFORM_ASYNC_UNLOCK, TRUE);
                    atr->Release();
                }
            }
            for (UINT32 k = 0; k < jumlah; k++) aktif[k]->Release();
            CoTaskMemFree(aktif);
            if (SUCCEEDED(hr) && g_enc) return 0;
        }
    }
    return -1;
}

static int atur_tipe(int lebar, int tinggi, int fps, int bitrate)
{
    IMFMediaType *tipe_keluar = NULL;
    IMFMediaType *tipe_masuk = NULL;
    HRESULT hr;
    DWORD masuk_id = 0, keluar_id = 0;

    hr = g_enc->GetStreamIDs(1, &masuk_id, 1, &keluar_id);
    if (FAILED(hr)) { masuk_id = 0; keluar_id = 0; }
    g_aliran_masuk = masuk_id;
    g_aliran_keluar = keluar_id;

    hr = MFCreateMediaType(&tipe_keluar);
    if (FAILED(hr)) return -1;
    tipe_keluar->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    tipe_keluar->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    tipe_keluar->SetUINT32(MF_MT_AVG_BITRATE, (UINT32)bitrate);
    tipe_keluar->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(tipe_keluar, MF_MT_FRAME_SIZE, (UINT32)lebar, (UINT32)tinggi);
    MFSetAttributeRatio(tipe_keluar, MF_MT_FRAME_RATE, (UINT32)fps, 1);
    MFSetAttributeRatio(tipe_keluar, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    tipe_keluar->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_Base);
    hr = g_enc->SetOutputType(g_aliran_keluar, tipe_keluar, 0);
    tipe_keluar->Release();
    if (FAILED(hr)) return -1;

    hr = E_FAIL;
    for (DWORD i = 0; i < 16; i++) {
        GUID subtype = GUID_NULL;
        if (tipe_masuk) { tipe_masuk->Release(); tipe_masuk = NULL; }
        if (FAILED(g_enc->GetInputAvailableType(g_aliran_masuk, i, &tipe_masuk))) break;
        tipe_masuk->GetGUID(MF_MT_SUBTYPE, &subtype);
        if (subtype != MFVideoFormat_NV12) continue;
        MFSetAttributeSize(tipe_masuk, MF_MT_FRAME_SIZE, (UINT32)lebar, (UINT32)tinggi);
        MFSetAttributeRatio(tipe_masuk, MF_MT_FRAME_RATE, (UINT32)fps, 1);
        MFSetAttributeRatio(tipe_masuk, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        hr = g_enc->SetInputType(g_aliran_masuk, tipe_masuk, 0);
        if (SUCCEEDED(hr)) break;
    }
    if (tipe_masuk) tipe_masuk->Release();
    if (FAILED(hr)) {
        hr = MFCreateMediaType(&tipe_masuk);
        if (FAILED(hr)) return -1;
        tipe_masuk->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
        tipe_masuk->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
        tipe_masuk->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        MFSetAttributeSize(tipe_masuk, MF_MT_FRAME_SIZE, (UINT32)lebar, (UINT32)tinggi);
        MFSetAttributeRatio(tipe_masuk, MF_MT_FRAME_RATE, (UINT32)fps, 1);
        MFSetAttributeRatio(tipe_masuk, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        hr = g_enc->SetInputType(g_aliran_masuk, tipe_masuk, 0);
        tipe_masuk->Release();
        if (FAILED(hr)) return -1;
    }

    g_enc->ProcessMessage(MFT_MESSAGE_COMMAND_FLUSH, 0);
    g_enc->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
    g_enc->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0);
    return 0;
}

int sd_h264_siapkan(int lebar, int tinggi, int fps, int bitrate)
{
    HRESULT hr;
    sd_h264_tutup();
    if (lebar < 16 || tinggi < 16) return -1;
    lebar &= ~1;
    tinggi &= ~1;
    hr = MFStartup(MF_VERSION);
    if (FAILED(hr)) {
        return -1;
    }
    if (pilih_encoder() != 0) {
        MFShutdown();
        return -1;
    }
    if (atur_tipe(lebar, tinggi, fps > 0 ? fps : 20, bitrate > 0 ? bitrate : 4000000) != 0) {
        if (g_enc) { g_enc->Release(); g_enc = NULL; }
        if (FAILED(CoCreateInstance(CLSID_CMSH264EncoderMFT, NULL, CLSCTX_INPROC_SERVER,
                                    IID_IMFTransform, (void **)&g_enc)) ||
            atur_tipe(lebar, tinggi, fps > 0 ? fps : 20, bitrate > 0 ? bitrate : 4000000) != 0) {
            sd_h264_tutup();
            return -1;
        }
    }
    g_lebar = lebar;
    g_tinggi = tinggi;
    g_waktu = 0;
    g_siap = 1;
    return 0;
}

void sd_h264_tutup(void)
{
    if (g_enc) {
        g_enc->ProcessMessage(MFT_MESSAGE_NOTIFY_END_OF_STREAM, 0);
        g_enc->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0);
        g_enc->Release();
        g_enc = NULL;
        MFShutdown();
    }
    g_siap = 0;
}

int sd_h264_siap(void)
{
    return g_siap;
}

int sd_h264_dari_bgra(const unsigned char *bgra, int lebar, int tinggi, int langkah,
                      unsigned char **keluar, size_t *ukuran, int *kunci)
{
    IMFSample *sampel_masuk = NULL;
    IMFMediaBuffer *buf_masuk = NULL;
    IMFSample *sampel_keluar = NULL;
    IMFMediaBuffer *buf_keluar = NULL;
    MFT_OUTPUT_DATA_BUFFER keluaran;
    DWORD status = 0;
    BYTE *data = NULL;
    DWORD panjang = 0;
    unsigned char *nv12;
    HRESULT hr;
    DWORD ukuran_nv12;

    if (!g_siap || !bgra || !keluar || !ukuran) return -1;
    lebar &= ~1;
    tinggi &= ~1;
    if (lebar != g_lebar || tinggi != g_tinggi) return -1;
    ukuran_nv12 = (DWORD)(lebar * tinggi * 3 / 2);
    nv12 = (unsigned char *)malloc(ukuran_nv12);
    if (!nv12) return -1;
    bgra_ke_nv12(bgra, lebar, tinggi, langkah, nv12);

    hr = MFCreateMemoryBuffer(ukuran_nv12, &buf_masuk);
    if (FAILED(hr)) { free(nv12); return -1; }
    buf_masuk->Lock(&data, NULL, NULL);
    memcpy(data, nv12, ukuran_nv12);
    buf_masuk->Unlock();
    buf_masuk->SetCurrentLength(ukuran_nv12);
    free(nv12);

    MFCreateSample(&sampel_masuk);
    sampel_masuk->AddBuffer(buf_masuk);
    sampel_masuk->SetSampleTime(g_waktu);
    sampel_masuk->SetSampleDuration(10000000 / 20);
    g_waktu += 10000000 / 20;
    hr = g_enc->ProcessInput(g_aliran_masuk, sampel_masuk, 0);
    sampel_masuk->Release();
    buf_masuk->Release();
    if (FAILED(hr)) return -1;

    {
        MFT_OUTPUT_STREAM_INFO info;
        memset(&info, 0, sizeof(info));
        g_enc->GetOutputStreamInfo(g_aliran_keluar, &info);
        memset(&keluaran, 0, sizeof(keluaran));
        keluaran.dwStreamID = g_aliran_keluar;
        if (!(info.dwFlags & MFT_OUTPUT_STREAM_PROVIDES_SAMPLES)) {
            DWORD ukuran_keluar = info.cbSize ? info.cbSize : (DWORD)(lebar * tinggi);
            MFCreateSample(&sampel_keluar);
            MFCreateMemoryBuffer(ukuran_keluar, &buf_keluar);
            sampel_keluar->AddBuffer(buf_keluar);
            buf_keluar->Release();
            buf_keluar = NULL;
            keluaran.pSample = sampel_keluar;
        }
    }
    hr = g_enc->ProcessOutput(0, 1, &keluaran, &status);
    if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT) {
        if (keluaran.pSample) keluaran.pSample->Release();
        return 1;
    }
    if (FAILED(hr) || !keluaran.pSample) {
        if (keluaran.pSample) keluaran.pSample->Release();
        if (keluaran.pEvents) keluaran.pEvents->Release();
        return 1;
    }
    sampel_keluar = keluaran.pSample;
    sampel_keluar->ConvertToContiguousBuffer(&buf_keluar);
    buf_keluar->Lock(&data, NULL, &panjang);
    *keluar = (unsigned char *)malloc(panjang);
    if (*keluar) {
        memcpy(*keluar, data, panjang);
        *ukuran = panjang;
    }
    buf_keluar->Unlock();
    if (kunci) {
        UINT32 bersih = 0;
        sampel_keluar->GetUINT32(MFSampleExtension_CleanPoint, &bersih);
        *kunci = bersih ? 1 : 0;
    }
    buf_keluar->Release();
    sampel_keluar->Release();
    if (keluaran.pEvents) keluaran.pEvents->Release();
    return *keluar ? 0 : -1;
}
