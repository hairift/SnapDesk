const formulir = document.getElementById("formulir-masuk");
const pesan = document.getElementById("pesan-galat");

const isian = document.getElementById("kode");
const tombol = formulir.querySelector("button");
isian.addEventListener("input", () => {
  isian.removeAttribute("aria-invalid");
  pesan.textContent = "";
});

formulir.addEventListener("submit", async (acara) => {
  acara.preventDefault();
  pesan.textContent = "";
  if (tombol.disabled) return;
  const kode = isian.value.trim().toUpperCase();
  tombol.disabled = true;
  try {
    const jawab = await fetch("/api/masuk", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ kode })
    });
    if (jawab.status === 429) {
      pesan.textContent = teks("terlaluBanyak");
      return;
    }
    if (jawab.status >= 500) throw new Error("host");
    if (!jawab.ok) {
      isian.setAttribute("aria-invalid", "true");
      isian.select();
      pesan.textContent = teks("kodeSalah");
      return;
    }
    location.href = "/";
  } catch (galat) {
    pesan.textContent = teks("gagalJaringan");
  } finally {
    tombol.disabled = false;
  }
});
