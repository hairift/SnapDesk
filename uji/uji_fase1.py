import json
import os
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

AKAR = Path(__file__).resolve().parents[1]
EXE = AKAR / "keluaran" / "snapdesk.exe"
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


def muat_rahasia():
    kode = ""
    token = ""
    for baris in PENGATURAN.read_text(encoding="utf-8").splitlines():
        if baris.startswith("kode="):
            kode = baris.split("=", 1)[1]
        if baris.startswith("token="):
            token = baris.split("=", 1)[1]
    return kode, token


def minta(jalur, metode="GET", data=None, header=None, timeout=5):
    req = urllib.request.Request(DASAR + jalur, data=data, method=metode)
    if header:
        for k, v in header.items():
            req.add_header(k, v)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as jawab:
            return jawab.status, jawab.read(), dict(jawab.headers)
    except urllib.error.HTTPError as e:
        return e.code, e.read(), dict(e.headers)


def kirim_mentah(muatan, timeout=3):
    s = socket.create_connection(("127.0.0.1", 7455), timeout=timeout)
    try:
        s.sendall(muatan)
        s.settimeout(timeout)
        try:
            return s.recv(4096)
        except (socket.timeout, ConnectionResetError, ConnectionAbortedError, BrokenPipeError):
            return b""
    finally:
        s.close()


def host_hidup():
    try:
        kode, _, _ = minta("/")
        return kode == 200
    except Exception:
        return False


def main():
    if not EXE.exists():
        print("exe hilang")
        return 1

    subprocess.run(["taskkill", "/IM", "snapdesk.exe", "/F"], capture_output=True)
    time.sleep(0.4)
    host = subprocess.Popen(
        [str(EXE), "mulai"],
        cwd=str(EXE.parent),
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    for _ in range(30):
        if host_hidup():
            break
        time.sleep(0.2)
    catat("host hidup", host_hidup())

    kode, token = muat_rahasia()
    catat("kode ada", len(kode) >= 6)

    status, _, _ = minta("/api/status")
    catat("status tanpa cookie ditolak", status == 401, str(status))
    status, _, _ = minta("/api/qr")
    catat("qr tanpa cookie ditolak", status == 401, str(status))
    status, _, _ = minta("/api/papan")
    catat("papan tanpa cookie ditolak", status == 401, str(status))
    status, _, _ = minta("/api/berkas?jenis=unduh")
    catat("berkas tanpa cookie ditolak", status == 401, str(status))
    status, _, _ = minta("/penampil.html")
    catat("penampil tanpa cookie ditolak", status == 401, str(status))
    status, _, _ = minta("/penampil.js")
    catat("penampil.js tanpa cookie ditolak", status == 401, str(status))

    status, _, _ = minta("/", header={"Origin": "http://jahat.example"})
    catat("origin asing ditolak", status == 403, str(status))
    status, _, _ = minta("/", header={"Origin": "http://127.0.0.1:7455"})
    catat("origin sendiri diterima", status == 200, str(status))

    status, tubuh, _ = minta(
        "/api/masuk",
        "POST",
        json.dumps({"kode": "SALAH1"}).encode(),
        {"Content-Type": "application/json"},
    )
    catat("login salah ditolak", status == 401, str(status))

    status, tubuh, kepala = minta(
        "/api/masuk",
        "POST",
        json.dumps({"kode": kode}).encode(),
        {"Content-Type": "application/json"},
    )
    cookie = kepala.get("Set-Cookie", "")
    catat("login benar", status == 200, str(status))
    catat("cookie httponly", "HttpOnly" in cookie)
    catat("token tidak di url", "token=" not in cookie)

    auth = {"Cookie": f"snapdesk={token}"}
    status, tubuh, _ = minta("/api/status", header=auth)
    catat("status dengan cookie", status == 200, str(status))
    status, tubuh, _ = minta("/api/qr", header=auth)
    catat("qr dengan cookie", status == 200 and tubuh.startswith(b"<svg"), str(status))
    status, _, _ = minta("/penampil.html", header=auth)
    catat("penampil dengan cookie", status == 200, str(status))

    status, _, _ = minta("/api/berkas?jenis=unduh&unduhnama=../rahasia.txt", header=auth)
    catat("unduh path traversal ditolak", status == 400, str(status))
    status, _, _ = minta("/api/berkas?jenis=unduh&unduhnama=..%2Frahasia.txt", header=auth)
    catat("unduh traversal terkode ditolak", status == 400, str(status))
    status, _, _ = minta("/api/berkas?jenis=unduh&unduhnama=CON.txt", header=auth)
    catat("unduh nama perangkat ditolak", status == 400, str(status))

    status, tubuh, _ = minta(
        "/api/unggah",
        "POST",
        b"abc",
        {**auth, "X-Nama-Berkas": "../jahat.txt", "X-Jenis-Folder": "unduh", "Content-Type": "application/octet-stream"},
    )
    catat("unggah traversal ditolak", status == 400, str(status))
    status, _, _ = minta(
        "/api/unggah",
        "POST",
        b"abc",
        {**auth, "X-Nama-Berkas": "NUL.txt", "X-Jenis-Folder": "unduh"},
    )
    catat("unggah nama perangkat ditolak", status == 400, str(status))
    status, _, _ = minta(
        "/api/unggah",
        "POST",
        b"abc",
        {**auth, "X-Nama-Berkas": "aman-fase1.txt", "X-Jenis-Folder": "tidakada"},
    )
    catat("unggah folder asing ditolak", status == 400, str(status))

    status, _, _ = minta(
        "/api/unggah",
        "POST",
        b"halo",
        {**auth, "X-Nama-Berkas": "aman-fase1.txt", "X-Jenis-Folder": "unduh"},
    )
    catat("unggah nama aman diterima", status == 200, str(status))

    kirim_mentah(b"GET / HTTP/1.1\r\nHost: 127.0.0.1:7455\r\n")
    kirim_mentah(b"XXXX /bukan HTTP rusak\r\n\r\n")
    kirim_mentah(b"GET / HTTP/1.1\r\n" + b"X-Panjang: " + b"A" * 20000 + b"\r\n\r\n")
    kirim_mentah(
        b"POST /api/masuk HTTP/1.1\r\nHost: 127.0.0.1:7455\r\nContent-Length: 12\r\n\r\n{rusak"
    )
    kirim_mentah(
        b"GET /ws HTTP/1.1\r\nHost: 127.0.0.1:7455\r\nUpgrade: websocket\r\n"
        b"Connection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
        b"Sec-WebSocket-Version: 13\r\nCookie: snapdesk=" + token.encode() + b"\r\n\r\n"
        b"\x81\x7e\xff\xff"
    )
    catat("host tetap hidup setelah parser rusak", host_hidup() and host.poll() is None)

    status, _, _ = minta("/ws")
    catat("ws tanpa cookie ditolak", status == 401, str(status))

    for i in range(5):
        minta(
            "/api/masuk",
            "POST",
            json.dumps({"kode": f"SALAH{i}"}).encode(),
            {"Content-Type": "application/json"},
        )
    status, _, _ = minta(
        "/api/masuk",
        "POST",
        json.dumps({"kode": kode}).encode(),
        {"Content-Type": "application/json"},
    )
    catat("kunci setelah lima gagal", status == 429, str(status))

    if host.stdin:
        host.stdin.write(b"\n")
        host.stdin.flush()
    try:
        host.wait(timeout=4)
    except subprocess.TimeoutExpired:
        host.kill()

    unduhan = Path.home() / "Downloads" / "aman-fase1.txt"
    if unduhan.exists():
        unduhan.unlink()

    if gagal:
        print("fase1 gagal", gagal)
        return 1
    print("fase1 lulus")
    return 0


if __name__ == "__main__":
    sys.exit(main())
