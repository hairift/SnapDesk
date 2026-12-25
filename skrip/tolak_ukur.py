import json
import os
import socket
import time
import urllib.request
from pathlib import Path

DASAR = "http://127.0.0.1:7455"
pengaturan = Path(os.environ["APPDATA"]) / "SnapDesk" / "pengaturan.txt"
token = ""
for baris in pengaturan.read_text(encoding="utf-8").splitlines():
    if baris.startswith("token="):
        token = baris.split("=", 1)[1]

req = urllib.request.Request(DASAR + "/api/status")
req.add_header("Cookie", f"snapdesk={token}")
with urllib.request.urlopen(req) as jawab:
    status = json.loads(jawab.read().decode())

kunci = "dGhlIHNhbXBsZSBub25jZQ=="
s = socket.create_connection(("127.0.0.1", 7455), timeout=5)
s.sendall((
    "GET /ws HTTP/1.1\r\nHost: 127.0.0.1:7455\r\nUpgrade: websocket\r\n"
    "Connection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
    "Sec-WebSocket-Version: 13\r\n"
    f"Cookie: snapdesk={token}\r\n\r\n"
).encode())
kepala = b""
while b"\r\n\r\n" not in kepala:
    kepala += s.recv(1024)

def baca_bingkai(sock):
    h = sock.recv(2)
    n = h[1] & 0x7F
    if n == 126:
        ext = sock.recv(2)
        n = (ext[0] << 8) | ext[1]
    elif n == 127:
        ext = sock.recv(8)
        n = int.from_bytes(ext, "big")
    data = b""
    while len(data) < n:
        data += sock.recv(n - len(data))
    return data

# buang bingkai pertama
s.settimeout(5)
for _ in range(3):
    baca_bingkai(s)

ukuran = []
mulai = time.perf_counter()
jumlah = 20
for _ in range(jumlah):
    data = baca_bingkai(s)
    if data and data[0] == 1:
        ukuran.append(len(data) - 5)
selesai = time.perf_counter()
s.close()
durasi = selesai - mulai
hasil = {
    "mesin": os.environ.get("COMPUTERNAME", "tidak diketahui"),
    "lebar": status.get("lebar"),
    "tinggi": status.get("tinggi"),
    "bingkai": jumlah,
    "detik": round(durasi, 3),
    "fps": round(jumlah / durasi, 2) if durasi else 0,
    "jpeg_rata_byte": int(sum(ukuran) / len(ukuran)) if ukuran else 0,
    "catatan": "Diukur di mesin pengembang saat host Windows mengirim JPEG lewat WebSocket. Bukan perbandingan dengan produk lain."
}
keluar = Path(r"D:\Project-Kuliah\SnapDesk\docs\tolak-ukur.json")
keluar.write_text(json.dumps(hasil, indent=2), encoding="utf-8")
print(json.dumps(hasil, indent=2))
