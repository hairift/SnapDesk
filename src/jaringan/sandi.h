#ifndef SD_SANDI_H
#define SD_SANDI_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int sd_sha1(const unsigned char *data, size_t panjang, unsigned char keluar[20]);
int sd_base64(const unsigned char *data, size_t panjang, char *keluar, size_t ukuran);
int sd_websocket_kunci(const char *kunci_klien, char *keluar, size_t ukuran);

#ifdef __cplusplus
}
#endif

#endif
