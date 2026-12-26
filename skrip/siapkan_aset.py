"""Render ikon vektor dengan Chromium. Dependensi sama dengan perekam demo."""
from io import BytesIO
from pathlib import Path

from PIL import Image
from playwright.sync_api import sync_playwright

akar = Path(__file__).resolve().parents[1]
aset = akar / "docs/aset"
with sync_playwright() as pw:
    browser = pw.chromium.launch()
    halaman = browser.new_page(viewport={"width": 1024, "height": 1024})
    halaman.set_content("<style>body{margin:0}svg{width:100%;height:100%}</style>" +
                        (aset / "logo.svg").read_text(encoding="utf-8-sig"))
    logo = Image.open(BytesIO(halaman.screenshot(omit_background=True)))
    logo.load()
    browser.close()
logo.save(aset / "logo.png")
for sisi in (32, 180, 192, 512):
    logo.resize((sisi, sisi), Image.Resampling.LANCZOS).save(akar / f"web/aset/ikon-{sisi}.png")
for lokasi in (aset, akar / "src/platform/windows"):
    logo.save(lokasi / "snapdesk.ico", sizes=[(n, n) for n in (16, 32, 48, 64, 128, 256)])
