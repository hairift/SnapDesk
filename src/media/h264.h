#ifndef SD_H264_H
#define SD_H264_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int sd_h264_siapkan(int lebar, int tinggi, int fps, int bitrate);
void sd_h264_tutup(void);
int sd_h264_siap(void);
int sd_h264_dari_bgra(const unsigned char *bgra, int lebar, int tinggi, int langkah,
                      unsigned char **keluar, size_t *ukuran, int *kunci);

#ifdef __cplusplus
}
#endif

#endif
