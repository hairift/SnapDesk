import json
import os
import socket
import struct
import time
import urllib.request
from pathlib import Path

DASAR = "http://127.0.0.1:7455"
PENGATURAN = Path(os.environ["APPDATA"]) / "SnapDesk" / "pengaturan.txt"
gagal = 0


def catat(nama, syarat, detail=""):
    global gagal
    if syarat:
        print("OK", nama)
    else:
        gagal += 1
        print("GAGAL", nama, detail)


def token_sesi():
    token = ""
    kode = ""
    for baris in PENGATURAN.read_text(encoding="utf-8").splitlines():
        if baris.startswith("token="):
            token = baris.split("=", 1)[1]
        if baris.startswith("kode="):
            kode = baris.split("=", 1)[1]
    return kode, token


def masuk(kode):
    req = urllib.request.Request(
        DASAR + "/api/masuk",
        data=json.dumps({"kode": kode}).encode(),
        method="POST",
    )
    req.add_header("Content-Type", "application/json")
    urllib.request.urlopen(req, timeout=5).read()


def ws_buka(token):
    s = socket.create_connection(("127.0.0.1", 7455), timeout=5)
    kunci = "dGhlIHNhbXBsZSBub25jZQ=="
    s.sendall(
        (
            "GET /ws HTTP/1.1\r\nHost: 127.0.0.1:7455\r\nUpgrade: websocket\r\n"
            "Connection: Upgrade\r\nSec-WebSocket-Key: "
            + kunci
            + "\r\nSec-WebSocket-Version: 13\r\nCookie: snapdesk="
            + token
            + "\r\n\r\n"
        ).encode()
    )
    kepala = b""
    while b"\r\n\r\n" not in kepala:
        kepala += s.recv(1024)
    return s


def ws_kirim_teks(s, teks):
    data = teks.encode()
    topeng = b"\x01\x02\x03\x04"
    bingkai = bytearray([0x81, 0x80 | len(data)])
    bingkai.extend(topeng)
    bingkai.extend(bytes(b ^ topeng[i % 4] for i, b in enumerate(data)))
    s.sendall(bingkai)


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


def kumpul(s, detik):
    akhir = time.time() + detik
    jpeg = 0
    h264 = 0
    kursor = 0
    audio = 0
    byte = 0
    ukuran = []
    s.settimeout(1)
    while time.time() < akhir:
        try:
            data = ws_terima(s)
        except socket.timeout:
            continue
        if not data:
            break
        byte += len(data)
        if data[0] == 1:
            jpeg += 1
            ukuran.append(len(data) - 5)
        elif data[0] == 2:
            audio += 1
        elif data[0] == 3:
            kursor += 1
        elif data[0] == 4:
            h264 += 1
            ukuran.append(len(data) - 6)
    return {
        "jpeg": jpeg,
        "h264": h264,
        "kursor": kursor,
        "audio": audio,
        "byte": byte,
        "ukuran": ukuran,
    }


def main():
    kode, token = token_sesi()
    masuk(kode)
    s = ws_buka(token)
    ws_kirim_teks(s, json.dumps({"jenis": "kodek", "nilai": "jpeg"}))
    ws_kirim_teks(s, json.dumps({"jenis": "mode", "nilai": "seimbang"}))
    jpeg = kumpul(s, 3)
    print("jpeg", jpeg["jpeg"], "kursor", jpeg["kursor"], "audio", jpeg["audio"], "byte", jpeg["byte"])
    catat("jpeg terkirim", jpeg["jpeg"] >= 1, str(jpeg["jpeg"]))
    catat("kursor overlay", jpeg["kursor"] >= 3, str(jpeg["kursor"]))
    s.close()

    s = ws_buka(token)
    ws_kirim_teks(s, json.dumps({"jenis": "kodek", "nilai": "h264"}))
    h264 = kumpul(s, 3)
    print("h264", h264["h264"], "jpeg", h264["jpeg"], "kursor", h264["kursor"], "byte", h264["byte"])
    catat("h264 terkirim", h264["h264"] >= 1, str(h264["h264"]))
    s.close()

    if gagal:
        print("fase2 gagal", gagal)
        return 1
    print("fase2 lulus")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
