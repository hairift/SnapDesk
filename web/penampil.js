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
let fpsTerakhir = 0;
let toastJam = 0;
let pcWebrtc = null;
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
  if (fpsTerakhir >= 12 && latensiMs > 0 && latensiMs < 80) return teks("kualitasBagus");
  if (fpsTerakhir >= 6) return teks("kualitasSedang");
  return teks("kualitasLemah");
}

function tutupLaci() {
  document.getElementById("laci-papan").classList.remove("buka");
  document.getElementById("laci-berkas").classList.remove("buka");
  document.getElementById("laci-atur").classList.remove("buka");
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

function gambarWebrtc() {
  if (!pcWebrtc) return;
  if (videoWebrtc.videoWidth) {
    if (kanvas.width !== videoWebrtc.videoWidth || kanvas.height !== videoWebrtc.videoHeight) {
      kanvas.width = videoWebrtc.videoWidth;
      kanvas.height = videoWebrtc.videoHeight;
    }
    konteks.drawImage(videoWebrtc, 0, 0, kanvas.width, kanvas.height);
    webrtcAktif = true;
    if (statusWebrtc) statusWebrtc.textContent = "WebRTC: tersambung";
    selesaiGambar(kanvas.width, kanvas.height);
  }
  if (pcWebrtc) requestAnimationFrame(gambarWebrtc);
}

async function mulaiWebrtc() {
  if (!window.RTCPeerConnection || !soket || soket.readyState !== 1) return;
  try {
    if (pcWebrtc) pcWebrtc.close();
    webrtcAktif = false;
    pcWebrtc = new RTCPeerConnection({ iceServers: [] });
    pcWebrtc.addTransceiver("video", { direction: "recvonly" });
    pcWebrtc.ontrack = (acara) => {
      videoWebrtc.srcObject = acara.streams[0] || new MediaStream([acara.track]);
      videoWebrtc.play().catch(() => {});
      if (statusWebrtc) statusWebrtc.textContent = "WebRTC: trek diterima";
      gambarWebrtc();
    };
    pcWebrtc.onicecandidate = (acara) => {
      if (acara.candidate) kirim({ jenis: "webrtc-ice", kandidat: acara.candidate.candidate });
    };
    pcWebrtc.onconnectionstatechange = () => {
      if (!pcWebrtc) return;
      if (pcWebrtc.connectionState === "failed" || pcWebrtc.connectionState === "disconnected") {
        webrtcAktif = false;
        if (statusWebrtc) statusWebrtc.textContent = "WebRTC: cadangan WebSocket";
      }
    };
    const tawar = await pcWebrtc.createOffer();
    await pcWebrtc.setLocalDescription(tawar);
    kirim({ jenis: "webrtc-tawar", sdp: tawar.sdp });
    if (statusWebrtc) statusWebrtc.textContent = "WebRTC: menyambung";
  } catch (galat) {
    webrtcAktif = false;
    if (statusWebrtc) statusWebrtc.textContent = "WebRTC: cadangan WebSocket";
  }
}

async function terimaJawabanWebrtc(teksJson) {
  try {
    const data = JSON.parse(teksJson);
    if (!pcWebrtc || !data.sdp) return;
    await pcWebrtc.setRemoteDescription({ type: "answer", sdp: data.sdp });
  } catch (galat) {
    webrtcAktif = false;
    if (statusWebrtc) statusWebrtc.textContent = "WebRTC: cadangan WebSocket";
  }
}

function sambung() {
  const protokol = location.protocol === "https:" ? "wss" : "ws";
  soket = new WebSocket(`${protokol}://${location.host}/ws`);
  soket.binaryType = "arraybuffer";
  soket.onopen = () => {
    statusMuat.hidden = true;
    statusGalat.hidden = true;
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
      if (!webrtcAktif) tampilkanPaket(acara.data);
    } else if (typeof acara.data === "string" && acara.data.indexOf("webrtc-jawab") !== -1) {
      terimaJawabanWebrtc(acara.data);
    } else if (typeof acara.data === "string" && acara.data.indexOf("webrtc-galat") !== -1) {
      webrtcAktif = false;
      if (statusWebrtc) statusWebrtc.textContent = "WebRTC: cadangan WebSocket";
    } else if (typeof acara.data === "string" && acara.data.indexOf("ping") !== -1) {
      latensiMs = Math.max(1, Date.now() - waktuPing);
    }
  };
  soket.onclose = () => {
    const pesan = navigator.onLine ? teks("hostMati") : teks("jaringanPutus");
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
  const i = urutanMode.indexOf(modeGambar);
  modeGambar = urutanMode[(i + 1) % urutanMode.length];
  const kunci = modeGambar === "teks" ? "modeTeks" : modeGambar === "gerak" ? "modeGerak" : "modeSeimbang";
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
  const jawab = await fetch("/api/status");
  const data = await jawab.json();
  if (data.virtual) kirim({ jenis: "virtual", nilai: "hapus" });
  else kirim({ jenis: "virtual", nilai: "tambah", lebar: 1280, tinggi: 720 });
  setTimeout(() => { muatStatus().catch(() => {}); }, 300);
});
document.getElementById("tombol-atur").addEventListener("click", () => {
  const laci = document.getElementById("laci-atur");
  const buka = !laci.classList.contains("buka");
  tutupLaci();
  if (buka) laci.classList.add("buka");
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

document.getElementById("tombol-papan").addEventListener("click", () => {
  const laci = document.getElementById("laci-papan");
  const buka = !laci.classList.contains("buka");
  tutupLaci();
  if (buka) laci.classList.add("buka");
});
document.getElementById("tombol-berkas").addEventListener("click", async () => {
  const laci = document.getElementById("laci-berkas");
  const buka = !laci.classList.contains("buka");
  tutupLaci();
  if (buka) {
    laci.classList.add("buka");
    await muatDaftarBerkas();
  }
});
document.getElementById("kirim-papan").addEventListener("click", () => {
  kirim({ jenis: "salin", nilai: document.getElementById("isi-papan").value });
  tampilToast(teks("kirimPapan"));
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
  if (acara.key === "Escape") tutupLaci();
});

setInterval(() => {
  if (!bingkaiTerakhir && Date.now() - (window.mulaiMuat || Date.now()) > 4000) {
    statusKosong.hidden = false;
  }
}, 2000);

setInterval(() => {
  const mbps = (byteDetik * 8 / 1000000).toFixed(1);
  const res = kanvas.width && kanvas.height ? `${kanvas.width}x${kanvas.height}` : "--";
  fpsTerakhir = bingkaiDetik;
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
