import json
import os
import platform
import socket
import time
import urllib.request
from pathlib import Path

AKAR = Path(__file__).resolve().parents[1]
DASAR = "http://127.0.0.1:7455"
pengaturan = Path(os.environ.get("APPDATA", str(Path.home()))) / "SnapDesk" / "pengaturan.txt"
kode = ""
token = ""
for baris in pengaturan.read_text(encoding="utf-8").splitlines():
    if baris.startswith("kode="):
        kode = baris.split("=", 1)[1]
    if baris.startswith("token="):
        token = baris.split("=", 1)[1]

masuk = urllib.request.Request(
    DASAR + "/api/masuk",
    data=json.dumps({"kode": kode}).encode(),
    method="POST",
)
masuk.add_header("Content-Type", "application/json")
urllib.request.urlopen(masuk, timeout=5).read()

req = urllib.request.Request(DASAR + "/api/status")
req.add_header("Cookie", f"snapdesk={token}")
with urllib.request.urlopen(req, timeout=5) as jawab:
    status = json.loads(jawab.read().decode())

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


s.settimeout(5)
ukuran = []
mulai = None
jumlah = 20
while len(ukuran) < jumlah:
    data = baca_bingkai(s)
    if not data or data[0] not in (1, 4):
        continue
    if mulai is None:
        mulai = time.perf_counter()
        continue
    ukuran.append(len(data))
selesai = time.perf_counter()
s.close()
durasi = selesai - mulai if mulai else 0
hasil = {
    "mesin": os.environ.get("COMPUTERNAME") or platform.node(),
    "sistem": platform.platform(),
    "prosesor": platform.processor(),
    "lebar": status.get("lebar"),
    "tinggi": status.get("tinggi"),
    "bingkai": len(ukuran),
    "detik": round(durasi, 3),
    "fps": round(len(ukuran) / durasi, 2) if durasi else 0,
    "paket_rata_byte": int(sum(ukuran) / len(ukuran)) if ukuran else 0,
    "catatan": "Diukur di mesin pengembang. Bingkai diam bisa jarang karena DXGI menahan frame yang tidak berubah. Gerakkan tetikus saat mengukur jika ingin beban gerak."
}
keluar = AKAR / "docs" / "tolak-ukur.json"
keluar.write_text(json.dumps(hasil, indent=2), encoding="utf-8")
print(json.dumps(hasil, indent=2))
