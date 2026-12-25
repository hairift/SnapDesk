#include "qr.h"
#include "../../pihak_ketiga/qrcodegen/qrcodegen.h"

#include <string.h>

int sd_qr_buat(const char *teks, unsigned char *modul, int maks_sisi)
{
    uint8_t sementara[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
    uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
    int sisi, x, y;
    if (!qrcodegen_encodeText(teks, sementara, qr, qrcodegen_Ecc_MEDIUM,
                              1, 10, qrcodegen_Mask_AUTO, true)) {
        return -1;
    }
    sisi = qrcodegen_getSize(qr);
    if (sisi > maks_sisi) return -1;
    for (y = 0; y < sisi; y++) {
        for (x = 0; x < sisi; x++) {
            modul[y * sisi + x] = qrcodegen_getModule(qr, x, y) ? 1 : 0;
        }
    }
    return sisi;
}
