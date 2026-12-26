#include "webrtc.h"

#define WIN32_LEAN_AND_MEAN
#define SECURITY_WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wincrypt.h>
#include <schannel.h>
#include <security.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "secur32.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "bcrypt.lib")

static SOCKET g_udp = INVALID_SOCKET;
static int g_porto = 0;
static char g_ip[64] = "127.0.0.1";
static char g_ip_lokal[64] = "127.0.0.1";
static struct sockaddr_in g_jauh;
static int g_ada_jauh = 0;
static int g_siap = 0;
static char g_ufrag_lokal[16];
static char g_sandi_lokal[32];
static char g_ufrag_jauh[64];
static char g_sandi_jauh[80];
static char g_sidik[96];
static PCCERT_CONTEXT g_sert = NULL;
static CredHandle g_kred;
static CtxtHandle g_konteks;
static int g_ada_kred = 0;
static int g_ada_konteks = 0;
static int g_dtls_siap = 0;
static unsigned char g_kunci_klien[16];
static unsigned char g_garam_klien[14];
static unsigned char g_kunci_server[16];
static unsigned char g_garam_server[14];
static unsigned char g_kunci_sesi[16];
static unsigned char g_kunci_auth[20];
static unsigned char g_garam_sesi[14];
static unsigned int g_roc = 0;
static unsigned short g_seq_lalu = 0;
static int g_pt = 103;
static void srtp_turunkan(const unsigned char *kunci, const unsigned char *garam, unsigned char label,
                          unsigned char *keluar, int n);
static unsigned short g_seq = 1;
static unsigned int g_ssrc = 0x534E4150;
static unsigned int g_waktu_rtp = 0;
static BCRYPT_ALG_HANDLE g_aes = NULL;
static unsigned char g_kumpul[16384];
static unsigned char g_kumpul_ada[16384];
static int g_kumpul_total = 0;
static int g_kumpul_seq = -1;
static unsigned char g_kumpul_kepala[13];

static void acak_teks(char *keluar, int n)
{
    static const char huruf[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    unsigned char buf[64];
    int i;
    BCryptGenRandom(NULL, buf, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    for (i = 0; i < n; i++) keluar[i] = huruf[buf[i] % 36];
    keluar[n] = 0;
}

static int sha256(const unsigned char *data, int n, unsigned char keluar[32])
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    DWORD obj_n = 0, cb = 0;
    unsigned char *obj = NULL;
    int ok = -1;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) return -1;
    BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&obj_n, sizeof(obj_n), &cb, 0);
    obj = (unsigned char *)malloc(obj_n);
    if (!obj) goto selesai;
    if (BCryptCreateHash(alg, &hash, obj, obj_n, NULL, 0, 0) != 0) goto selesai;
    if (BCryptHashData(hash, (PUCHAR)data, (ULONG)n, 0) != 0) goto selesai;
    if (BCryptFinishHash(hash, keluar, 32, 0) != 0) goto selesai;
    ok = 0;
selesai:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    free(obj);
    return ok;
}

static int hmac_sha1(const unsigned char *kunci, int kunci_n, const unsigned char *data, int n, unsigned char keluar[20])
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    DWORD obj_n = 0, cb = 0;
    unsigned char *obj = NULL;
    int ok = -1;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) return -1;
    BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&obj_n, sizeof(obj_n), &cb, 0);
    obj = (unsigned char *)malloc(obj_n);
    if (!obj) goto selesai;
    if (BCryptCreateHash(alg, &hash, obj, obj_n, (PUCHAR)kunci, (ULONG)kunci_n, 0) != 0) goto selesai;
    if (BCryptHashData(hash, (PUCHAR)data, (ULONG)n, 0) != 0) goto selesai;
    if (BCryptFinishHash(hash, keluar, 20, 0) != 0) goto selesai;
    ok = 0;
selesai:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    free(obj);
    return ok;
}

static int aes_cm(const unsigned char kunci[16], const unsigned char iv[16], unsigned char *data, int n)
{
    BCRYPT_KEY_HANDLE kunci_h = NULL;
    unsigned char blok[16], aliran[16], hitung[16];
    int i, j, pakai;
    ULONG hasil = 0;
    if (!g_aes) {
        if (BCryptOpenAlgorithmProvider(&g_aes, BCRYPT_AES_ALGORITHM, NULL, 0) != 0) return -1;
        BCryptSetProperty(g_aes, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_ECB, sizeof(BCRYPT_CHAIN_MODE_ECB), 0);
    }
    if (BCryptGenerateSymmetricKey(g_aes, &kunci_h, NULL, 0, (PUCHAR)kunci, 16, 0) != 0) return -1;
    memcpy(hitung, iv, 16);
    for (i = 0; i < n; i += 16) {
        if (BCryptEncrypt(kunci_h, hitung, 16, NULL, NULL, 0, aliran, 16, &hasil, 0) != 0) {
            BCryptDestroyKey(kunci_h);
            return -1;
        }
        pakai = n - i;
        if (pakai > 16) pakai = 16;
        for (j = 0; j < pakai; j++) data[i + j] ^= aliran[j];
        for (j = 15; j >= 0; j--) {
            if (++hitung[j]) break;
        }
        (void)blok;
    }
    BCryptDestroyKey(kunci_h);
    return 0;
}

static PCCERT_CONTEXT buat_sertifikat(void)
{
    CERT_NAME_BLOB nama;
    CRYPT_KEY_PROV_INFO prov;
    SYSTEMTIME mulai, akhir;
    BYTE nama_buf[128];
    DWORD nama_n = sizeof(nama_buf);
    memset(&prov, 0, sizeof(prov));
    prov.pwszContainerName = (LPWSTR)L"SnapDeskWebRtc";
    prov.pwszProvName = NULL;
    prov.dwProvType = PROV_RSA_FULL;
    prov.dwFlags = 0;
    prov.dwKeySpec = AT_KEYEXCHANGE;
    if (!CertStrToNameW(X509_ASN_ENCODING, L"CN=SnapDesk", CERT_X500_NAME_STR, NULL, nama_buf, &nama_n, NULL)) return NULL;
    nama.cbData = nama_n;
    nama.pbData = nama_buf;
    GetSystemTime(&mulai);
    akhir = mulai;
    akhir.wYear = (WORD)(akhir.wYear + 2);
    return CertCreateSelfSignCertificate(0, &nama, 0, &prov, NULL, &mulai, &akhir, NULL);
}

static void sidik_sertifikat(void)
{
    unsigned char hash[32];
    int i;
    g_sidik[0] = 0;
    if (!g_sert || sha256(g_sert->pbCertEncoded, (int)g_sert->cbCertEncoded, hash) != 0) return;
    for (i = 0; i < 32; i++) {
        sprintf(g_sidik + i * 3, i == 31 ? "%02X" : "%02X:", hash[i]);
    }
}

static int ambil_nilai(const char *sdp, const char *kunci, char *keluar, int ukuran)
{
    const char *p = strstr(sdp, kunci);
    int i = 0;
    if (!p) return -1;
    p += strlen(kunci);
    while (*p && *p != '\r' && *p != '\n' && i + 1 < ukuran) keluar[i++] = *p++;
    keluar[i] = 0;
    return i > 0 ? 0 : -1;
}

int sd_webrtc_siapkan(void)
{
    struct sockaddr_in alamat;
    SCHANNEL_CRED sc;
    TimeStamp habis;
    SECURITY_STATUS st;
    if (g_siap) return 0;
    if (g_udp != INVALID_SOCKET) {
        closesocket(g_udp);
        g_udp = INVALID_SOCKET;
    }
    g_udp = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_udp == INVALID_SOCKET) return -1;
    memset(&alamat, 0, sizeof(alamat));
    alamat.sin_family = AF_INET;
    alamat.sin_addr.s_addr = htonl(INADDR_ANY);
    alamat.sin_port = 0;
    if (bind(g_udp, (struct sockaddr *)&alamat, sizeof(alamat)) != 0) return -1;
    {
        int n = sizeof(alamat);
        getsockname(g_udp, (struct sockaddr *)&alamat, &n);
        g_porto = ntohs(alamat.sin_port);
    }
    {
        u_long nonblok = 1;
        ioctlsocket(g_udp, FIONBIO, &nonblok);
    }
    acak_teks(g_ufrag_lokal, 8);
    acak_teks(g_sandi_lokal, 24);
    g_sert = buat_sertifikat();
    if (!g_sert) return -1;
    sidik_sertifikat();
    memset(&sc, 0, sizeof(sc));
    sc.dwVersion = SCHANNEL_CRED_VERSION;
    sc.cCreds = 1;
    sc.paCred = &g_sert;
    sc.grbitEnabledProtocols = SP_PROT_DTLS1_2_SERVER;
    sc.dwFlags = SCH_CRED_NO_SYSTEM_MAPPER;
    st = AcquireCredentialsHandleA(NULL, (LPSTR)UNISP_NAME_A, SECPKG_CRED_INBOUND, NULL, &sc, NULL, NULL, &g_kred, &habis);
    if (st != SEC_E_OK) return -1;
    g_ada_kred = 1;
    g_siap = 1;
    return 0;
}

void sd_webrtc_tutup(void)
{
    if (g_ada_konteks) {
        DeleteSecurityContext(&g_konteks);
        g_ada_konteks = 0;
    }
    if (g_ada_kred) {
        FreeCredentialsHandle(&g_kred);
        g_ada_kred = 0;
    }
    if (g_sert) {
        CertFreeCertificateContext(g_sert);
        g_sert = NULL;
    }
    if (g_udp != INVALID_SOCKET) {
        closesocket(g_udp);
        g_udp = INVALID_SOCKET;
    }
    g_siap = 0;
    g_dtls_siap = 0;
    g_ada_jauh = 0;
}

int sd_webrtc_porto(void)
{
    return g_porto;
}

void sd_webrtc_atur_ip(const char *ip)
{
    if (ip && ip[0]) {
        strncpy(g_ip, ip, sizeof(g_ip) - 1);
        g_ip[sizeof(g_ip) - 1] = 0;
    }
}

void sd_webrtc_atur_ip_lokal(const char *ip)
{
    if (ip && ip[0]) {
        strncpy(g_ip_lokal, ip, sizeof(g_ip_lokal) - 1);
        g_ip_lokal[sizeof(g_ip_lokal) - 1] = 0;
    }
}

int sd_webrtc_jawab(const char *tawar_sdp, char *jawab_sdp, int ukuran)
{
    sd_webrtc_tutup();
    if (sd_webrtc_siapkan() != 0) return -1;
    ambil_nilai(tawar_sdp, "a=ice-ufrag:", g_ufrag_jauh, sizeof(g_ufrag_jauh));
    ambil_nilai(tawar_sdp, "a=ice-pwd:", g_sandi_jauh, sizeof(g_sandi_jauh));
    g_pt = 103;
    {
        const char *p = tawar_sdp;
        while (p && (p = strstr(p, "a=rtpmap:")) != NULL) {
            int pt = atoi(p + 9);
            if (strstr(p, " H264/90000")) {
                const char *fmtp;
                const char *akhir;
                char pola[32];
                snprintf(pola, sizeof(pola), "a=fmtp:%d", pt);
                fmtp = strstr(tawar_sdp, pola);
                akhir = fmtp ? strchr(fmtp, '\n') : NULL;
                if (fmtp && strstr(fmtp, "packetization-mode=1") && (!akhir || strstr(fmtp, "packetization-mode=1") < akhir) &&
                    strstr(fmtp, "42001f") && (!akhir || strstr(fmtp, "42001f") < akhir)) {
                    g_pt = pt;
                    break;
                }
            }
            p += 9;
        }
    }
    snprintf(jawab_sdp, (size_t)ukuran,
             "v=0\r\n"
             "o=- 1 1 IN IP4 %s\r\n"
             "s=-\r\n"
             "t=0 0\r\n"
             "a=group:BUNDLE 0\r\n"
             "a=msid-semantic: WMS snapdesk\r\n"
             "m=video 9 UDP/TLS/RTP/SAVPF %d\r\n"
             "c=IN IP4 %s\r\n"
             "a=rtcp:9 IN IP4 0.0.0.0\r\n"
             "a=ice-ufrag:%s\r\n"
             "a=ice-pwd:%s\r\n"
             "a=fingerprint:sha-256 %s\r\n"
             "a=setup:passive\r\n"
             "a=mid:0\r\n"
             "a=sendonly\r\n"
             "a=msid:snapdesk video\r\n"
             "a=rtcp-mux\r\n"
             "a=rtpmap:%d H264/90000\r\n"
             "a=fmtp:%d level-asymmetry-allowed=1;packetization-mode=1;profile-level-id=42001f\r\n"
             "a=ssrc:1397637456 cname:snapdesk\r\n"
             "a=ssrc:1397637456 msid:snapdesk video\r\n"
             "a=candidate:1 1 UDP 2130706431 %s %d typ host\r\n"
             "a=candidate:2 1 UDP 2130706430 %s %d typ host\r\n",
             g_ip, g_pt, g_ip, g_ufrag_lokal, g_sandi_lokal, g_sidik, g_pt, g_pt,
             g_ip, g_porto, g_ip_lokal, g_porto);
    return 0;
}

int sd_webrtc_ice_jauh(const char *kandidat)
{
    char ip[64];
    int porto = 0;
    const char *p;
    if (!kandidat) return -1;
    p = strstr(kandidat, " UDP ");
    if (!p) p = strstr(kandidat, " udp ");
    if (!p) return -1;
    if (sscanf(p, "%*s %*d %63s %d", ip, &porto) != 2) {
        if (sscanf(kandidat, "candidate:%*s %*d %*s %*d %63s %d", ip, &porto) != 2) return -1;
    }
    memset(&g_jauh, 0, sizeof(g_jauh));
    g_jauh.sin_family = AF_INET;
    g_jauh.sin_port = htons((u_short)porto);
    g_ada_jauh = InetPtonA(AF_INET, ip, &g_jauh.sin_addr) == 1 &&
                 g_jauh.sin_addr.s_addr != INADDR_NONE;
    return g_ada_jauh ? 0 : -1;
}

static unsigned int crc32_stun(const unsigned char *data, int n)
{
    unsigned int crc = 0xFFFFFFFFu;
    int i, b;
    for (i = 0; i < n; i++) {
        crc ^= data[i];
        for (b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320u & (unsigned int)-(int)(crc & 1));
    }
    return crc ^ 0xFFFFFFFFu;
}

static void stun_jawab(const unsigned char *req, int n, struct sockaddr_in *dari)
{
    unsigned char jawab[128];
    unsigned char hmac[20];
    unsigned int sidik;
    int panjang;
    if (n < 20) return;
    memset(jawab, 0, sizeof(jawab));
    jawab[0] = 0x01;
    jawab[1] = 0x01;
    jawab[4] = 0x21;
    jawab[5] = 0x12;
    jawab[6] = 0xA4;
    jawab[7] = 0x42;
    memcpy(jawab + 8, req + 8, 12);
    jawab[20] = 0x00;
    jawab[21] = 0x20;
    jawab[22] = 0x00;
    jawab[23] = 0x08;
    jawab[24] = 0x00;
    jawab[25] = 0x01;
    {
        unsigned short porto = (unsigned short)(ntohs(dari->sin_port) ^ 0x2112);
        unsigned int alamat = ntohl(dari->sin_addr.s_addr) ^ 0x2112A442u;
        jawab[26] = (unsigned char)(porto >> 8);
        jawab[27] = (unsigned char)porto;
        jawab[28] = (unsigned char)(alamat >> 24);
        jawab[29] = (unsigned char)(alamat >> 16);
        jawab[30] = (unsigned char)(alamat >> 8);
        jawab[31] = (unsigned char)alamat;
    }
    panjang = 32;
    jawab[2] = 0;
    jawab[3] = (unsigned char)(panjang - 20 + 24);
    if (hmac_sha1((unsigned char *)g_sandi_lokal, (int)strlen(g_sandi_lokal), jawab, panjang, hmac) == 0) {
        jawab[panjang] = 0x00;
        jawab[panjang + 1] = 0x08;
        jawab[panjang + 2] = 0x00;
        jawab[panjang + 3] = 0x14;
        memcpy(jawab + panjang + 4, hmac, 20);
        panjang += 24;
    }
    jawab[2] = 0;
    jawab[3] = (unsigned char)(panjang - 20 + 8);
    sidik = crc32_stun(jawab, panjang) ^ 0x5354554Eu;
    jawab[panjang] = 0x80;
    jawab[panjang + 1] = 0x28;
    jawab[panjang + 2] = 0x00;
    jawab[panjang + 3] = 0x04;
    jawab[panjang + 4] = (unsigned char)(sidik >> 24);
    jawab[panjang + 5] = (unsigned char)(sidik >> 16);
    jawab[panjang + 6] = (unsigned char)(sidik >> 8);
    jawab[panjang + 7] = (unsigned char)sidik;
    panjang += 8;
    jawab[2] = 0;
    jawab[3] = (unsigned char)(panjang - 20);
    sendto(g_udp, (char *)jawab, panjang, 0, (struct sockaddr *)dari, sizeof(*dari));
    g_jauh = *dari;
    g_ada_jauh = 1;
}

static int dtls_langkah(const unsigned char *masuk, int n)
{
    SecBuffer in_buf[4], out_buf[1];
    struct {
        unsigned short ukuran;
        unsigned short daftar[1];
    } profil;
    SecBufferDesc in_desc, out_desc;
    ULONG attr = 0;
    TimeStamp habis;
    SECURITY_STATUS st;
    DWORD bendera = ASC_REQ_SEQUENCE_DETECT | ASC_REQ_REPLAY_DETECT | ASC_REQ_CONFIDENTIALITY | ASC_REQ_ALLOCATE_MEMORY | ASC_REQ_DATAGRAM;

    in_buf[0].pvBuffer = (void *)masuk;
    in_buf[0].cbBuffer = (ULONG)n;
    in_buf[0].BufferType = SECBUFFER_TOKEN;
    in_buf[1].pvBuffer = NULL;
    in_buf[1].cbBuffer = 0;
    in_buf[1].BufferType = SECBUFFER_EMPTY;
    in_buf[2].pvBuffer = &g_jauh;
    in_buf[2].cbBuffer = sizeof(g_jauh);
    in_buf[2].BufferType = SECBUFFER_EXTRA;
    profil.ukuran = sizeof(unsigned short);
    profil.daftar[0] = htons(0x0001);
    in_buf[3].pvBuffer = &profil;
    in_buf[3].cbBuffer = sizeof(profil);
    in_buf[3].BufferType = SECBUFFER_SRTP_PROTECTION_PROFILES;
    in_desc.ulVersion = SECBUFFER_VERSION;
    in_desc.cBuffers = 4;
    in_desc.pBuffers = in_buf;

    out_buf[0].pvBuffer = NULL;
    out_buf[0].cbBuffer = 0;
    out_buf[0].BufferType = SECBUFFER_TOKEN;
    out_desc.ulVersion = SECBUFFER_VERSION;
    out_desc.cBuffers = 1;
    out_desc.pBuffers = out_buf;

    st = AcceptSecurityContext(&g_kred, g_ada_konteks ? &g_konteks : NULL, &in_desc, bendera, 0,
                               &g_konteks, &out_desc, &attr, &habis);
    if (st == SEC_E_OK || st == SEC_I_CONTINUE_NEEDED || st == SEC_I_MESSAGE_FRAGMENT) g_ada_konteks = 1;
    if (out_buf[0].cbBuffer > 0 && g_ada_jauh) {
        sendto(g_udp, (char *)out_buf[0].pvBuffer, (int)out_buf[0].cbBuffer, 0, (struct sockaddr *)&g_jauh, sizeof(g_jauh));
        if (out_buf[0].pvBuffer) FreeContextBuffer(out_buf[0].pvBuffer);
    }
    if (st == SEC_I_CONTINUE_NEEDED && out_buf[0].cbBuffer > 0 && out_buf[0].cbBuffer < 40) {
        int putaran;
        for (putaran = 0; putaran < 6; putaran++) {
            out_buf[0].pvBuffer = NULL;
            out_buf[0].cbBuffer = 0;
            out_buf[0].BufferType = SECBUFFER_TOKEN;
            st = AcceptSecurityContext(&g_kred, &g_konteks, NULL, bendera, 0, &g_konteks, &out_desc, &attr, &habis);
            if (out_buf[0].cbBuffer > 0 && g_ada_jauh) {
                sendto(g_udp, (char *)out_buf[0].pvBuffer, (int)out_buf[0].cbBuffer, 0, (struct sockaddr *)&g_jauh, sizeof(g_jauh));
                if (out_buf[0].pvBuffer) FreeContextBuffer(out_buf[0].pvBuffer);
            } else {
                break;
            }
        }
    }
    while (st == SEC_I_MESSAGE_FRAGMENT) {
        out_buf[0].pvBuffer = NULL;
        out_buf[0].cbBuffer = 0;
        out_buf[0].BufferType = SECBUFFER_TOKEN;
        st = AcceptSecurityContext(&g_kred, &g_konteks, NULL, bendera, 0, &g_konteks, &out_desc, &attr, &habis);
        if (out_buf[0].cbBuffer > 0 && g_ada_jauh) {
            sendto(g_udp, (char *)out_buf[0].pvBuffer, (int)out_buf[0].cbBuffer, 0, (struct sockaddr *)&g_jauh, sizeof(g_jauh));
            if (out_buf[0].pvBuffer) FreeContextBuffer(out_buf[0].pvBuffer);
        }
    }
    if (st == SEC_E_OK) {
        unsigned char bahan[60];
        SecPkgContext_KeyingMaterialInfo info;
        SecPkgContext_KeyingMaterial km;
        SecPkgContext_SrtpParameters srtp;
        memset(&info, 0, sizeof(info));
        memset(&km, 0, sizeof(km));
        memset(&srtp, 0, sizeof(srtp));
        info.pszLabel = (LPSTR)"EXTRACTOR-dtls_srtp";
        info.cbLabel = (WORD)(strlen(info.pszLabel) + 1);
        info.cbKeyingMaterial = sizeof(bahan);
        if (SetContextAttributes(&g_konteks, SECPKG_ATTR_KEYING_MATERIAL_INFO, &info, sizeof(info)) != SEC_E_OK) return -1;
        if (QueryContextAttributes(&g_konteks, SECPKG_ATTR_KEYING_MATERIAL, &km) != SEC_E_OK) return -1;
        if (km.cbKeyingMaterial < sizeof(bahan) || !km.pbKeyingMaterial) {
            if (km.pbKeyingMaterial) FreeContextBuffer(km.pbKeyingMaterial);
            return -1;
        }
        memcpy(bahan, km.pbKeyingMaterial, sizeof(bahan));
        FreeContextBuffer(km.pbKeyingMaterial);
        memcpy(g_kunci_klien, bahan, 16);
        memcpy(g_kunci_server, bahan + 16, 16);
        memcpy(g_garam_klien, bahan + 32, 14);
        memcpy(g_garam_server, bahan + 46, 14);
        srtp_turunkan(g_kunci_server, g_garam_server, 0x00, g_kunci_sesi, 16);
        srtp_turunkan(g_kunci_server, g_garam_server, 0x01, g_kunci_auth, 20);
        srtp_turunkan(g_kunci_server, g_garam_server, 0x02, g_garam_sesi, 14);
        QueryContextAttributes(&g_konteks, SECPKG_ATTR_SRTP_PARAMETERS, &srtp);
        g_dtls_siap = 1;
        g_roc = 0;
        g_seq_lalu = 0;
        return 0;
    }
    return st == SEC_I_CONTINUE_NEEDED ? 1 : -1;
}

int sd_webrtc_layani(void)
{
    unsigned char buf[2048];
    struct sockaddr_in dari;
    int dari_n = sizeof(dari);
    int n;
    if (g_udp == INVALID_SOCKET) return 0;
    n = recvfrom(g_udp, (char *)buf, sizeof(buf), 0, (struct sockaddr *)&dari, &dari_n);
    if (n <= 0) return 0;
    if (n >= 20 && buf[0] == 0x00 && buf[1] == 0x01) {
        stun_jawab(buf, n, &dari);
        return 1;
    }
    if (n > 13 && buf[0] >= 20 && buf[0] <= 63) {
        g_jauh = dari;
        g_ada_jauh = 1;
        if (buf[0] == 22 && n >= 25) {
            int hs_len = (buf[14] << 16) | (buf[15] << 8) | buf[16];
            int msg_seq = (buf[17] << 8) | buf[18];
            int frag_off = (buf[19] << 16) | (buf[20] << 8) | buf[21];
            int frag_len = (buf[22] << 16) | (buf[23] << 8) | buf[24];
            if ((frag_off != 0 || frag_len != hs_len) && hs_len > 0 && hs_len < 16000 && frag_len > 0 && frag_off + frag_len <= hs_len && 25 + frag_len <= n) {
                int i, lengkap = 1;
                if (g_kumpul_seq != msg_seq || g_kumpul_total != hs_len) {
                    memset(g_kumpul_ada, 0, sizeof(g_kumpul_ada));
                    g_kumpul_seq = msg_seq;
                    g_kumpul_total = hs_len;
                    memcpy(g_kumpul_kepala, buf, 13);
                }
                memcpy(g_kumpul + frag_off, buf + 25, (size_t)frag_len);
                memset(g_kumpul_ada + frag_off, 1, (size_t)frag_len);
                for (i = 0; i < hs_len; i++) if (!g_kumpul_ada[i]) { lengkap = 0; break; }
                if (!lengkap) return 1;
                {
                    unsigned char utuh[16400];
                    int rekam = 12 + hs_len;
                    memcpy(utuh, g_kumpul_kepala, 13);
                    utuh[11] = (unsigned char)(rekam >> 8);
                    utuh[12] = (unsigned char)rekam;
                    utuh[13] = buf[13];
                    utuh[14] = (unsigned char)(hs_len >> 16);
                    utuh[15] = (unsigned char)(hs_len >> 8);
                    utuh[16] = (unsigned char)hs_len;
                    utuh[17] = buf[17];
                    utuh[18] = buf[18];
                    utuh[19] = 0;
                    utuh[20] = 0;
                    utuh[21] = 0;
                    utuh[22] = (unsigned char)(hs_len >> 16);
                    utuh[23] = (unsigned char)(hs_len >> 8);
                    utuh[24] = (unsigned char)hs_len;
                    memcpy(utuh + 25, g_kumpul, (size_t)hs_len);
                    dtls_langkah(utuh, 25 + hs_len);
                    g_kumpul_seq = -1;
                    return 1;
                }
            }
        }
        dtls_langkah(buf, n);
        return 1;
    }
    return 1;
}

int sd_webrtc_siap_kirim(void)
{
    return g_dtls_siap && g_ada_jauh;
}

static void srtp_turunkan(const unsigned char *kunci, const unsigned char *garam, unsigned char label,
                          unsigned char *keluar, int n)
{
    unsigned char iv[16];
    unsigned char nol[64];
    memset(iv, 0, 16);
    memcpy(iv, garam, 14);
    iv[7] ^= label;
    memset(nol, 0, (size_t)n);
    memcpy(keluar, nol, (size_t)n);
    aes_cm(kunci, iv, keluar, n);
}

static int kirim_rtp(const unsigned char *muatan, int n, int tanda)
{
    unsigned char paket[65536];
    unsigned char iv[16];
    unsigned char auth[20];
    unsigned char bahan_auth[65536];
    if (n + 12 + 10 > (int)sizeof(paket)) return -1;
    if (g_seq_lalu && g_seq < g_seq_lalu) g_roc++;
    g_seq_lalu = g_seq;
    paket[0] = 0x80;
    paket[1] = (unsigned char)(g_pt | (tanda ? 0x80 : 0));
    paket[2] = (unsigned char)(g_seq >> 8);
    paket[3] = (unsigned char)g_seq;
    paket[4] = (unsigned char)(g_waktu_rtp >> 24);
    paket[5] = (unsigned char)(g_waktu_rtp >> 16);
    paket[6] = (unsigned char)(g_waktu_rtp >> 8);
    paket[7] = (unsigned char)g_waktu_rtp;
    paket[8] = (unsigned char)(g_ssrc >> 24);
    paket[9] = (unsigned char)(g_ssrc >> 16);
    paket[10] = (unsigned char)(g_ssrc >> 8);
    paket[11] = (unsigned char)g_ssrc;
    memcpy(paket + 12, muatan, (size_t)n);
    memset(iv, 0, 16);
    memcpy(iv, g_garam_sesi, 14);
    iv[4] ^= paket[8];
    iv[5] ^= paket[9];
    iv[6] ^= paket[10];
    iv[7] ^= paket[11];
    iv[10] ^= (unsigned char)(g_roc >> 8);
    iv[11] ^= (unsigned char)g_roc;
    iv[12] ^= (unsigned char)(g_seq >> 8);
    iv[13] ^= (unsigned char)g_seq;
    if (aes_cm(g_kunci_sesi, iv, paket + 12, n) != 0) return -1;
    memcpy(bahan_auth, paket, (size_t)(12 + n));
    bahan_auth[12 + n] = (unsigned char)(g_roc >> 24);
    bahan_auth[13 + n] = (unsigned char)(g_roc >> 16);
    bahan_auth[14 + n] = (unsigned char)(g_roc >> 8);
    bahan_auth[15 + n] = (unsigned char)g_roc;
    if (hmac_sha1(g_kunci_auth, 20, bahan_auth, 16 + n, auth) != 0) return -1;
    memcpy(paket + 12 + n, auth, 10);
    sendto(g_udp, (char *)paket, 12 + n + 10, 0, (struct sockaddr *)&g_jauh, sizeof(g_jauh));
    g_seq++;
    return 0;
}

int sd_webrtc_kirim_h264(const unsigned char *data, int ukuran, int kunci)
{
    int i = 0;
    if (!sd_webrtc_siap_kirim() || !data || ukuran <= 0) return -1;
    g_waktu_rtp += 3000;
    while (i + 3 < ukuran) {
        int awal = -1, akhir;
        if (data[i] == 0 && data[i + 1] == 0 && data[i + 2] == 1) awal = i + 3;
        else if (i + 4 < ukuran && data[i] == 0 && data[i + 1] == 0 && data[i + 2] == 0 && data[i + 3] == 1) awal = i + 4;
        if (awal < 0) {
            i++;
            continue;
        }
        akhir = awal;
        while (akhir + 3 < ukuran) {
            if (data[akhir] == 0 && data[akhir + 1] == 0 && (data[akhir + 2] == 1 || (data[akhir + 2] == 0 && data[akhir + 3] == 1))) break;
            akhir++;
        }
        if (akhir + 3 >= ukuran) akhir = ukuran;
        {
            int nal = akhir - awal;
            const unsigned char *p = data + awal;
            if (nal <= 1100) {
                kirim_rtp(p, nal, akhir >= ukuran);
            } else {
                unsigned char fu[1300];
                int sisa = nal - 1;
                int of = 1;
                int pertama = 1;
                while (sisa > 0) {
                    int potong = sisa > 1100 ? 1100 : sisa;
                    fu[0] = (unsigned char)((p[0] & 0xE0) | 28);
                    fu[1] = (unsigned char)((p[0] & 0x1F) | (pertama ? 0x80 : 0) | ((sisa - potong) == 0 ? 0x40 : 0));
                    memcpy(fu + 2, p + of, (size_t)potong);
                    kirim_rtp(fu, potong + 2, (sisa - potong) == 0 && akhir >= ukuran);
                    of += potong;
                    sisa -= potong;
                    pertama = 0;
                }
            }
        }
        i = akhir;
    }
    (void)kunci;
    return 0;
}
