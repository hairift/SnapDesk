"""Rekam GIF demo SnapDesk: penampil penuh (tidak terpotong) + aksi kontrol jarak jauh."""
import json
import os
import re
import subprocess
import sys
import time
import urllib.error
import urllib.request

import win32con
import win32gui
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FRAMES = os.path.join(ROOT, "docs", "aset", "_frames")
OUT_GIF = os.path.join(ROOT, "docs", "aset", "demo-gerak.gif")
OUT_DEMO = os.path.join(ROOT, "docs", "aset", "demo.gif")
HOST_EXE = os.path.join(ROOT, "keluaran", "snapdesk.exe")
BASE = "http://127.0.0.1:7455"
LEBAR = 1280
TINGGI = 800


def minimalkan_jendela(*kata_kunci):
    def cb(hwnd, _):
        if not win32gui.IsWindowVisible(hwnd):
            return
        judul = win32gui.GetWindowText(hwnd)
        if not judul:
            return
        rendah = judul.lower()
        for k in kata_kunci:
            if k.lower() in rendah:
                win32gui.ShowWindow(hwnd, win32con.SW_MINIMIZE)

    win32gui.EnumWindows(cb, None)


def baca_kode():
    jalur = os.path.join(os.environ.get("APPDATA", ""), "SnapDesk", "pengaturan.txt")
    if not os.path.isfile(jalur):
        return None
    with open(jalur, encoding="utf-8", errors="ignore") as f:
        for baris in f:
            if baris.startswith("kode="):
                return baris.strip().split("=", 1)[1]
    return None


def tunggu_host():
    for _ in range(40):
        try:
            with urllib.request.urlopen(BASE + "/masuk.html", timeout=1) as r:
                if r.status == 200:
                    return True
        except (urllib.error.URLError, TimeoutError):
            pass
        time.sleep(0.25)
    return False


def matikan_host_lama():
    subprocess.run(
        ["taskkill", "/IM", "snapdesk.exe", "/F"],
        capture_output=True,
        check=False,
    )
    time.sleep(0.5)


def tangkap_bingkai(page, nama):
    os.makedirs(FRAMES, exist_ok=True)
    path = os.path.join(FRAMES, nama)
    page.screenshot(path=path, type="png", full_page=False, animations="disabled")
    return path


def susun_gif(daftar, lebar_keluar=960):
    if not daftar:
        raise SystemExit("Tidak ada bingkai demo.")
    rgb = []
    for path in daftar:
        im = Image.open(path).convert("RGB")
        w, h = im.size
        skala = lebar_keluar / w
        rgb.append(im.resize((lebar_keluar, int(h * skala)), Image.Resampling.LANCZOS))
    palet = [im.quantize(colors=256, method=Image.Quantize.MEDIANCUT) for im in rgb]
    palet[0].save(
        OUT_GIF,
        save_all=True,
        append_images=palet[1:],
        duration=380,
        loop=0,
        optimize=True,
        disposal=2,
    )
    palet[0].save(
        OUT_DEMO,
        save_all=True,
        append_images=palet[1:],
        duration=380,
        loop=0,
        optimize=True,
        disposal=2,
    )
    print(f"GIF {len(palet)} bingkai -> {OUT_GIF} (lebar {lebar_keluar}px)")


def main():
    try:
        from playwright.sync_api import sync_playwright
    except ImportError:
        subprocess.check_call([sys.executable, "-m", "pip", "install", "playwright", "-q"])
        subprocess.check_call([sys.executable, "-m", "playwright", "install", "chromium"])
        from playwright.sync_api import sync_playwright

    if os.path.isdir(FRAMES):
        for n in os.listdir(FRAMES):
            os.remove(os.path.join(FRAMES, n))
    else:
        os.makedirs(FRAMES, exist_ok=True)

    matikan_host_lama()
    minimalkan_jendela("Cursor", "Grok", "Visual Studio", "Chrome", "Edge", "Mozilla")
    subprocess.Popen([HOST_EXE], cwd=os.path.dirname(HOST_EXE))
    if not tunggu_host():
        raise SystemExit("Host SnapDesk tidak merespons.")

    time.sleep(1.0)
    minimalkan_jendela("SnapDesk")
    kode = baca_kode()
    if not kode:
        raise SystemExit("Kode akses tidak ditemukan.")

    daftar = []
    indeks = 0

    def simpan(page):
        nonlocal indeks
        tangkap_bingkai(page, f"f{indeks:03d}.png")
        daftar.append(os.path.join(FRAMES, f"f{indeks:03d}.png"))
        indeks += 1

    with sync_playwright() as p:
        browser = p.chromium.launch(
            headless=False,
            args=[f"--window-size={LEBAR},{TINGGI}", "--window-position=40,20"],
        )
        context = browser.new_context(viewport={"width": LEBAR, "height": TINGGI})
        page = context.new_page()

        page.goto(BASE + "/masuk.html", wait_until="networkidle")
        page.fill("#kode", kode)
        page.click("button.tombol-utama")
        page.wait_for_url(re.compile(r".*/(penampil\.html)?$"), timeout=20000)
        page.wait_for_selector("#kanvas", timeout=15000)
        page.wait_for_function(
            """() => {
              const s = document.getElementById('status-sambungan');
              return s && !s.textContent.includes('menyambung');
            }""",
            timeout=45000,
        )
        time.sleep(1.2)
        for _ in range(3):
            simpan(page)
            time.sleep(0.35)

        subprocess.Popen(["notepad.exe"])
        time.sleep(1.5)
        kanvas = page.locator("#kanvas")
        box = kanvas.bounding_box()
        if box:
            page.mouse.click(box["x"] + box["width"] * 0.32, box["y"] + 70)
        time.sleep(0.5)

        teks_demo = (
            "SnapDesk — demo kontrol jarak jauh lengkap.\n"
            "Mengetik ini dari penampil web, bukan keyboard host.\n"
            "Papan klip, berkas, WebRTC LAN, dan multi-layar."
        )
        for baris in teks_demo.split("\n"):
            page.keyboard.type(baris, delay=26)
            page.keyboard.press("Enter")
            for _ in range(3):
                simpan(page)
                time.sleep(0.32)

        page.click("#tombol-papan")
        time.sleep(0.55)
        for _ in range(3):
            simpan(page)
            time.sleep(0.35)
        page.click("#tombol-papan")
        time.sleep(0.35)

        pilih = page.locator("#pilih-layar")
        if pilih.count():
            if pilih.locator("option").count() > 1:
                pilih.select_option(index=1)
                time.sleep(1.2)
                for _ in range(5):
                    simpan(page)
                    time.sleep(0.38)
                pilih.select_option(index=0)
                time.sleep(1.0)

        box = kanvas.bounding_box()
        if box:
            cx = box["x"] + box["width"] / 2
            cy = box["y"] + box["height"] / 2
            page.mouse.click(cx, cy)
            time.sleep(0.2)
            for geser in ((100, 0), (0, 70), (-140, 30)):
                page.mouse.down()
                page.mouse.move(cx + geser[0], cy + geser[1], steps=12)
                page.mouse.up()
                cx += geser[0]
                cy += geser[1]
                for _ in range(3):
                    simpan(page)
                    time.sleep(0.32)

        subprocess.Popen(["calc.exe"])
        time.sleep(1.4)
        if box:
            page.mouse.click(box["x"] + box["width"] * 0.55, box["y"] + box["height"] * 0.42)
        time.sleep(0.8)
        for _ in range(6):
            simpan(page)
            time.sleep(0.4)

        page.click("#tombol-berkas")
        time.sleep(0.55)
        for _ in range(4):
            simpan(page)
            time.sleep(0.35)
        page.keyboard.press("Escape")
        time.sleep(0.25)

        page.locator("#tombol-mode").click()
        time.sleep(0.5)
        for _ in range(3):
            simpan(page)
            time.sleep(0.35)

        try:
            page.click("#tombol-penuh", timeout=2000)
            time.sleep(0.65)
            for _ in range(4):
                simpan(page)
                time.sleep(0.4)
            page.keyboard.press("Escape")
            time.sleep(0.35)
        except Exception:
            pass

        for _ in range(4):
            simpan(page)
            time.sleep(0.35)

        browser.close()

    subprocess.run(["taskkill", "/IM", "notepad.exe", "/F"], capture_output=True, check=False)
    subprocess.run(["taskkill", "/IM", "CalculatorApp.exe", "/F"], capture_output=True, check=False)
    subprocess.run(["taskkill", "/IM", "calc.exe", "/F"], capture_output=True, check=False)
    matikan_host_lama()
    susun_gif(daftar)
    import shutil

    shutil.rmtree(FRAMES, ignore_errors=True)


if __name__ == "__main__":
    main()