import CryptoKit
import Foundation

func kunciWebSocket(_ kunciKlien: String) -> String {
    let gabung = kunciKlien + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
    let hash = Insecure.SHA1.hash(data: Data(gabung.utf8))
    return Data(hash).base64EncodedString()
}
