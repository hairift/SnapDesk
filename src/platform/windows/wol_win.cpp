#include "../../jaringan/wol.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#pragma comment(lib, "ws2_32.lib")

static int urai_mac(const char *teks, unsigned char mac[6])
{
    int n = 0, nilai = 0, digit = 0;
    const char *p = teks;
    while (*p && n < 6) {
        if (isxdigit((unsigned char)*p)) {
            int d = isdigit((unsigned char)*p) ? *p - '0' : (tolower((unsigned char)*p) - 'a' + 10);
            nilai = (nilai << 4) | d;
            digit++;
            if (digit == 2) {
                mac[n++] = (unsigned char)nilai;
                nilai = 0;
                digit = 0;
            }
        }
        p++;
    }
    return n == 6 ? 0 : -1;
}

int sd_bangunkan(const char *mac_atau_siaran)
{
    unsigned char mac[6];
    unsigned char paket[102];
    SOCKET s;
    BOOL ya = TRUE;
    struct sockaddr_in tujuan;
    int i;
    char mac_teks[64];
    const char *pisah;

    if (!mac_atau_siaran) return -1;
    strncpy(mac_teks, mac_atau_siaran, sizeof(mac_teks) - 1);
    mac_teks[sizeof(mac_teks) - 1] = 0;
    pisah = strchr(mac_teks, '@');
    if (pisah) mac_teks[pisah - mac_teks] = 0;
    if (urai_mac(mac_teks, mac) != 0) return -1;

    memset(paket, 0xFF, 6);
    for (i = 0; i < 16; i++) memcpy(paket + 6 + i * 6, mac, 6);

    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return -1;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (char *)&ya, sizeof(ya));
    memset(&tujuan, 0, sizeof(tujuan));
    tujuan.sin_family = AF_INET;
    tujuan.sin_port = htons(9);
    tujuan.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    int terkirim = sendto(s, (char *)paket, 102, 0, (struct sockaddr *)&tujuan, sizeof(tujuan));
    closesocket(s);
    return terkirim == sizeof(paket) ? 0 : -1;
}
