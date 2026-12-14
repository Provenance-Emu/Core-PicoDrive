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
            url: "https://github.com/Provenance-Emu/Core-PicoDrive/releases/download/v0.1.0/libpicodrive.xcframework.zip",
            checksum: "0e0e7db05671b82a1e66c1c1f0050ccab4921542e752f2d669dfbef18fbb310f"
        )
    ]
)
