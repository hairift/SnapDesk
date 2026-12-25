import ApplicationServices
import Foundation

enum MasukanJauh {
    static func gerak(nx: Double, ny: Double) {
        let (lebar, tinggi) = TangkapLayar.ukuranUtama()
        let titik = CGPoint(x: nx * Double(lebar - 1), y: ny * Double(tinggi - 1))
        let peristiwa = CGEvent(mouseEventSource: nil, mouseType: .mouseMoved, mouseCursorPosition: titik, mouseButton: .left)
        peristiwa?.post(tap: .cghidEventTap)
    }

    static func tombol(jenis: Int, turun: Bool) {
        let (lebar, tinggi) = TangkapLayar.ukuranUtama()
        let titik = CGPoint(x: Double(lebar) / 2, y: Double(tinggi) / 2)
        let tipe: CGEventType
        let tombol: CGMouseButton
        if jenis == 2 {
            tipe = turun ? .rightMouseDown : .rightMouseUp
            tombol = .right
        } else {
            tipe = turun ? .leftMouseDown : .leftMouseUp
            tombol = .left
        }
        let peristiwa = CGEvent(mouseEventSource: nil, mouseType: tipe, mouseCursorPosition: titik, mouseButton: tombol)
        peristiwa?.post(tap: .cghidEventTap)
    }

    static func roda(dy: Int) {
        let peristiwa = CGEvent(scrollWheelEvent2Source: nil, units: .pixel, wheelCount: 1, wheel1: Int32(dy), wheel2: 0, wheel3: 0)
        peristiwa?.post(tap: .cghidEventTap)
    }
}
