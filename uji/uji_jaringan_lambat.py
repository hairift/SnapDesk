import json
import os
import socket
import struct
import threading
import time
import urllib.request
from pathlib import Path

HOST = ("127.0.0.1", 7455)
PROXY = ("127.0.0.1", 7466)
BATAS_BPS = 250000
PENGATURAN = Path(os.environ["APPDATA"]) / "SnapDesk" / "pengaturan.txt"


def token_sesi():
    token = ""
    kode = ""
    for baris in PENGATURAN.read_text(encoding="utf-8").splitlines():
        if baris.startswith("token="):
            token = baris.split("=", 1)[1]
        if baris.startswith("kode="):
            kode = baris.split("=", 1)[1]
    return kode, token


def pipa(sumber, tujuan, batas):
    jendela = time.time()
    terkirim = 0
    try:
        while True:
            data = sumber.recv(16384)
            if not data:
                break
            if batas:
                sekarang = time.time()
                if sekarang - jendela >= 1:
                    jendela = sekarang
                    terkirim = 0
                if terkirim + len(data) > batas:
                    time.sleep(max(0, 1 - (sekarang - jendela)))
                    jendela = time.time()
                    terkirim = 0
            tujuan.sendall(data)
            terkirim += len(data)
    except OSError:
        pass
    finally:
        try:
            tujuan.shutdown(socket.SHUT_WR)
        except OSError:
            pass


def layani_proxy(klien):
    host = socket.create_connection(HOST, timeout=5)
    threading.Thread(target=pipa, args=(klien, host, 0), daemon=True).start()
    pipa(host, klien, BATAS_BPS)
    klien.close()
    host.close()


def jalankan_proxy(siap):
    dengar = socket.socket()
    dengar.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    dengar.bind(PROXY)
    dengar.listen(4)
    siap.set()
    dengar.settimeout(12)
    try:
        while True:
            klien, _ = dengar.accept()
            threading.Thread(target=layani_proxy, args=(klien,), daemon=True).start()
    except socket.timeout:
        pass
    dengar.close()


def masuk(kode):
    req = urllib.request.Request(
        "http://127.0.0.1:7455/api/masuk",
        data=json.dumps({"kode": kode}).encode(),
        method="POST",
    )
    req.add_header("Content-Type", "application/json")
    urllib.request.urlopen(req, timeout=5).read()


def ws_buka(token, porto):
    s = socket.create_connection(("127.0.0.1", porto), timeout=5)
    s.sendall(
        (
            "GET /ws HTTP/1.1\r\nHost: 127.0.0.1:"
            + str(porto)
            + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
            "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
            "Sec-WebSocket-Version: 13\r\nCookie: snapdesk="
            + token
            + "\r\n\r\n"
        ).encode()
    )
    kepala = b""
    while b"\r\n\r\n" not in kepala:
        kepala += s.recv(1024)
    return s


def ws_terima(s):
    h = s.recv(2)
    if len(h) < 2:
        return None
    n = h[1] & 0x7F
    if n == 126:
        n = struct.unpack("!H", s.recv(2))[0]
    elif n == 127:
        n = struct.unpack("!Q", s.recv(8))[0]
    data = b""
    while len(data) < n:
        potong = s.recv(n - len(data))
        if not potong:
            break
        data += potong
    return data


def ukur(porto, token, detik):
    s = ws_buka(token, porto)
    s.settimeout(2)
    akhir = time.time() + detik
    bingkai = 0
    tunda = []
    terakhir = time.time()
    while time.time() < akhir:
        try:
            data = ws_terima(s)
        except socket.timeout:
            continue
        if not data:
            break
        if data[0] in (1, 4):
            sekarang = time.time()
            tunda.append(sekarang - terakhir)
            terakhir = sekarang
            bingkai += 1
    s.close()
    rata = sum(tunda) / len(tunda) if tunda else 0
    maks = max(tunda) if tunda else 0
    return bingkai, rata, maks


def main():
    kode, token = token_sesi()
    masuk(kode)
    siap = threading.Event()
    threading.Thread(target=jalankan_proxy, args=(siap,), daemon=True).start()
    siap.wait(3)
    langsung = ukur(7455, token, 4)
    lambat = ukur(7466, token, 6)
    print("langsung bingkai", langsung[0], "jeda_rata", round(langsung[1], 3), "jeda_maks", round(langsung[2], 3))
    print("lambat bingkai", lambat[0], "jeda_rata", round(lambat[1], 3), "jeda_maks", round(lambat[2], 3))
    if lambat[0] < 1:
        print("jaringan lambat gagal: tidak ada bingkai")
        return 1
    if lambat[2] > 4:
        print("jaringan lambat gagal: jeda terlalu besar, frame lama mungkin menumpuk")
        return 1
    print("jaringan lambat lulus")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
