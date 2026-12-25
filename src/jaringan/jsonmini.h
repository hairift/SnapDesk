#ifndef SD_JSONMINI_H
#define SD_JSONMINI_H

#ifdef __cplusplus
extern "C" {
#endif

int sd_json_teks(const char *json, const char *kunci, char *keluar, int ukuran);
int sd_json_angka(const char *json, const char *kunci, double *keluar);
int sd_json_bool(const char *json, const char *kunci, int *keluar);

#ifdef __cplusplus
}
#endif

#endif
