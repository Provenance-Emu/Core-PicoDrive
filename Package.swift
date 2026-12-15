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
            url: "https://github.com/Provenance-Emu/Core-PicoDrive/releases/download/v0.1.1/libpicodrive.xcframework.zip",
            checksum: "5ae3fa9494eaf4aa63ee6ddfc3cb9fd793215c8fd8acd6eddd2636b5aa2820ba"
        )
    ]
)
