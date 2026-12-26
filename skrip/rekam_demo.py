"""Demo UI terisolasi. Chromium hanya menerima halaman lokal dan slide contoh.
Tidak membaca desktop, papan klip, folder pengguna, atau pengaturan host.
"""
from io import BytesIO
import json
from pathlib import Path
from struct import pack
from urllib.parse import urlsplit

from PIL import Image
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
WEB = ROOT / "web"
SS = ROOT / "docs/ssan"
URL = "http://snapdesk.test/"
LAYAR = dict(nama="DISPLAY1", indeks=0, lebar=1280, tinggi=720)


def halaman(route):
    path = urlsplit(route.request.url).path
    if path == "/api/status":
        return route.fulfill(json=dict(layar=[LAYAR], webrtc=0))
    if path == "/api/masuk":
        return route.fulfill(json={"ok": True})
    if path == "/api/berkas":
        return route.fulfill(json=[{"nama": s} for s in ("Rute.pdf", "Bromo.jpg", "Itinerari.txt")])
    file = (WEB / (path[1:] or "penampil.html")).resolve()
    if file.is_relative_to(WEB) and file.is_file():
        return route.fulfill(path=file)
    route.abort()


def slide(page, nomor):
    judul, daerah, warna = [
        ("Bromo", "Jawa Timur", "#92efd2"),
        ("Rinjani", "Lombok", "#b0d6ff"),
        ("Kelimutu", "Flores", "#ffe1a1"),
    ][nomor]
    page.set_content(f"""<body style="margin:0"><svg width="1280" height="720" xmlns="http://www.w3.org/2000/svg">
      <defs><linearGradient id="langit" x2="0" y2="1">
        <stop stop-color="{warna}"/><stop offset="1" stop-color="#fff7db"/>
      </linearGradient></defs>
      <rect width="1280" height="720" fill="url(#langit)"/>
      <circle cx="{980 - nomor * 88}" cy="230" r="142" fill="#fffce6"/>
      <g font-family="Segoe UI" fill="#093b42">
        <text x="90" y="95" font-size="20" font-weight="600" letter-spacing="5">ATLAS  /  NUSANTARA</text>
        <text x="84" y="264" font-size="128" font-weight="700" letter-spacing="-6">{judul}</text>
        <text x="92" y="323" font-size="36">{daerah}</text>
        <text x="1186" y="95" text-anchor="end" font-size="21">0{nomor + 1}  /  03</text>
      </g>
      <path fill="#63b4a7" d="M0 460L220 395 320 439 510 380 628 418 838 316 873 326 1024 237 1120 261 1280 197V720H0Z"/>
      <path fill="#328e89" d="M0 404L194 451 373 505 678 399 891 445 1028 336 1280 271V720H0Z"/>
      <path fill="#176770" d="M0 571Q300 433 580 520T1132 400L1280 370V720H0Z"/>
      <path fill="#083e4b" d="M0 475Q145 511 271 568T704 588T1280 424V720H0Z"/>
      <path stroke="#adf8dc" stroke-width="2" d="M92 635h1096" opacity=".45"/>
      <path stroke="white" stroke-width="4" d="M92 635h{365*(nomor+1)}"/>
      <text x="92" y="680" font-family="Segoe UI" font-size="18" fill="white">Presentasi contoh   /   SnapDesk</text>
      </svg>""")
    return pack(">BHH", 1, 1280, 720) + page.screenshot(type="jpeg", quality=92)


def rekam(pw):
    browser = pw.chromium.launch()
    layar = browser.new_page(viewport=dict(width=1280, height=720))
    slides = [slide(layar, n) for n in range(3)]
    page = browser.new_page(viewport=dict(width=1280, height=782))
    page.set_default_timeout(5000)
    page.route("**/*", halaman)
    galat = []
    page.on("pageerror", lambda e: galat.append(str(e)))

    def sambung(ws):
        indeks = 0

        def terima(data):
            nonlocal indeks
            aksi = json.loads(data)
            if aksi["jenis"] == "ping":
                ws.send(data)
            if aksi["jenis"] == "papan" and aksi["turun"] and aksi["kode"] == "ArrowRight":
                indeks = (indeks + 1) % len(slides)
                ws.send(slides[indeks])

        ws.on_message(terima)
        ws.send(slides[0])

    page.route_web_socket("**/ws", sambung)
    frames, delays = [], []

    def foto(nama=None, durasi=750):
        page.wait_for_timeout(160)
        data = page.screenshot()
        if nama:
            (SS / f"{nama}.png").write_bytes(data)
        if durasi:
            img = Image.open(BytesIO(data))
            img.thumbnail((960, 640), Image.Resampling.LANCZOS)
            frames.append(img)
            delays.append(durasi)

    def gif(nama):
        frames[0].save(ROOT / f"docs/aset/{nama}.gif", save_all=True,
                       append_images=frames[1:], duration=delays, loop=0)
        frames.clear()
        delays.clear()

    page.goto(URL + "masuk.html")
    page.set_viewport_size(dict(width=390, height=844))
    foto("masuk-hp", 0)
    page.set_viewport_size(dict(width=1280, height=782))
    foto("masuk", 1300)
    for huruf in "MEJA8K24":
        page.locator("#kode").press_sequentially(huruf)
        foto(durasi=130)
    page.hover("button")
    foto(durasi=550)
    page.click("button")
    page.wait_for_function("typeof bingkaiTerakhir !== 'undefined' && bingkaiTerakhir > 0")
    foto(durasi=1300)
    page.wait_for_selector("#toast", state="hidden")
    foto("penampil", 1900)
    gif("masuk")
    foto(durasi=1000)
    for _ in range(3):
        page.keyboard.press("ArrowRight")
        foto(durasi=1300)
    for _ in range(3):
        page.click("#tombol-mode")
        foto()
    gif("presentasi")
    foto()
    page.click("#tombol-papan")
    foto()
    for kata in ("Rute ", "perjalanan ", "ke Bromo"):
        page.locator("#isi-papan").press_sequentially(kata)
        foto(durasi=320)
    foto("papan", 1200)
    page.keyboard.press("Escape")
    foto()
    for panel in ("berkas", "atur"):
        page.click("#tombol-" + panel)
        foto(panel, 1500)
        if panel == "atur":
            page.click("#tombol-tema")
            foto("terang", 1450)
        page.keyboard.press("Escape")
        foto()
    gif("kontrol")
    page.set_viewport_size(dict(width=844, height=390))
    foto("penampil-hp", 0)
    assert not galat, galat
    browser.close()


if __name__ == "__main__":
    with sync_playwright() as pw:
        rekam(pw)
