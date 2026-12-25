import Foundation
import Network

final class PeladenSnapDesk {
    private let pengaturan: PengaturanSnapDesk
    private var pendengar: NWListener?
    private let antrean = DispatchQueue(label: "snapdesk.peladen")

    init(pengaturan: PengaturanSnapDesk) {
        self.pengaturan = pengaturan
    }

    func mulai() throws {
        let porto = NWEndpoint.Port(rawValue: UInt16(pengaturan.porto))!
        let pendengar = try NWListener(using: .tcp, on: porto)
        pendengar.newConnectionHandler = { [weak self] sambungan in
            self?.layani(sambungan)
        }
        pendengar.start(queue: antrean)
        self.pendengar = pendengar
        print("Peladen Swift siap di porto \(pengaturan.porto)")
    }

    private func layani(_ sambungan: NWConnection) {
        sambungan.start(queue: antrean)
        sambungan.receive(minimumIncompleteLength: 1, maximumLength: 64 * 1024) { [weak self] data, _, _, _ in
            guard let self, let data, let teks = String(data: data, encoding: .utf8) else {
                sambungan.cancel()
                return
            }
            self.jawab(sambungan, permintaan: teks)
        }
    }

    private func jawab(_ sambungan: NWConnection, permintaan: String) {
        let baris = permintaan.split(separator: "\r\n", maxSplits: 1).first ?? ""
        let bagian = baris.split(separator: " ")
        let jalur = bagian.count >= 2 ? String(bagian[1]) : "/"

        if jalur.hasPrefix("/ws") {
            mulaiAliran(sambungan, permintaan: permintaan)
            return
        }
        if jalur == "/api/masuk" {
            let tubuh = permintaan.components(separatedBy: "\r\n\r\n").last ?? ""
            let cocok = tubuh.contains(pengaturan.kodeAkses)
            let isi = cocok ? "{\"ok\":true}" : "{\"ok\":false}"
            var kepala = "HTTP/1.1 \(cocok ? 200 : 401) OK\r\nContent-Type: application/json\r\nContent-Length: \(isi.utf8.count)\r\nConnection: close\r\n"
            if cocok {
                kepala += "Set-Cookie: snapdesk=\(pengaturan.tokenSesi); HttpOnly; Path=/\r\n"
            }
            kepala += "\r\n\(isi)"
            kirim(sambungan, kepala)
            return
        }

        let nama = jalur == "/" ? (permintaan.contains(pengaturan.tokenSesi) ? "penampil.html" : "masuk.html") : String(jalur.dropFirst())
        let berkas = URL(fileURLWithPath: FileManager.default.currentDirectoryPath).appendingPathComponent("web").appendingPathComponent(nama)
        if let data = try? Data(contentsOf: berkas) {
            var kepala = "HTTP/1.1 200 OK\r\nContent-Type: \(mime(nama))\r\nContent-Length: \(data.count)\r\nConnection: close\r\n\r\n"
            var paket = Data(kepala.utf8)
            paket.append(data)
            sambungan.send(content: paket, completion: .contentProcessed { _ in sambungan.cancel() })
            return
        }
        kirim(sambungan, "HTTP/1.1 404 Not Found\r\nContent-Length: 6\r\nConnection: close\r\n\r\nhilang")
    }

    private func mulaiAliran(_ sambungan: NWConnection, permintaan: String) {
        guard permintaan.contains(pengaturan.tokenSesi) else {
            kirim(sambungan, "HTTP/1.1 401 Unauthorized\r\nContent-Length: 4\r\nConnection: close\r\n\r\nauth")
            return
        }
        guard let kunci = nilaiHeader(permintaan, nama: "Sec-WebSocket-Key") else {
            sambungan.cancel()
            return
        }
        let terima = kunciWebSocket(kunci)
        let jawab = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: \(terima)\r\n\r\n"
        sambungan.send(content: Data(jawab.utf8), completion: .contentProcessed { [weak self] _ in
            self?.kirimBingkai(sambungan)
        })
    }

    private func kirimBingkai(_ sambungan: NWConnection) {
        guard let (jpeg, lebar, tinggi) = TangkapLayar.jpeg(kualitas: pengaturan.kualitasJpeg) else {
            antrean.asyncAfter(deadline: .now() + 0.1) { [weak self] in self?.kirimBingkai(sambungan) }
            return
        }
        var muatan = Data([1, UInt8(lebar >> 8), UInt8(lebar & 0xFF), UInt8(tinggi >> 8), UInt8(tinggi & 0xFF)])
        muatan.append(jpeg)
        sambungan.send(content: bungkusWebSocket(muatan), completion: .contentProcessed { [weak self] galat in
            if galat != nil { sambungan.cancel(); return }
            let jeda = 1.0 / Double(max(4, self?.pengaturan.fpsTarget ?? 12))
            self?.antrean.asyncAfter(deadline: .now() + jeda) { self?.kirimBingkai(sambungan) }
        })
    }

    private func kirim(_ sambungan: NWConnection, _ teks: String) {
        sambungan.send(content: Data(teks.utf8), completion: .contentProcessed { _ in sambungan.cancel() })
    }
}

private func mime(_ nama: String) -> String {
    if nama.hasSuffix(".html") { return "text/html; charset=utf-8" }
    if nama.hasSuffix(".css") { return "text/css; charset=utf-8" }
    if nama.hasSuffix(".js") { return "application/javascript; charset=utf-8" }
    if nama.hasSuffix(".json") { return "application/json; charset=utf-8" }
    if nama.hasSuffix(".png") { return "image/png" }
    if nama.hasSuffix(".svg") { return "image/svg+xml" }
    return "application/octet-stream"
}

private func nilaiHeader(_ permintaan: String, nama: String) -> String? {
    for baris in permintaan.split(separator: "\r\n") {
        if baris.lowercased().hasPrefix(nama.lowercased() + ":") {
            return baris.split(separator: ":", maxSplits: 1).last?.trimmingCharacters(in: .whitespaces)
        }
    }
    return nil
}

private func bungkusWebSocket(_ data: Data) -> Data {
    var kepala = Data([0x82])
    if data.count < 126 {
        kepala.append(UInt8(data.count))
    } else if data.count < 65536 {
        kepala.append(126)
        kepala.append(UInt8(data.count >> 8))
        kepala.append(UInt8(data.count & 0xFF))
    } else {
        kepala.append(127)
        kepala.append(contentsOf: [0, 0, 0, 0])
        kepala.append(UInt8((data.count >> 24) & 0xFF))
        kepala.append(UInt8((data.count >> 16) & 0xFF))
        kepala.append(UInt8((data.count >> 8) & 0xFF))
        kepala.append(UInt8(data.count & 0xFF))
    }
    kepala.append(data)
    return kepala
}
