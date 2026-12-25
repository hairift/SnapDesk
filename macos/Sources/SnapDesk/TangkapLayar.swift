import AppKit
import CoreGraphics
import Foundation

enum TangkapLayar {
    static func ukuranUtama() -> (Int, Int) {
        let layar = CGMainDisplayID()
        return (Int(CGDisplayPixelsWide(layar)), Int(CGDisplayPixelsHigh(layar)))
    }

    static func jpeg(kualitas: Int) -> (Data, Int, Int)? {
        guard let gambar = CGDisplayCreateImage(CGMainDisplayID()) else { return nil }
        let lebar = gambar.width
        let tinggi = gambar.height
        let bitmap = NSBitmapImageRep(cgImage: gambar)
        let properti: [NSBitmapImageRep.PropertyKey: Any] = [
            .compressionFactor: NSNumber(value: Double(max(30, min(95, kualitas))) / 100.0)
        ]
        guard let data = bitmap.representation(using: .jpeg, properties: properti) else { return nil }
        return (data, lebar, tinggi)
    }
}
