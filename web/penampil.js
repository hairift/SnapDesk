const kanvas = document.getElementById("kanvas");
const konteks = kanvas.getContext("2d");
const statusMuat = document.getElementById("status-muat");
const statusGalat = document.getElementById("status-galat");
const statusKosong = document.getElementById("status-kosong");
const pilihLayar = document.getElementById("pilih-layar");

let soket = null;
let modeGambar = "seimbang";
let audioNyala = true;
let seretAktif = false;
let konteksAudio = null;
let waktuAudio = 0;
let bingkaiTerakhir = 0;
let dekodeSibuk = false;
let jpegTunda = null;
let dekoderH264 = null;
let bingkaiDetik = 0;
let byteDetik = 0;
let kursorX = 0;
let kursorY = 0;
let kursorTampil = 0;
const statusSambungan = document.getElementById("status-sambungan");
const toastEl = document.getElementById("toast");
const urutanMode = ["teks", "seimbang", "gerak"];
let jedaSambung = 800;
let waktuPing = 0;
let latensiMs = 0;
let toastJam = 0;
let pcWebrtc = null;
let dukungWebrtc = false;
let webrtcAktif = false;
const videoWebrtc = document.getElementById("video-webrtc");
const statusWebrtc = document.getElementById("status-webrtc");

function tampilToast(pesan) {
  toastEl.hidden = false;
  toastEl.textContent = pesan;
  clearTimeout(toastJam);
  toastJam = setTimeout(() => { toastEl.hidden = true; }, 2800);
}

function kualitasSambungan() {
  if (!soket || soket.readyState !== 1) return teks("terputus");
  // DXGI menahan bingkai yang tidak berubah, jadi fps rendah bisa berarti layar diam.
  if (!latensiMs) return teks("tersambung");
  if (latensiMs < 80) return teks("kualitasBagus");
  return teks(latensiMs < 180 ? "kualitasSedang" : "kualitasLemah");
}

function tutupLaci() {
  document.querySelectorAll(".laci.buka").forEach((laci) => {
    laci.classList.remove("buka");
    document.querySelector('[aria-controls="' + laci.id + '"]').setAttribute("aria-expanded", "false");
  });
}

for (const nama of ["atur", "papan", "berkas"]) {
  const laci = document.getElementById("laci-" + nama);
  const tombol = document.getElementById("tombol-" + nama);
  tombol.setAttribute("aria-controls", laci.id);
  tombol.setAttribute("aria-expanded", "false");
  tombol.addEventListener("click", () => {
    const buka = !laci.classList.contains("buka");
    tutupLaci();
    if (!buka) return;
    tombol.setAttribute("aria-expanded", "true");
    laci.classList.add("buka");
    if (nama === "berkas") muatDaftarBerkas();
  });
}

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

function gambarKursor() {
  if (!kursorTampil) return;
  konteks.fillStyle = "#ffffff";
  konteks.strokeStyle = "#1c2430";
  konteks.lineWidth = 1;
  konteks.beginPath();
  konteks.moveTo(kursorX, kursorY);
  konteks.lineTo(kursorX, kursorY + 16);
  konteks.lineTo(kursorX + 4, kursorY + 12);
  konteks.lineTo(kursorX + 8, kursorY + 18);
  konteks.lineTo(kursorX + 11, kursorY + 16);
  konteks.lineTo(kursorX + 7, kursorY + 11);
  konteks.lineTo(kursorX + 13, kursorY + 11);
  konteks.closePath();
  konteks.fill();
  konteks.stroke();
}

function selesaiGambar(lebar, tinggi) {
  statusMuat.hidden = true;
  statusKosong.hidden = true;
  bingkaiTerakhir = Date.now();
  bingkaiDetik += 1;
  gambarKursor();
}

function tampilkanJpeg(buffer) {
  if (dekodeSibuk) {
    jpegTunda = buffer;
    return;
  }
  dekodeSibuk = true;
  const data = new Uint8Array(buffer);
  const lebar = (data[1] << 8) | data[2];
  const tinggi = (data[3] << 8) | data[4];
  const blob = new Blob([data.subarray(5)], { type: "image/jpeg" });
  const lanjut = () => {
    dekodeSibuk = false;
    if (jpegTunda) {
      const berikut = jpegTunda;
      jpegTunda = null;
      tampilkanJpeg(berikut);
    }
  };
  if (window.createImageBitmap) {
    createImageBitmap(blob).then((gambar) => {
      if (kanvas.width !== lebar || kanvas.height !== tinggi) {
        kanvas.width = lebar;
        kanvas.height = tinggi;
      }
      konteks.drawImage(gambar, 0, 0);
      gambar.close();
      selesaiGambar(lebar, tinggi);
      lanjut();
    }).catch(lanjut);
    return;
  }
  const url = URL.createObjectURL(blob);
  const gambar = new Image();
  gambar.onload = () => {
    if (kanvas.width !== lebar || kanvas.height !== tinggi) {
      kanvas.width = lebar;
      kanvas.height = tinggi;
    }
    konteks.drawImage(gambar, 0, 0);
    URL.revokeObjectURL(url);
    selesaiGambar(lebar, tinggi);
    lanjut();
  };
  gambar.onerror = () => {
    URL.revokeObjectURL(url);
    lanjut();
  };
  gambar.src = url;
}

function siapkanH264(lebar, tinggi) {
  if (!window.VideoDecoder) return false;
  if (dekoderH264) dekoderH264.close();
  dekoderH264 = new VideoDecoder({
    output: (frame) => {
      if (kanvas.width !== frame.displayWidth || kanvas.height !== frame.displayHeight) {
        kanvas.width = frame.displayWidth;
        kanvas.height = frame.displayHeight;
      }
      konteks.drawImage(frame, 0, 0);
      frame.close();
      selesaiGambar(lebar, tinggi);
    },
    error: () => {
      dekoderH264 = null;
      kirim({ jenis: "kodek", nilai: "jpeg" });
    }
  });
  try {
    dekoderH264.configure({
      codec: "avc1.42E01E",
      codedWidth: lebar,
      codedHeight: tinggi,
      avc: { format: "annexb" }
    });
    return true;
  } catch (galat) {
    dekoderH264 = null;
    return false;
  }
}

function tampilkanPaket(buffer) {
  const data = new Uint8Array(buffer);
  byteDetik += data.byteLength;
  if (data[0] === 1) {
    tampilkanJpeg(buffer);
  } else if (data[0] === 2 && audioNyala) {
    const laju = (data[1] << 8) | data[2];
    const kanal = data[3] || 2;
    const pcm = new Int16Array(data.buffer, data.byteOffset + 4, (data.byteLength - 4) / 2);
    mainkanPcm(pcm, laju, kanal);
  } else if (data[0] === 3) {
    kursorX = (data[1] << 8) | data[2];
    kursorY = (data[3] << 8) | data[4];
    kursorTampil = data[5];
  } else if (data[0] === 4) {
    const lebar = (data[2] << 8) | data[3];
    const tinggi = (data[4] << 8) | data[5];
    if (!dekoderH264 && !siapkanH264(lebar, tinggi)) {
      kirim({ jenis: "kodek", nilai: "jpeg" });
      return;
    }
    try {
      dekoderH264.decode(new EncodedVideoChunk({
        type: data[1] ? "key" : "delta",
        timestamp: Math.round(performance.now() * 1000),
        data: data.subarray(6)
      }));
    } catch (galat) {
      kirim({ jenis: "kodek", nilai: "jpeg" });
    }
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
  dukungWebrtc = Boolean(data.webrtc);
  pilihLayar.innerHTML = "";
  (data.layar || []).forEach((layar) => {
    const opsi = document.createElement("option");
    opsi.value = String(layar.indeks);
    const nama = String(layar.nama || "").replace(/^\\\\\.\\/, "").replace(/\\/g, "");
    const label = /^DISPLAY\d+$/i.test(nama) ? `Layar ${nama.replace(/\D/g, "")}` : (nama || `Layar ${layar.indeks + 1}`);
    opsi.textContent = `${label} (${layar.lebar}x${layar.tinggi})`;
    pilihLayar.appendChild(opsi);
  });
}

function tutupWebrtc() {
  const lama = pcWebrtc;
  pcWebrtc = null;
  webrtcAktif = false;
  videoWebrtc.srcObject = null;
  lama?.close();
  if (statusWebrtc) statusWebrtc.textContent = "Video: WebSocket";
}

function gambarWebrtc(peer, waktuLalu = -1) {
  if (peer !== pcWebrtc) return;
  if (videoWebrtc.readyState >= 2 && videoWebrtc.videoWidth && waktuLalu !== videoWebrtc.currentTime) {
    waktuLalu = videoWebrtc.currentTime;
    if (kanvas.width !== videoWebrtc.videoWidth || kanvas.height !== videoWebrtc.videoHeight) {
      kanvas.width = videoWebrtc.videoWidth;
      kanvas.height = videoWebrtc.videoHeight;
    }
    konteks.drawImage(videoWebrtc, 0, 0, kanvas.width, kanvas.height);
    webrtcAktif = true;
    if (statusWebrtc) statusWebrtc.textContent = "WebRTC: tersambung";
    selesaiGambar(kanvas.width, kanvas.height);
  }
  const lanjut = () => gambarWebrtc(peer, waktuLalu);
  if (videoWebrtc.requestVideoFrameCallback) videoWebrtc.requestVideoFrameCallback(lanjut);
  else requestAnimationFrame(lanjut);
}

async function mulaiWebrtc() {
  tutupWebrtc();
  if (!dukungWebrtc || !window.RTCPeerConnection || soket?.readyState !== 1) return;
  let peer;
  try {
    peer = new RTCPeerConnection({ iceServers: [] });
    pcWebrtc = peer;
    peer.addTransceiver("video", { direction: "recvonly" });
    peer.ontrack = ({ streams, track }) => {
      if (peer !== pcWebrtc) return;
      videoWebrtc.srcObject = streams[0] || new MediaStream([track]);
      track.onended = () => { if (peer === pcWebrtc) tutupWebrtc(); };
      videoWebrtc.play().then(() => gambarWebrtc(peer)).catch(track.onended);
    };
    peer.onicecandidate = ({ candidate }) => {
      if (peer === pcWebrtc && candidate) kirim({ jenis: "webrtc-ice", kandidat: candidate.candidate });
    };
    peer.onconnectionstatechange = () => {
      if (peer === pcWebrtc && ["failed", "disconnected"].includes(peer.connectionState)) tutupWebrtc();
    };
    const tawar = await peer.createOffer();
    await peer.setLocalDescription(tawar);
    if (peer !== pcWebrtc) return;
    kirim({ jenis: "webrtc-tawar", sdp: tawar.sdp });
    if (statusWebrtc) statusWebrtc.textContent = "WebRTC: menyambung";
    setTimeout(() => { if (peer === pcWebrtc && !webrtcAktif) tutupWebrtc(); }, 8000);
  } catch {
    if (peer === pcWebrtc) tutupWebrtc();
  }
}

async function terimaJawabanWebrtc(teksJson) {
  const peer = pcWebrtc;
  if (!peer) return;
  try {
    const { sdp } = JSON.parse(teksJson);
    await peer.setRemoteDescription({ type: "answer", sdp });
  } catch {
    if (peer === pcWebrtc) tutupWebrtc();
  }
}

function sambung() {
  const protokol = location.protocol === "https:" ? "wss" : "ws";
  soket = new WebSocket(`${protokol}://${location.host}/ws`);
  soket.binaryType = "arraybuffer";
  soket.onopen = () => {
    statusMuat.hidden = true;
    statusGalat.hidden = true;
    window.mulaiMuat = Date.now();
    bingkaiTerakhir = 0;
    jedaSambung = 800;
    kirim({ jenis: "mode", nilai: modeGambar });
    kirim({ jenis: "kodek", nilai: window.VideoDecoder ? "h264" : "jpeg" });
    mulaiWebrtc();
    waktuPing = Date.now();
    kirim({ jenis: "ping", t: waktuPing });
    tampilToast(teks("tersambung"));
  };
  soket.onmessage = (acara) => {
    if (acara.data instanceof ArrayBuffer) {
      const jenis = new Uint8Array(acara.data)[0];
      if (!webrtcAktif || (jenis !== 1 && jenis !== 4)) tampilkanPaket(acara.data);
    } else if (typeof acara.data === "string" && acara.data.indexOf("webrtc-jawab") !== -1) {
      terimaJawabanWebrtc(acara.data);
    } else if (typeof acara.data === "string" && acara.data.indexOf("webrtc-galat") !== -1) {
      tutupWebrtc();
    } else if (typeof acara.data === "string" && acara.data.indexOf("ping") !== -1) {
      latensiMs = Math.max(1, Date.now() - waktuPing);
    }
  };
  soket.onclose = () => {
    const pesan = navigator.onLine ? teks("hostMati") : teks("jaringanPutus");
    statusKosong.hidden = true;
    tutupWebrtc();
    latensiMs = 0;
    statusGalat.hidden = false;
    statusGalat.textContent = `${pesan} ${teks("cobaLagiDalam")} ${Math.round(jedaSambung / 1000)} dtk.`;
    tampilToast(pesan);
    setTimeout(sambung, jedaSambung);
    jedaSambung = Math.min(jedaSambung * 2, 8000);
  };
  soket.onerror = () => soket.close();
}

kanvas.addEventListener("mousemove", (acara) => {
  const t = koordinat(acara);
  kirim({ jenis: "gerak", x: t.x, y: t.y });
});
const tombolTurun = new Set();
kanvas.addEventListener("mousedown", (acara) => {
  tutupLaci();
  tombolTurun.add(acara.button);
  const t = koordinat(acara);
  kirim({ jenis: "tombol", tombol: acara.button, turun: 1, x: t.x, y: t.y });
});
window.addEventListener("mouseup", (acara) => {
  if (!tombolTurun.delete(acara.button)) return;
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

kanvas.addEventListener("touchcancel", () => {
  if (seretAktif) kirim({ jenis: "tombol", tombol: 0, turun: 0 });
});

const kunciTurun = new Set();
window.addEventListener("keydown", (acara) => {
  if (acara.defaultPrevented || acara.target.closest?.("input, select, button, a, textarea")) return;
  if (acara.key === "Tab" || document.querySelector(".laci.buka")) return;
  acara.preventDefault();
  kunciTurun.add(acara.code);
  kirim({ jenis: "papan", kode: acara.code, turun: 1 });
});
window.addEventListener("keyup", (acara) => {
  if (kunciTurun.delete(acara.code)) kirim({ jenis: "papan", kode: acara.code, turun: 0 });
});
window.addEventListener("blur", () => {
  for (const kode of kunciTurun) kirim({ jenis: "papan", kode, turun: 0 });
  for (const tombol of tombolTurun) kirim({ jenis: "tombol", tombol, turun: 0 });
  kunciTurun.clear();
  tombolTurun.clear();
});

document.getElementById("tombol-mode").addEventListener("click", (acara) => {
  const i = urutanMode.indexOf(modeGambar);
  modeGambar = urutanMode[(i + 1) % urutanMode.length];
  const kunci = modeGambar === "teks" ? "modeTeks" : modeGambar === "gerak" ? "modeGerak" : "modeSeimbang";
  acara.currentTarget.dataset.i18n = kunci;
  acara.currentTarget.textContent = teks(kunci);
  kirim({ jenis: "mode", nilai: modeGambar });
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
document.getElementById("tombol-virtual").addEventListener("click", async () => {
  try {
    const jawab = await fetch("/api/status");
    if (!jawab.ok) throw new Error("status");
    const data = await jawab.json();
    if (data.virtual) kirim({ jenis: "virtual", nilai: "hapus" });
    else kirim({ jenis: "virtual", nilai: "tambah", lebar: 1280, tinggi: 720 });
    setTimeout(() => { muatStatus().catch(() => tampilToast(teks("gagalJaringan"))); }, 300);
  } catch {
    tampilToast(teks("gagalJaringan"));
  }
});
document.getElementById("tombol-penuh").addEventListener("click", async () => {
  try {
    if (document.fullscreenElement) await document.exitFullscreen();
    else await document.getElementById("panggung").requestFullscreen();
  } catch (galat) {
    tampilToast(teks("gagalJaringan"));
  }
});
pilihLayar.addEventListener("change", () => kirim({ jenis: "layar", indeks: Number(pilihLayar.value) }));

document.getElementById("kirim-papan").addEventListener("click", () => {
  kirim({ jenis: "salin", nilai: document.getElementById("isi-papan").value });
  tampilToast(teks("kirimPapan"));
});
document.getElementById("ambil-papan").addEventListener("click", async () => {
  try {
    const jawab = await fetch("/api/papan");
    if (!jawab.ok) throw new Error("papan");
    document.getElementById("isi-papan").value = await jawab.text();
  } catch {
    tampilToast(teks("gagalJaringan"));
  }
});

async function muatDaftarBerkas() {
  const jenis = document.getElementById("jenis-folder").value;
  const daftar = document.getElementById("daftar-berkas");
  daftar.innerHTML = "";
  try {
    const jawab = await fetch(`/api/berkas?jenis=${jenis}`);
    if (!jawab.ok) throw new Error("berkas");
    const data = await jawab.json();
    if (jenis !== folder.value) return;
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

const folder = document.getElementById("jenis-folder");
folder.addEventListener("change", muatDaftarBerkas);
document.getElementById("pilih-berkas").addEventListener("change", async (acara) => {
  const pilihan = acara.target;
  const status = document.getElementById("status-berkas");
  if (!pilihan.files.length) return;
  pilihan.disabled = folder.disabled = true;
  try {
    for (const berkas of pilihan.files) {
      status.textContent = teks("mengunggah") + " " + berkas.name;
      const jawab = await fetch("/api/unggah", {
        method: "POST",
        headers: {
          "X-Nama-Berkas": berkas.name,
          "X-Jenis-Folder": folder.value
        },
        body: berkas
      });
      if (!jawab.ok) throw new Error("unggah");
    }
    tampilToast(teks("unggahSelesai"));
    await muatDaftarBerkas();
  } catch {
    status.textContent = teks("gagalJaringan");
  } finally {
    pilihan.value = "";
    pilihan.disabled = folder.disabled = false;
  }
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
  const kotak = document.getElementById("ketik-lunak");
  kotak.hidden = false;
  kotak.focus();
});
document.getElementById("ketik-lunak").addEventListener("keydown", (acara) => {
  if (acara.key !== "Enter") return;
  const nilai = acara.currentTarget.value;
  if (nilai) kirim({ jenis: "teks", nilai });
  acara.currentTarget.value = "";
  acara.currentTarget.hidden = true;
});
document.getElementById("sentuh-atas").addEventListener("click", () => {
  kirim({ jenis: "roda", dx: 0, dy: 240 });
});

document.addEventListener("keydown", (acara) => {
  if (acara.key === "Escape" && document.querySelector(".laci.buka")) {
    acara.preventDefault();
    document.querySelector('[aria-expanded="true"]').focus();
    tutupLaci();
  }
});

setInterval(() => {
  if (statusGalat.hidden && !bingkaiTerakhir && Date.now() - (window.mulaiMuat || Date.now()) > 4000) {
    statusKosong.hidden = false;
  }
}, 2000);

setInterval(() => {
  const mbps = (byteDetik * 8 / 1000000).toFixed(1);
  const res = kanvas.width && kanvas.height ? `${kanvas.width}x${kanvas.height}` : "--";
  const latensi = latensiMs ? `${latensiMs} ms` : "-- ms";
  statusSambungan.textContent = `${bingkaiDetik} fps · ${mbps} Mbps · ${res} · ${latensi} · ${kualitasSambungan()}`;
  bingkaiDetik = 0;
  byteDetik = 0;
  if (soket && soket.readyState === 1) {
    waktuPing = Date.now();
    kirim({ jenis: "ping", t: waktuPing });
  }
}, 1000);

window.mulaiMuat = Date.now();
muatStatus().then(sambung).catch(() => {
  statusMuat.hidden = true;
  statusGalat.hidden = false;
  statusGalat.textContent = teks("gagalJaringan");
});
