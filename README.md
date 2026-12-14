# Core-PicoDrive

Static [PicoDrive](https://github.com/irixxxx/picodrive) engine for Apple
platforms, built for [Provenance](https://provenance-emu.com), the
multi-system emulator for iPhone, iPad and Apple TV
([App Store](https://apps.apple.com/us/app/provenance-app/id1596862805),
[source](https://github.com/Provenance-Emu/Provenance)). It plays Sega Mega
Drive / Genesis, Sega CD / Mega CD, 32X, Master System, Game Gear, SG-1000 and
Sega Pico games.

Provenance's Swift and Objective-C wrappers live in the Provenance repository.
This repository builds only the emulator engine.

## Use

Add `https://github.com/Provenance-Emu/Core-PicoDrive.git` at an exact version
and depend on the `libpicodrive` product, then `@import libpicodrive;` or
`#include <libpicodrive/libretro.h>`. The engine is driven through its libretro
API (`retro_*`). Its internal state (`Pico`, `PicoMem`, `PicoIn`, `Pico_mcd`)
is in `libpicodrive/pico/pico_int.h`, which defines `EMU_F68K` and `_USE_CZ80`
so its layout matches the build. Link `z`; the module map does this for you.

| Platform | Minimum OS | Architectures |
| --- | --- | --- |
| iOS | 17 | arm64 device, arm64 and x86_64 simulator |
| tvOS | 17 | arm64 device, arm64 and x86_64 simulator |
| macOS | 14 | arm64 and x86_64 |
| Mac Catalyst | 17 | arm64 and x86_64 |
| visionOS | 1 | arm64 device and simulator |
| watchOS | 9 | arm64_32 device, arm64 and x86_64 simulator |

## Layout

- `picodrive/`: submodule, Provenance's fork of PicoDrive
  ([picodrive](https://github.com/Provenance-Emu/picodrive), branch
  `Provenance-master`), pinned in `engine.json`, with its own submodules
  emu2413 and libpicofe.
- `engine.json`: source allowlist, compiler flags, exported headers.
- `smoke/main.c`: test program. It boots a generated Mega Drive program through
  the libretro API, checks the picture and sound, checks that `pico_int.h`
  matches the engine, and checks that a loaded save state replays the same
  frames.

## Build and release

The build and release tooling is shared by every `Core-*` repository and lives
in [Provenance-Emu/.github](https://github.com/Provenance-Emu/.github/tree/main/scripts/core),
at the commit pinned in `.github/workflows/package.yml`.

1. Update the submodule and `engine.json` together.
2. Merge to `master`. **Package XCFramework** builds every slice, links the
   test program for every architecture, runs it on macOS and again as a SwiftPM
   consumer, then releases that exact ZIP as the next patch version.

A merge that changes only CI, docs or `smoke/` releases nothing. For a minor or
major version, run **Package XCFramework** by hand on `master` with the tag
(`vMAJOR.MINOR.PATCH`); later merges count up from it. The first release,
v0.1.0, needs this once.

The release commit points `Package.swift` at the new archive and carries the
tag. It sits on no branch, so `Package.swift` on `master` keeps naming an older
release; depend on a version tag, not on the branch.

## License

PicoDrive is distributed under its own license, in `picodrive/COPYING`, which
forbids selling it or using it in a commercial product. emu2413 is MIT-licensed
(`picodrive/pico/sound/emu2413/LICENSE`). Both files ship inside the
XCFramework.
