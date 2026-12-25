// swift-tools-version:6.0
import PackageDescription

// Release manifest. Each release's tag points this at that release's archive and
// checksum (on a commit that sits on no branch), so depend on a version tag, not on
// a branch.
let package = Package(
    name: "Core-PicoDrive",
    platforms: [.iOS(.v17), .tvOS(.v17), .macOS(.v14), .macCatalyst(.v17), .visionOS(.v1), .watchOS(.v9)],
    products: [.library(name: "libpicodrive", targets: ["libpicodrive"])],
    targets: [
        .binaryTarget(
            name: "libpicodrive",
            url: "https://github.com/Provenance-Emu/Core-PicoDrive/releases/download/v0.1.3/libpicodrive.xcframework.zip",
            checksum: "d52fc8235a7270d337a4b677b151a328c0b3119148ea1826cfaa86012253e56c"
        )
    ]
)
