#ifndef SD_AUDIO_H
#define SD_AUDIO_H

#include <stddef.h>

int sd_audio_mulai(void);
void sd_audio_henti(void);
int sd_audio_ambil(short *cuplik, int maks_cuplik, int *laju, int *kanal);

#endif
