const formulir = document.getElementById("formulir-masuk");
const pesan = document.getElementById("pesan-galat");

formulir.addEventListener("submit", async (acara) => {
  acara.preventDefault();
  pesan.textContent = "";
  const kode = document.getElementById("kode").value.trim();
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
    if (!jawab.ok) {
      pesan.textContent = teks("kodeSalah");
      return;
    }
    location.href = "/";
  } catch (galat) {
    pesan.textContent = teks("gagalJaringan");
  }
});
