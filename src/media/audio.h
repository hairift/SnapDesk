#ifndef SD_AUDIO_H
#define SD_AUDIO_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int sd_audio_mulai(void);
void sd_audio_henti(void);
int sd_audio_ambil(short *cuplik, int maks_cuplik, int *laju, int *kanal);

#ifdef __cplusplus
}
#endif

#endif
