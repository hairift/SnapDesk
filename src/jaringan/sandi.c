#include "sandi.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* SHA-1 mandiri untuk jabat tangan WebSocket (RFC 6455). */
static uint32_t putar_kiri(uint32_t n, int b)
{
    return (n << b) | (n >> (32 - b));
}

int sd_sha1(const unsigned char *data, size_t panjang, unsigned char keluar[20])
{
    uint32_t h0 = 0x67452301, h1 = 0xEFCDAB89, h2 = 0x98BADCFE, h3 = 0x10325476, h4 = 0xC3D2E1F0;
    unsigned char blok[64];
    uint64_t bit_panjang = (uint64_t)panjang * 8;
    size_t i, sisa = panjang;
    const unsigned char *p = data;
    int tahap_akhir = 0;
    int sudah_satu = 0;

    while (!tahap_akhir) {
        size_t ambil = sisa > 64 ? 64 : sisa;
        memset(blok, 0, 64);
        if (ambil) memcpy(blok, p, ambil);
        p += ambil;
        sisa -= ambil;

        if (ambil < 64) {
            if (!sudah_satu) {
                blok[ambil] = 0x80;
                sudah_satu = 1;
            }
            if (ambil >= 56) {
                /* blok ini penuh padding awal, lanjut satu blok lagi */
            } else {
                for (i = 0; i < 8; i++) {
                    blok[63 - i] = (unsigned char)(bit_panjang >> (8 * i));
                }
                tahap_akhir = 1;
            }
        }

        {
            uint32_t w[80];
            uint32_t a, b, c, d, e, f, k, t;
            for (i = 0; i < 16; i++) {
                w[i] = ((uint32_t)blok[i * 4] << 24) | ((uint32_t)blok[i * 4 + 1] << 16) |
                       ((uint32_t)blok[i * 4 + 2] << 8) | (uint32_t)blok[i * 4 + 3];
            }
            for (i = 16; i < 80; i++) {
                w[i] = putar_kiri(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
            }
            a = h0; b = h1; c = h2; d = h3; e = h4;
            for (i = 0; i < 80; i++) {
                if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999; }
                else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
                else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
                else { f = b ^ c ^ d; k = 0xCA62C1D6; }
                t = putar_kiri(a, 5) + f + e + k + w[i];
                e = d; d = c; c = putar_kiri(b, 30); b = a; a = t;
            }
            h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
        }

        if (!tahap_akhir && ambil < 64 && sudah_satu && ambil >= 56) {
            /* proses blok padding tanpa panjang, lalu blok panjang */
            memset(blok, 0, 64);
            for (i = 0; i < 8; i++) blok[63 - i] = (unsigned char)(bit_panjang >> (8 * i));
            {
                uint32_t w[80];
                uint32_t a, b, c, d, e, f, k, t;
                for (i = 0; i < 16; i++) {
                    w[i] = ((uint32_t)blok[i * 4] << 24) | ((uint32_t)blok[i * 4 + 1] << 16) |
                           ((uint32_t)blok[i * 4 + 2] << 8) | (uint32_t)blok[i * 4 + 3];
                }
                for (i = 16; i < 80; i++) w[i] = putar_kiri(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
                a = h0; b = h1; c = h2; d = h3; e = h4;
                for (i = 0; i < 80; i++) {
                    if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999; }
                    else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
                    else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
                    else { f = b ^ c ^ d; k = 0xCA62C1D6; }
                    t = putar_kiri(a, 5) + f + e + k + w[i];
                    e = d; d = c; c = putar_kiri(b, 30); b = a; a = t;
                }
                h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
            }
            tahap_akhir = 1;
        }
    }

    keluar[0] = (unsigned char)(h0 >> 24); keluar[1] = (unsigned char)(h0 >> 16);
    keluar[2] = (unsigned char)(h0 >> 8); keluar[3] = (unsigned char)h0;
    keluar[4] = (unsigned char)(h1 >> 24); keluar[5] = (unsigned char)(h1 >> 16);
    keluar[6] = (unsigned char)(h1 >> 8); keluar[7] = (unsigned char)h1;
    keluar[8] = (unsigned char)(h2 >> 24); keluar[9] = (unsigned char)(h2 >> 16);
    keluar[10] = (unsigned char)(h2 >> 8); keluar[11] = (unsigned char)h2;
    keluar[12] = (unsigned char)(h3 >> 24); keluar[13] = (unsigned char)(h3 >> 16);
    keluar[14] = (unsigned char)(h3 >> 8); keluar[15] = (unsigned char)h3;
    keluar[16] = (unsigned char)(h4 >> 24); keluar[17] = (unsigned char)(h4 >> 16);
    keluar[18] = (unsigned char)(h4 >> 8); keluar[19] = (unsigned char)h4;
    return 0;
}

int sd_base64(const unsigned char *data, size_t panjang, char *keluar, size_t ukuran)
{
    static const char tabel[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i = 0, o = 0;
    while (i < panjang) {
        size_t sisa = panjang - i;
        unsigned int n = (unsigned int)data[i] << 16;
        if (sisa > 1) n |= (unsigned int)data[i + 1] << 8;
        if (sisa > 2) n |= (unsigned int)data[i + 2];
        if (o + 4 >= ukuran) return -1;
        keluar[o++] = tabel[(n >> 18) & 63];
        keluar[o++] = tabel[(n >> 12) & 63];
        keluar[o++] = (sisa > 1) ? tabel[(n >> 6) & 63] : '=';
        keluar[o++] = (sisa > 2) ? tabel[n & 63] : '=';
        i += 3;
    }
    if (o >= ukuran) return -1;
    keluar[o] = 0;
    return (int)o;
}

int sd_websocket_kunci(const char *kunci_klien, char *keluar, size_t ukuran)
{
    char gabung[128];
    unsigned char hash[20];
    snprintf(gabung, sizeof(gabung), "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", kunci_klien);
    sd_sha1((unsigned char *)gabung, strlen(gabung), hash);
    return sd_base64(hash, 20, keluar, ukuran);
}
