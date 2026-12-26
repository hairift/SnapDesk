const DAFTAR_BAHASA = [
  ["id", "Bahasa Indonesia"], ["en", "English"], ["ms", "Bahasa Melayu"],
  ["zh-Hans", "简体中文"], ["zh-Hant", "繁體中文"], ["ja", "日本語"], ["ko", "한국어"],
  ["hi", "हिन्दी"], ["bn", "বাংলা"], ["ar", "العربية"], ["fa", "فارسی"],
  ["ru", "Русский"], ["uk", "Українська"], ["de", "Deutsch"], ["fr", "Français"],
  ["es", "Español"], ["pt", "Português"], ["it", "Italiano"], ["nl", "Nederlands"],
  ["pl", "Polski"], ["tr", "Türkçe"], ["vi", "Tiếng Việt"], ["th", "ไทย"],
  ["sw", "Kiswahili"]
];

let kamus = {};

function teks(kunci) {
  return kamus[kunci] || kunci;
}

function terapkanKamus() {
  document.querySelectorAll("[data-i18n]").forEach((elemen) => {
    const kunci = elemen.getAttribute("data-i18n");
    if (kamus[kunci]) elemen.textContent = kamus[kunci];
  });
  document.querySelectorAll("[data-i18n-aria]").forEach((elemen) => {
    const kunci = elemen.getAttribute("data-i18n-aria");
    if (kamus[kunci]) {
      elemen.setAttribute("aria-label", kamus[kunci]);
      elemen.title = kamus[kunci];
    }
  });
  document.documentElement.lang = localStorage.getItem("snapdesk-bahasa") || "id";
  document.documentElement.dir = ["ar", "fa"].includes(document.documentElement.lang) ? "rtl" : "ltr";
}

async function muatBahasa(kode) {
  const jawab = await fetch(`i18n/${kode}.json`);
  kamus = await jawab.json();
  localStorage.setItem("snapdesk-bahasa", kode);
  terapkanKamus();
}

function isiPilihanBahasa() {
  const pilih = document.getElementById("bahasa");
  if (!pilih) return;
  DAFTAR_BAHASA.forEach(([kode, nama]) => {
    const opsi = document.createElement("option");
    opsi.value = kode;
    opsi.textContent = nama;
    pilih.appendChild(opsi);
  });
  pilih.value = localStorage.getItem("snapdesk-bahasa") || "id";
  if (![...pilih.options].some((o) => o.value === pilih.value)) pilih.value = "id";
  pilih.addEventListener("change", () => muatBahasa(pilih.value));
}

isiPilihanBahasa();
muatBahasa(localStorage.getItem("snapdesk-bahasa") || "id").catch(() => muatBahasa("en"));
