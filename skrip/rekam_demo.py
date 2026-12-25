"""Ambil beberapa cuplikan layar lalu gabung jadi GIF demo."""
import os
import time
import subprocess
import win32gui
from PIL import Image, ImageGrab

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FRAMES = os.path.join(ROOT, "docs", "aset", "_frames")
OUT_GIF = os.path.join(ROOT, "docs", "aset", "demo-gerak.gif")


def cari_jendela(cari):
    hasil = []

    def cb(hwnd, _):
        if win32gui.IsWindowVisible(hwnd) and cari in win32gui.GetWindowText(hwnd):
            hasil.append(hwnd)

    win32gui.EnumWindows(cb, None)
    return hasil[0] if hasil else None


def cuplik(hwnd, path):
    left, top, right, bottom = win32gui.GetWindowRect(hwnd)
    img = ImageGrab.grab(bbox=(left, top, right, bottom))
    img.save(path)


def main():
    import pyautogui

    pyautogui.FAILSAFE = False
    os.makedirs(FRAMES, exist_ok=True)
    for nama in os.listdir(FRAMES):
        os.remove(os.path.join(FRAMES, nama))

    subprocess.Popen(["notepad.exe"])
    time.sleep(1.5)
    notepad = cari_jendela("Notepad")
    if notepad:
        win32gui.SetForegroundWindow(notepad)
        time.sleep(0.3)
        pyautogui.typewrite(
            "SnapDesk v0.2.1 - demo kontrol jarak jauh dari peramban.",
            interval=0.025,
        )
        time.sleep(0.4)

    browser = cari_jendela("Penampil SnapDesk") or cari_jendela("SnapDesk")
    if not browser:
        browser = cari_jendela("Chrome") or cari_jendela("Cursor")

    for i in range(12):
        time.sleep(0.45)
        if browser:
            cuplik(browser, os.path.join(FRAMES, f"f{i:02d}.png"))
        else:
            ImageGrab.grab().save(os.path.join(FRAMES, f"f{i:02d}.png"))

    if notepad:
        try:
            win32gui.PostMessage(notepad, 0x0010, 0, 0)
        except OSError:
            pass

    files = sorted(
        os.path.join(FRAMES, f)
        for f in os.listdir(FRAMES)
        if f.endswith(".png")
    )
    if not files:
        raise SystemExit("tidak ada bingkai")
    imgs = [Image.open(p).convert("P", palette=Image.ADAPTIVE, colors=256) for p in files]
    w, h = imgs[0].size
    imgs = [im.resize((min(w, 900), int(h * min(w, 900) / w))) for im in imgs]
    imgs[0].save(
        OUT_GIF,
        save_all=True,
        append_images=imgs[1:],
        duration=450,
        loop=0,
        optimize=True,
    )
    print("GIF:", OUT_GIF, len(imgs), "bingkai")


if __name__ == "__main__":
    main()