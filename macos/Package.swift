// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "SnapDesk",
    platforms: [.macOS(.v13)],
    products: [
        .executable(name: "snapdesk", targets: ["SnapDesk"])
    ],
    targets: [
        .executableTarget(
            name: "SnapDesk",
            path: "Sources/SnapDesk"
        )
    ]
)
