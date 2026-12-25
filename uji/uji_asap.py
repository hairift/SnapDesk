import json
import socket
import hashlib
import base64
import os
import urllib.request
from pathlib import Path

DASAR = "http://127.0.0.1:7455"
pengaturan = Path(os.environ["APPDATA"]) / "SnapDesk" / "pengaturan.txt"
kode = ""
token = ""
for baris in pengaturan.read_text(encoding="utf-8").splitlines():
    if baris.startswith("kode="):
        kode = baris.split("=", 1)[1]
    if baris.startswith("token="):
        token = baris.split("=", 1)[1]

print("kode", kode)

# login salah
req = urllib.request.Request(DASAR + "/api/masuk", data=json.dumps({"kode": "XXXXXX"}).encode(), method="POST")
req.add_header("Content-Type", "application/json")
try:
    urllib.request.urlopen(req)
    print("login salah: unexpected ok")
except urllib.error.HTTPError as e:
    print("login salah", e.code)

# login benar
req = urllib.request.Request(DASAR + "/api/masuk", data=json.dumps({"kode": kode}).encode(), method="POST")
req.add_header("Content-Type", "application/json")
with urllib.request.urlopen(req) as jawab:
    cookie = jawab.headers.get("Set-Cookie", "")
    print("login benar", jawab.status, cookie.split(";")[0])

# status
req = urllib.request.Request(DASAR + "/api/status")
req.add_header("Cookie", f"snapdesk={token}")
with urllib.request.urlopen(req) as jawab:
    status = json.loads(jawab.read().decode())
    print("status layar", len(status.get("layar", [])), "versi", status.get("versi"))

# websocket + satu bingkai
kunci = base64.b64encode(os.urandom(16)).decode()
s = socket.create_connection(("127.0.0.1", 7455), timeout=5)
permintaan = (
    f"GET /ws HTTP/1.1\r\nHost: 127.0.0.1:7455\r\nUpgrade: websocket\r\n"
    f"Connection: Upgrade\r\nSec-WebSocket-Key: {kunci}\r\nSec-WebSocket-Version: 13\r\n"
    f"Cookie: snapdesk={token}\r\n\r\n"
)
s.sendall(permintaan.encode())
kepala = b""
while b"\r\n\r\n" not in kepala:
    kepala += s.recv(1024)
print("ws kepala", kepala.split(b"\r\n")[0].decode())
accept = base64.b64encode(hashlib.sha1((kunci + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()).decode()
print("accept cocok", accept.encode() in kepala)

s.settimeout(4)
bingkai = s.recv(2)
if len(bingkai) < 2:
    print("tidak ada bingkai")
else:
    opcode = bingkai[0] & 0x0F
    n = bingkai[1] & 0x7F
    if n == 126:
        ext = s.recv(2)
        n = (ext[0] << 8) | ext[1]
    elif n == 127:
        ext = s.recv(8)
        n = int.from_bytes(ext, "big")
    data = b""
    while len(data) < n:
        data += s.recv(n - len(data))
    print("opcode", opcode, "ukuran", n, "jenis", data[0] if data else None)
    if data and data[0] == 1:
        jpeg = data[5:]
        print("jpeg", jpeg[:2] == b"\xff\xd8", "byte", len(jpeg))
        Path(r"D:\Project-Kuliah\SnapDesk\docs\ssan\bingkai-uji.jpg").write_bytes(jpeg)
s.close()
print("asap selesai")
