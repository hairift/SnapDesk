from PIL import Image
from pathlib import Path

akar = Path(r"D:\Project-Kuliah\SnapDesk")
logo = Image.open(akar / "docs/aset/logo.jpg").convert("RGBA")
maskot = Image.open(akar / "docs/aset/maskot.jpg").convert("RGBA")
logo.save(akar / "docs/aset/logo.png")
maskot.save(akar / "docs/aset/maskot.png")
logo.resize((180, 180), Image.Resampling.LANCZOS).save(akar / "web/aset/ikon-180.png")
logo.resize((32, 32), Image.Resampling.LANCZOS).save(akar / "web/aset/ikon-32.png")
logo.resize((192, 192), Image.Resampling.LANCZOS).save(akar / "web/aset/ikon-192.png")
logo.resize((512, 512), Image.Resampling.LANCZOS).save(akar / "web/aset/ikon-512.png")
ukuran = [(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]
logo.save(akar / "docs/aset/snapdesk.ico", sizes=ukuran)
logo.save(akar / "src/platform/windows/snapdesk.ico", sizes=ukuran)
print("aset siap", logo.size)
