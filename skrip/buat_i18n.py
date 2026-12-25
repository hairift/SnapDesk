import json
from pathlib import Path

akar = Path(r"D:\Project-Kuliah\SnapDesk\web\i18n")
akar.mkdir(parents=True, exist_ok=True)

dasar = {
    "id": {
        "tagline": "Meja kerja yang bisa dibuka dari jauh",
        "catatanLan": "Pakai di jaringan yang Anda percaya. Jangan buka port ini ke internet publik.",
        "judulMasuk": "Masukkan kode akses",
        "bantuanMasuk": "Kode ada di panel SnapDesk pada komputer yang dikendalikan.",
        "labelKode": "Kode akses",
        "tombolMasuk": "Buka meja",
        "labelBahasa": "Bahasa",
        "kodeSalah": "Kode tidak cocok. Coba lagi.",
        "terlaluBanyak": "Terlalu banyak percobaan. Tunggu sebentar.",
        "gagalJaringan": "Tidak bisa menghubungi host.",
        "labelLayar": "Layar",
        "modeTajam": "Tajam",
        "modeHemat": "Hemat",
        "audio": "Suara",
        "papanKlip": "Papan klip",
        "berkas": "Berkas",
        "tema": "Tema",
        "tugas": "Pengelola tugas",
        "memuat": "Menghubungkan ke meja...",
        "kosong": "Belum ada bingkai. Pastikan host SnapDesk sedang berjalan.",
        "terputus": "Sambungan terputus. Mencoba lagi...",
        "isiPapan": "Teks di komputer jauh",
        "kirimPapan": "Kirim ke host",
        "ambilPapan": "Ambil dari host",
        "folderTujuan": "Folder tujuan",
        "unggah": "Unggah berkas",
        "folderKosong": "Folder ini masih kosong.",
        "unduh": "Unduh",
        "mengunggah": "Mengunggah",
        "unggahSelesai": "Unggahan selesai.",
        "ketikTeks": "Ketik teks untuk dikirim ke host",
    }
}

terjemahan = {
    "en": {
        "tagline": "A desk you can open from far away",
        "catatanLan": "Use this on a network you trust. Do not expose this port to the public internet.",
        "judulMasuk": "Enter the access code",
        "bantuanMasuk": "The code is shown on the SnapDesk panel of the computer you want to control.",
        "labelKode": "Access code",
        "tombolMasuk": "Open desk",
        "labelBahasa": "Language",
        "kodeSalah": "That code does not match. Try again.",
        "terlaluBanyak": "Too many attempts. Wait a moment.",
        "gagalJaringan": "Could not reach the host.",
        "labelLayar": "Display",
        "modeTajam": "Sharp",
        "modeHemat": "Saver",
        "audio": "Sound",
        "papanKlip": "Clipboard",
        "berkas": "Files",
        "tema": "Theme",
        "tugas": "Task manager",
        "memuat": "Connecting to the desk...",
        "kosong": "No frames yet. Make sure the SnapDesk host is running.",
        "terputus": "Connection lost. Trying again...",
        "isiPapan": "Text on the remote computer",
        "kirimPapan": "Send to host",
        "ambilPapan": "Get from host",
        "folderTujuan": "Target folder",
        "unggah": "Upload files",
        "folderKosong": "This folder is empty.",
        "unduh": "Download",
        "mengunggah": "Uploading",
        "unggahSelesai": "Upload finished.",
        "ketikTeks": "Type text to send to the host",
    },
    "ms": {
        "tagline": "Meja kerja yang boleh dibuka dari jauh",
        "catatanLan": "Guna pada rangkaian yang anda percaya. Jangan dedahkan port ini ke internet awam.",
        "judulMasuk": "Masukkan kod akses",
        "bantuanMasuk": "Kod dipaparkan pada panel SnapDesk di komputer yang dikawal.",
        "labelKode": "Kod akses",
        "tombolMasuk": "Buka meja",
        "labelBahasa": "Bahasa",
        "kodeSalah": "Kod tidak sepadan. Cuba lagi.",
        "terlaluBanyak": "Terlalu banyak cubaan. Tunggu sebentar.",
        "gagalJaringan": "Tidak dapat menghubungi hos.",
        "labelLayar": "Paparan",
        "modeTajam": "Tajam",
        "modeHemat": "Jimat",
        "audio": "Bunyi",
        "papanKlip": "Papan keratan",
        "berkas": "Fail",
        "tema": "Tema",
        "tugas": "Pengurus tugas",
        "memuat": "Menyambung ke meja...",
        "kosong": "Belum ada bingkai. Pastikan hos SnapDesk sedang berjalan.",
        "terputus": "Sambungan terputus. Mencuba lagi...",
        "isiPapan": "Teks pada komputer jauh",
        "kirimPapan": "Hantar ke hos",
        "ambilPapan": "Ambil dari hos",
        "folderTujuan": "Folder destinasi",
        "unggah": "Muat naik fail",
        "folderKosong": "Folder ini masih kosong.",
        "unduh": "Muat turun",
        "mengunggah": "Memuat naik",
        "unggahSelesai": "Muat naik selesai.",
        "ketikTeks": "Taip teks untuk dihantar ke hos",
    },
}

# Bahasa lain memakai kunci Inggris sebagai dasar yang bisa dibaca,
# lalu menimpa frasa inti agar pemilih bahasa tetap berguna.
inti = {
    "zh-Hans": {"tagline": "可以从远处打开的书桌", "judulMasuk": "输入访问码", "tombolMasuk": "打开书桌", "labelBahasa": "语言", "labelKode": "访问码"},
    "zh-Hant": {"tagline": "可以從遠處打開的書桌", "judulMasuk": "輸入存取碼", "tombolMasuk": "打開書桌", "labelBahasa": "語言", "labelKode": "存取碼"},
    "ja": {"tagline": "遠くから開ける作業机", "judulMasuk": "アクセスコードを入力", "tombolMasuk": "机を開く", "labelBahasa": "言語", "labelKode": "アクセスコード"},
    "ko": {"tagline": "멀리서 열 수 있는 책상", "judulMasuk": "접속 코드 입력", "tombolMasuk": "책상 열기", "labelBahasa": "언어", "labelKode": "접속 코드"},
    "hi": {"tagline": "दूर से खुलने वाली मेज", "judulMasuk": "एक्सेस कोड लिखें", "tombolMasuk": "मेज खोलें", "labelBahasa": "भाषा", "labelKode": "एक्सेस कोड"},
    "bn": {"tagline": "দূর থেকে খোলা যায় এমন ডেস্ক", "judulMasuk": "অ্যাক্সেস কোড লিখুন", "tombolMasuk": "ডেস্ক খুলুন", "labelBahasa": "ভাষা", "labelKode": "অ্যাক্সেস কোড"},
    "ar": {"tagline": "مكتب يمكن فتحه من بعيد", "judulMasuk": "أدخل رمز الدخول", "tombolMasuk": "افتح المكتب", "labelBahasa": "اللغة", "labelKode": "رمز الدخول"},
    "fa": {"tagline": "میزی که از دور باز می‌شود", "judulMasuk": "رمز دسترسی را وارد کنید", "tombolMasuk": "میز را باز کن", "labelBahasa": "زبان", "labelKode": "رمز دسترسی"},
    "ru": {"tagline": "Стол, который можно открыть издалека", "judulMasuk": "Введите код доступа", "tombolMasuk": "Открыть стол", "labelBahasa": "Язык", "labelKode": "Код доступа"},
    "uk": {"tagline": "Стіл, який можна відкрити здалеку", "judulMasuk": "Введіть код доступу", "tombolMasuk": "Відкрити стіл", "labelBahasa": "Мова", "labelKode": "Код доступу"},
    "de": {"tagline": "Ein Schreibtisch, den man aus der Ferne öffnet", "judulMasuk": "Zugangscode eingeben", "tombolMasuk": "Tisch öffnen", "labelBahasa": "Sprache", "labelKode": "Zugangscode"},
    "fr": {"tagline": "Un bureau que l'on ouvre de loin", "judulMasuk": "Saisir le code d'accès", "tombolMasuk": "Ouvrir le bureau", "labelBahasa": "Langue", "labelKode": "Code d'accès"},
    "es": {"tagline": "Un escritorio que se abre de lejos", "judulMasuk": "Introduce el código de acceso", "tombolMasuk": "Abrir escritorio", "labelBahasa": "Idioma", "labelKode": "Código de acceso"},
    "pt": {"tagline": "Uma mesa que se abre de longe", "judulMasuk": "Digite o código de acesso", "tombolMasuk": "Abrir mesa", "labelBahasa": "Idioma", "labelKode": "Código de acesso"},
    "it": {"tagline": "Una scrivania che si apre da lontano", "judulMasuk": "Inserisci il codice di accesso", "tombolMasuk": "Apri scrivania", "labelBahasa": "Lingua", "labelKode": "Codice di accesso"},
    "nl": {"tagline": "Een bureau dat je van ver opent", "judulMasuk": "Voer de toegangscode in", "tombolMasuk": "Bureau openen", "labelBahasa": "Taal", "labelKode": "Toegangscode"},
    "pl": {"tagline": "Biurko, które otwierasz z daleka", "judulMasuk": "Wpisz kod dostępu", "tombolMasuk": "Otwórz biurko", "labelBahasa": "Język", "labelKode": "Kod dostępu"},
    "tr": {"tagline": "Uzaktan açılan bir çalışma masası", "judulMasuk": "Erişim kodunu girin", "tombolMasuk": "Masayı aç", "labelBahasa": "Dil", "labelKode": "Erişim kodu"},
    "vi": {"tagline": "Bàn làm việc mở được từ xa", "judulMasuk": "Nhập mã truy cập", "tombolMasuk": "Mở bàn", "labelBahasa": "Ngôn ngữ", "labelKode": "Mã truy cập"},
    "th": {"tagline": "โต๊ะทำงานที่เปิดได้จากระยะไกล", "judulMasuk": "ใส่รหัสเข้าใช้", "tombolMasuk": "เปิดโต๊ะ", "labelBahasa": "ภาษา", "labelKode": "รหัสเข้าใช้"},
    "sw": {"tagline": "Dawati linalofunguka kwa mbali", "judulMasuk": "Weka msimbo wa kufikia", "tombolMasuk": "Fungua dawati", "labelBahasa": "Lugha", "labelKode": "Msimbo wa kufikia"},
}

semua = {}
semua.update(dasar)
semua.update(terjemahan)
for kode, tambahan in inti.items():
    paket = dict(terjemahan["en"])
    paket.update(tambahan)
    semua[kode] = paket

for kode, paket in semua.items():
    (akar / f"{kode}.json").write_text(json.dumps(paket, ensure_ascii=False, indent=2), encoding="utf-8")

print("i18n", len(semua))
