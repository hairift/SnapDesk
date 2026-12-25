#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <string.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

static ID3D11Device *g_dev = NULL;
static ID3D11DeviceContext *g_ctx = NULL;
static IDXGIOutputDuplication *g_dup = NULL;
static ID3D11Texture2D *g_staging = NULL;
static int g_lebar = 0;
static int g_tinggi = 0;
static int g_kiri = 0;
static int g_atas = 0;
static int g_siap = 0;

static void lepas_dup(void)
{
    if (g_staging) { g_staging->lpVtbl->Release(g_staging); g_staging = NULL; }
    if (g_dup) { g_dup->lpVtbl->Release(g_dup); g_dup = NULL; }
}

void sd_dxgi_tutup(void)
{
    lepas_dup();
    if (g_ctx) { g_ctx->lpVtbl->Release(g_ctx); g_ctx = NULL; }
    if (g_dev) { g_dev->lpVtbl->Release(g_dev); g_dev = NULL; }
    g_siap = 0;
}

int sd_dxgi_siapkan(int kiri, int atas, int lebar, int tinggi)
{
    IDXGIDevice *dxgi_dev = NULL;
    IDXGIAdapter *adapter = NULL;
    HRESULT hr;
    UINT i;

    sd_dxgi_tutup();
    g_kiri = kiri;
    g_atas = atas;
    g_lebar = lebar;
    g_tinggi = tinggi;

    hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0,
                           D3D11_SDK_VERSION, &g_dev, NULL, &g_ctx);
    if (FAILED(hr)) return -1;
    hr = g_dev->lpVtbl->QueryInterface(g_dev, &IID_IDXGIDevice, (void **)&dxgi_dev);
    if (FAILED(hr)) { sd_dxgi_tutup(); return -1; }
    hr = dxgi_dev->lpVtbl->GetAdapter(dxgi_dev, &adapter);
    dxgi_dev->lpVtbl->Release(dxgi_dev);
    if (FAILED(hr)) { sd_dxgi_tutup(); return -1; }

    for (i = 0; i < 8; i++) {
        IDXGIOutput *output = NULL;
        IDXGIOutput1 *output1 = NULL;
        DXGI_OUTPUT_DESC desk;
        hr = adapter->lpVtbl->EnumOutputs(adapter, i, &output);
        if (FAILED(hr)) break;
        output->lpVtbl->GetDesc(output, &desk);
        if (desk.DesktopCoordinates.left == kiri && desk.DesktopCoordinates.top == atas) {
            hr = output->lpVtbl->QueryInterface(output, &IID_IDXGIOutput1, (void **)&output1);
            output->lpVtbl->Release(output);
            if (SUCCEEDED(hr)) {
                hr = output1->lpVtbl->DuplicateOutput(output1, (IUnknown *)g_dev, &g_dup);
                output1->lpVtbl->Release(output1);
            }
            break;
        }
        output->lpVtbl->Release(output);
    }
    adapter->lpVtbl->Release(adapter);
    if (!g_dup) { sd_dxgi_tutup(); return -1; }
    g_siap = 1;
    return 0;
}

int sd_dxgi_tangkap(unsigned char *tujuan, int lebar, int tinggi, int *berubah)
{
    DXGI_OUTDUPL_FRAME_INFO info;
    IDXGIResource *sumber = NULL;
    ID3D11Texture2D *teks = NULL;
    D3D11_TEXTURE2D_DESC desk;
    D3D11_MAPPED_SUBRESOURCE peta;
    HRESULT hr;
    int y;
    UINT dirty_ukuran = 0;

    if (berubah) *berubah = 0;
    if (!g_siap || !g_dup || !tujuan) return -1;
    if (lebar != g_lebar || tinggi != g_tinggi) return -1;

    hr = g_dup->lpVtbl->AcquireNextFrame(g_dup, 0, &info, &sumber);
    if (hr == DXGI_ERROR_WAIT_TIMEOUT) return 0;
    if (hr == DXGI_ERROR_ACCESS_LOST) {
        sd_dxgi_siapkan(g_kiri, g_atas, g_lebar, g_tinggi);
        return -1;
    }
    if (FAILED(hr)) return -1;

    g_dup->lpVtbl->GetFrameDirtyRects(g_dup, 0, NULL, &dirty_ukuran);
    if (berubah) {
        *berubah = (info.LastPresentTime.QuadPart != 0) || dirty_ukuran > 0 || info.AccumulatedFrames > 0;
        if (!*berubah && info.PointerPosition.Visible) *berubah = 0;
        if (dirty_ukuran > 0 || info.AccumulatedFrames > 0) *berubah = 1;
        if (info.LastPresentTime.QuadPart != 0) *berubah = 1;
    }

    hr = sumber->lpVtbl->QueryInterface(sumber, &IID_ID3D11Texture2D, (void **)&teks);
    sumber->lpVtbl->Release(sumber);
    if (FAILED(hr)) { g_dup->lpVtbl->ReleaseFrame(g_dup); return -1; }

    teks->lpVtbl->GetDesc(teks, &desk);
    if (!g_staging) {
        desk.Usage = D3D11_USAGE_STAGING;
        desk.BindFlags = 0;
        desk.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        desk.MiscFlags = 0;
        hr = g_dev->lpVtbl->CreateTexture2D(g_dev, &desk, NULL, &g_staging);
        if (FAILED(hr)) {
            teks->lpVtbl->Release(teks);
            g_dup->lpVtbl->ReleaseFrame(g_dup);
            return -1;
        }
    }
    g_ctx->lpVtbl->CopyResource(g_ctx, (ID3D11Resource *)g_staging, (ID3D11Resource *)teks);
    teks->lpVtbl->Release(teks);
    hr = g_ctx->lpVtbl->Map(g_ctx, (ID3D11Resource *)g_staging, 0, D3D11_MAP_READ, 0, &peta);
    if (FAILED(hr)) { g_dup->lpVtbl->ReleaseFrame(g_dup); return -1; }
    for (y = 0; y < tinggi; y++) {
        memcpy(tujuan + y * lebar * 4, (unsigned char *)peta.pData + y * peta.RowPitch, (size_t)lebar * 4);
    }
    g_ctx->lpVtbl->Unmap(g_ctx, (ID3D11Resource *)g_staging, 0);
    g_dup->lpVtbl->ReleaseFrame(g_dup);
    if (berubah && !*berubah) *berubah = 1;
    return 0;
}
