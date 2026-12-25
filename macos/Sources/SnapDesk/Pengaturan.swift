import Foundation

struct PengaturanSnapDesk {
    var porto: Int = 7455
    var kodeAkses: String
    var tokenSesi: String
    var kualitasJpeg: Int = 72
    var fpsTarget: Int = 20
    var folderData: URL

    static func muat() -> PengaturanSnapDesk {
        let folder = FileManager.default.homeDirectoryForCurrentUser
            .appendingPathComponent(".snapdesk", isDirectory: true)
        try? FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        let berkas = folder.appendingPathComponent("pengaturan.txt")
        var porto = 7455
        var kode = buatKode()
        var token = buatToken()
        var kualitas = 72
        var fps = 20
        if let isi = try? String(contentsOf: berkas, encoding: .utf8) {
            for baris in isi.split(separator: "\n") {
                let bagian = baris.split(separator: "=", maxSplits: 1).map(String.init)
                guard bagian.count == 2 else { continue }
                switch bagian[0] {
                case "porto": porto = Int(bagian[1]) ?? 7455
                case "kode": kode = bagian[1]
                case "token": token = bagian[1]
                case "kualitas": kualitas = Int(bagian[1]) ?? 72
                case "fps": fps = Int(bagian[1]) ?? 20
                default: break
                }
            }
        }
        let hasil = PengaturanSnapDesk(
            porto: porto,
            kodeAkses: kode,
            tokenSesi: token,
            kualitasJpeg: kualitas,
            fpsTarget: fps,
            folderData: folder
        )
        hasil.simpan()
        return hasil
    }

    func simpan() {
        let isi = """
        porto=\(porto)
        kode=\(kodeAkses)
        token=\(tokenSesi)
        kualitas=\(kualitasJpeg)
        fps=\(fpsTarget)
        """
        try? isi.write(to: folderData.appendingPathComponent("pengaturan.txt"), atomically: true, encoding: .utf8)
    }
}

func buatKode() -> String {
    let abjad = Array("23456789ABCDEFGHJKLMNPQRSTUVWXYZ")
    return String((0..<8).map { _ in abjad.randomElement()! })
}

func buatToken() -> String {
    (0..<32).map { _ in String(format: "%02x", UInt8.random(in: 0...255)) }.joined()
}
