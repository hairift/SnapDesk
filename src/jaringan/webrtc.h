#ifndef SD_WEBRTC_H
#define SD_WEBRTC_H

#ifdef __cplusplus
extern "C" {
#endif

int sd_webrtc_siapkan(void);
void sd_webrtc_tutup(void);
void sd_webrtc_atur_ip(const char *ip);
void sd_webrtc_atur_ip_lokal(const char *ip);
int sd_webrtc_jawab(const char *tawar_sdp, char *jawab_sdp, int ukuran);
int sd_webrtc_ice_jauh(const char *kandidat);
int sd_webrtc_siap_kirim(void);
int sd_webrtc_kirim_h264(const unsigned char *data, int ukuran, int kunci);
int sd_webrtc_layani(void);
int sd_webrtc_porto(void);

#ifdef __cplusplus
}
#endif

#endif
