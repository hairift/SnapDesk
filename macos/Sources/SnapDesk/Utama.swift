import Foundation

@main
struct SnapDeskUtama {
    static func main() {
        let pengaturan = PengaturanSnapDesk.muat()
        if CommandLine.arguments.contains("status") {
            print("Nama: SnapDesk")
            print("Versi: 0.1.6")
            print("Porto: \(pengaturan.porto)")
            print("URL: http://127.0.0.1:\(pengaturan.porto)")
            print("Kode: \(pengaturan.kodeAkses)")
            return
        }
        let peladen = PeladenSnapDesk(pengaturan: pengaturan)
        do {
            try peladen.mulai()
        } catch {
            fputs("Gagal membuka porto \(pengaturan.porto)\n", stderr)
            exit(1)
        }
        print("URL: http://127.0.0.1:\(pengaturan.porto)")
        print("Kode: \(pengaturan.kodeAkses)")
        print("Berikan izin Screen Recording dan Accessibility jika macOS meminta.")
        RunLoop.main.run()
    }
}
