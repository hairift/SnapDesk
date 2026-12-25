const kanvas = document.getElementById("kanvas");
const konteks = kanvas.getContext("2d");
const statusMuat = document.getElementById("status-muat");
const statusGalat = document.getElementById("status-galat");
const statusKosong = document.getElementById("status-kosong");
const pilihLayar = document.getElementById("pilih-layar");

let soket = null;
let modeTajam = true;
let audioNyala = true;
let seretAktif = false;
let konteksAudio = null;
let waktuAudio = 0;
let bingkaiTerakhir = 0;

function kirim(objek) {
  if (soket && soket.readyState === 1) soket.send(JSON.stringify(objek));
}

function koordinat(acara) {
  const kotak = kanvas.getBoundingClientRect();
  const sumber = acara.touches ? acara.touches[0] : acara;
  return {
    x: Math.min(1, Math.max(0, (sumber.clientX - kotak.left) / kotak.width)),
    y: Math.min(1, Math.max(0, (sumber.clientY - kotak.top) / kotak.height))
  };
}

function tampilkanJpeg(buffer) {
  const data = new Uint8Array(buffer);
  if (data[0] === 1) {
    const lebar = (data[1] << 8) | data[2];
    const tinggi = (data[3] << 8) | data[4];
    const blob = new Blob([data.subarray(5)], { type: "image/jpeg" });
    const url = URL.createObjectURL(blob);
    const gambar = new Image();
    gambar.onload = () => {
      if (kanvas.width !== lebar || kanvas.height !== tinggi) {
        kanvas.width = lebar;
        kanvas.height = tinggi;
      }
      konteks.drawImage(gambar, 0, 0);
      URL.revokeObjectURL(url);
      statusMuat.hidden = true;
      statusKosong.hidden = true;
      bingkaiTerakhir = Date.now();
    };
    gambar.src = url;
  } else if (data[0] === 2 && audioNyala) {
    const laju = (data[1] << 8) | data[2];
    const kanal = data[3] || 2;
    const pcm = new Int16Array(data.buffer, data.byteOffset + 4, (data.byteLength - 4) / 2);
    mainkanPcm(pcm, laju, kanal);
  }
}

function mainkanPcm(pcm, laju, kanal) {
  if (!konteksAudio) konteksAudio = new AudioContext({ sampleRate: laju });
  const bingkai = pcm.length / kanal;
  const buf = konteksAudio.createBuffer(kanal, bingkai, laju);
  for (let c = 0; c < kanal; c++) {
    const kanalData = buf.getChannelData(c);
    for (let i = 0; i < bingkai; i++) kanalData[i] = pcm[i * kanal + c] / 32768;
  }
  const sumber = konteksAudio.createBufferSource();
  sumber.buffer = buf;
  sumber.connect(konteksAudio.destination);
  const mulai = Math.max(konteksAudio.currentTime, waktuAudio);
  sumber.start(mulai);
  waktuAudio = mulai + buf.duration;
}

async function muatStatus() {
  const jawab = await fetch("/api/status");
  if (!jawab.ok) throw new Error("status");
  const data = await jawab.json();
  pilihLayar.innerHTML = "";
  (data.layar || []).forEach((layar) => {
    const opsi = document.createElement("option");
    opsi.value = String(layar.indeks);
    opsi.textContent = `${layar.nama} (${layar.lebar}x${layar.tinggi})`;
    pilihLayar.appendChild(opsi);
  });
}

function sambung() {
  const protokol = location.protocol === "https:" ? "wss" : "ws";
  soket = new WebSocket(`${protokol}://${location.host}/ws`);
  soket.binaryType = "arraybuffer";
  soket.onopen = () => {
    statusMuat.hidden = true;
    kirim({ jenis: "mode", nilai: modeTajam ? "tajam" : "hemat" });
  };
  soket.onmessage = (acara) => {
    if (acara.data instanceof ArrayBuffer) tampilkanJpeg(acara.data);
  };
  soket.onclose = () => {
    statusGalat.hidden = false;
    statusGalat.textContent = teks("terputus");
    setTimeout(sambung, 1500);
  };
  soket.onerror = () => soket.close();
}

kanvas.addEventListener("mousemove", (acara) => {
  const t = koordinat(acara);
  kirim({ jenis: "gerak", x: t.x, y: t.y });
});
kanvas.addEventListener("mousedown", (acara) => {
  const t = koordinat(acara);
  kirim({ jenis: "tombol", tombol: acara.button, turun: 1, x: t.x, y: t.y });
});
window.addEventListener("mouseup", (acara) => {
  kirim({ jenis: "tombol", tombol: acara.button, turun: 0 });
});
kanvas.addEventListener("contextmenu", (acara) => acara.preventDefault());
kanvas.addEventListener("wheel", (acara) => {
  acara.preventDefault();
  kirim({ jenis: "roda", dx: acara.deltaX, dy: -acara.deltaY });
}, { passive: false });

kanvas.addEventListener("touchstart", (acara) => {
  acara.preventDefault();
  const t = koordinat(acara);
  kirim({ jenis: "gerak", x: t.x, y: t.y });
  if (seretAktif) kirim({ jenis: "tombol", tombol: 0, turun: 1, x: t.x, y: t.y });
}, { passive: false });
kanvas.addEventListener("touchmove", (acara) => {
  acara.preventDefault();
  const t = koordinat(acara);
  kirim({ jenis: "gerak", x: t.x, y: t.y });
}, { passive: false });
kanvas.addEventListener("touchend", (acara) => {
  acara.preventDefault();
  if (seretAktif) kirim({ jenis: "tombol", tombol: 0, turun: 0 });
  else {
    kirim({ jenis: "tombol", tombol: 0, turun: 1 });
    kirim({ jenis: "tombol", tombol: 0, turun: 0 });
  }
});

window.addEventListener("keydown", (acara) => {
  if (acara.target.tagName === "INPUT" || acara.target.tagName === "SELECT") return;
  acara.preventDefault();
  kirim({ jenis: "papan", kode: acara.code, turun: 1 });
});
window.addEventListener("keyup", (acara) => {
  if (acara.target.tagName === "INPUT" || acara.target.tagName === "SELECT") return;
  kirim({ jenis: "papan", kode: acara.code, turun: 0 });
});

document.getElementById("tombol-mode").addEventListener("click", (acara) => {
  modeTajam = !modeTajam;
  acara.currentTarget.textContent = modeTajam ? teks("modeTajam") : teks("modeHemat");
  kirim({ jenis: "mode", nilai: modeTajam ? "tajam" : "hemat" });
});
document.getElementById("tombol-audio").addEventListener("click", (acara) => {
  audioNyala = !audioNyala;
  acara.currentTarget.setAttribute("aria-pressed", audioNyala ? "true" : "false");
  kirim({ jenis: "audio", nyala: audioNyala ? 1 : 0 });
  if (audioNyala && konteksAudio) konteksAudio.resume();
});
document.getElementById("tombol-tema").addEventListener("click", () => {
  document.body.classList.toggle("tema-terang");
});
document.getElementById("tombol-cad").addEventListener("click", () => kirim({ jenis: "cad" }));
pilihLayar.addEventListener("change", () => kirim({ jenis: "layar", indeks: Number(pilihLayar.value) }));

document.getElementById("tombol-papan").addEventListener("click", () => {
  document.getElementById("laci-papan").classList.toggle("buka");
});
document.getElementById("tombol-berkas").addEventListener("click", async () => {
  document.getElementById("laci-berkas").classList.toggle("buka");
  await muatDaftarBerkas();
});
document.getElementById("kirim-papan").addEventListener("click", () => {
  kirim({ jenis: "salin", nilai: document.getElementById("isi-papan").value });
});
document.getElementById("ambil-papan").addEventListener("click", async () => {
  const jawab = await fetch("/api/papan");
  document.getElementById("isi-papan").value = await jawab.text();
});

async function muatDaftarBerkas() {
  const jenis = document.getElementById("jenis-folder").value;
  const daftar = document.getElementById("daftar-berkas");
  daftar.innerHTML = "";
  try {
    const jawab = await fetch(`/api/berkas?jenis=${jenis}`);
    const data = await jawab.json();
    if (!data.length) {
      document.getElementById("status-berkas").textContent = teks("folderKosong");
      return;
    }
    document.getElementById("status-berkas").textContent = "";
    data.forEach((item) => {
      const li = document.createElement("li");
      li.textContent = item.nama;
      const a = document.createElement("a");
      a.href = `/api/berkas?jenis=${jenis}&unduhnama=${encodeURIComponent(item.nama)}`;
      a.textContent = teks("unduh");
      li.appendChild(a);
      daftar.appendChild(li);
    });
  } catch (galat) {
    document.getElementById("status-berkas").textContent = teks("gagalJaringan");
  }
}

document.getElementById("pilih-berkas").addEventListener("change", async (acara) => {
  const jenis = document.getElementById("jenis-folder").value;
  for (const berkas of acara.target.files) {
    document.getElementById("status-berkas").textContent = `${teks("mengunggah")} ${berkas.name}`;
    await fetch("/api/unggah", {
      method: "POST",
      headers: {
        "X-Nama-Berkas": berkas.name,
        "X-Jenis-Folder": jenis
      },
      body: berkas
    });
  }
  document.getElementById("status-berkas").textContent = teks("unggahSelesai");
  muatDaftarBerkas();
});

document.getElementById("sentuh-kiri").addEventListener("click", () => {
  kirim({ jenis: "tombol", tombol: 0, turun: 1 });
  kirim({ jenis: "tombol", tombol: 0, turun: 0 });
});
document.getElementById("sentuh-kanan").addEventListener("click", () => {
  kirim({ jenis: "tombol", tombol: 2, turun: 1 });
  kirim({ jenis: "tombol", tombol: 2, turun: 0 });
});
document.getElementById("sentuh-seret").addEventListener("click", (acara) => {
  seretAktif = !seretAktif;
  acara.currentTarget.setAttribute("aria-pressed", seretAktif ? "true" : "false");
});
document.getElementById("sentuh-papan").addEventListener("click", () => {
  const nilai = prompt(teks("ketikTeks"));
  if (nilai) kirim({ jenis: "teks", nilai });
});
document.getElementById("sentuh-atas").addEventListener("click", () => {
  kirim({ jenis: "roda", dx: 0, dy: 240 });
});

document.addEventListener("keydown", (acara) => {
  if (acara.key === "Escape") {
    document.getElementById("laci-papan").classList.remove("buka");
    document.getElementById("laci-berkas").classList.remove("buka");
  }
});

setInterval(() => {
  if (bingkaiTerakhir && Date.now() - bingkaiTerakhir > 4000) {
    statusKosong.hidden = false;
  }
}, 2000);

muatStatus().then(sambung).catch(() => {
  statusMuat.hidden = true;
  statusGalat.hidden = false;
  statusGalat.textContent = teks("gagalJaringan");
});
