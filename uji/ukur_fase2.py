import json
import os
import socket
import struct
import time
import urllib.request
from pathlib import Path

PENGATURAN = Path(os.environ["APPDATA"]) / "SnapDesk" / "pengaturan.txt"


def rahasia():
    kode = token = ""
    for baris in PENGATURAN.read_text(encoding="utf-8").splitlines():
        if baris.startswith("kode="):
            kode = baris.split("=", 1)[1]
        if baris.startswith("token="):
            token = baris.split("=", 1)[1]
    return kode, token


def masuk(kode):
    req = urllib.request.Request(
        "http://127.0.0.1:7455/api/masuk",
        data=json.dumps({"kode": kode}).encode(),
        method="POST",
    )
    req.add_header("Content-Type", "application/json")
    urllib.request.urlopen(req, timeout=5).read()


def ws_buka(token):
    s = socket.create_connection(("127.0.0.1", 7455), timeout=5)
    s.sendall(
        (
            "GET /ws HTTP/1.1\r\nHost: 127.0.0.1:7455\r\nUpgrade: websocket\r\n"
            "Connection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
            "Sec-WebSocket-Version: 13\r\nCookie: snapdesk=" + token + "\r\n\r\n"
        ).encode()
    )
    kepala = b""
    while b"\r\n\r\n" not in kepala:
        kepala += s.recv(1024)
    return s


def ws_teks(s, teks):
    data = teks.encode()
    topeng = b"\x11\x22\x33\x44"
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
        data += s.recv(n - len(data))
    return data


def ukur(token, kodek, gerak, detik=4):
    s = ws_buka(token)
    ws_teks(s, json.dumps({"jenis": "mode", "nilai": "seimbang"}))
    ws_teks(s, json.dumps({"jenis": "kodek", "nilai": kodek}))
    s.settimeout(0.2)
    akhir = time.time() + detik
    video = 0
    byte = 0
    langkah = 0
    while time.time() < akhir:
        if gerak:
            x = 0.2 + (langkah % 20) * 0.03
            y = 0.3 + (langkah % 10) * 0.03
            ws_teks(s, json.dumps({"jenis": "gerak", "x": x, "y": y}))
            langkah += 1
        try:
            data = ws_terima(s)
        except socket.timeout:
            continue
        if data and data[0] in (1, 4):
            video += 1
            byte += len(data)
    s.close()
    fps = video / detik
    mbps = byte * 8 / detik / 1_000_000
    rata = byte / video if video else 0
    return {"kodek": kodek, "gerak": gerak, "fps": round(fps, 2), "mbps": round(mbps, 2), "rata": int(rata), "video": video}


def main():
    kode, token = rahasia()
    masuk(kode)
    hasil = [
        ukur(token, "jpeg", False),
        ukur(token, "jpeg", True),
        ukur(token, "h264", False),
        ukur(token, "h264", True),
    ]
    for item in hasil:
        print(item)
    Path("docs/tolak-ukur-fase2.json").write_text(json.dumps(hasil, indent=2), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
