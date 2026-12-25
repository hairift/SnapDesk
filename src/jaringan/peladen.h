#ifndef SD_PELADEN_H
#define SD_PELADEN_H

#include "../inti/snapdesk.h"

int sd_peladen_mulai(SdPengaturan *pengaturan, SdStatusLangsung *status);
void sd_peladen_henti(void);
int sd_peladen_berjalan(void);
void sd_isi_url(SdPengaturan *p, SdStatusLangsung *s);

#endif
