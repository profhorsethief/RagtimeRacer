# Ragtime Racer — The Missing Songbook (v1.0.0)

A native AArch64 SDL2/GLES downhill racing game for the Callback 8020,
adapted from the open-source TuxRacer-SDL2 project. Recover the pages
of a missing ragtime songbook across twelve fictional Whistler-inspired
mountain courses, with physical keypad controls, an offline Scott Joplin
soundtrack, and biographies of Tux and Scott.

## Install

Download the ARM64 RPM and its SHA256SUMS from the GitHub release.
Tested on Callback 8020 with Sailfish OS 5.3.0.22. Saves and settings
are retained outside the application package. The application-specific
Sailjail opt-out is retained from the tested SDL/Wayland launcher.

## Licensing and known issues

See LICENSING.md, COPYING, and the full notices in runtime/usr/share/doc/
harbour-ragtime-racer/. Occasional white terrain on Symphony Bowl is
a known issue. This is an unofficial adaptation, not affiliated with
the named resorts or the original game's creators.

## Verify and rebuild

Extract this archive in a new writable location on the development host.
From inside the Sailfish SDK chroot, run:

    cd /path/to/ragtime-racer-1.0.0-source
    sha256sum -c SOURCE-SHA256SUMS
    sb2 -t SailfishOS-5.1.0.11-aarch64 bash ./build-native.sh

The target must provide gcc, g++, make, cmake (3.16+), the AArch64
SDL2/SDL2_image/SDL2_mixer runtime libraries, and GLES/EGL development
linker interfaces. The script builds Tcl 8.5.19 against the SDK using
the original configuration flags, links against SDK-provided SDL
libraries and builds the engine. If the target does not provide SDL
locally, supply its authorized compatible runtime directory via
TR8020_SDL_LIB_DIR=/path/to/target-libraries in the build environment.
No such external libraries are copied into the source archive.
The expected output is build/native/cmake-engine/tuxracer8020.
A byte-identical ELF is not promised across toolchain/paths/build dates.

Then, in the same extracted source directory:

    bash ./assemble-payload.sh

This creates a new RPM topdir under build/package/rebuilt-v1.0.0,
using the rebuilt executable and included accepted runtime files.
Build with:

    sb2 -t SailfishOS-5.1.0.11-aarch64 rpmbuild -bb --target aarch64 \
        --define "_topdir $PWD/build/package/rebuilt-v1.0.0/rpmbuild" \
        "$PWD/build/package/rebuilt-v1.0.0/rpmbuild/SPECS/harbour-ragtime-racer.spec"

The source companion includes the exact engine source and pinned header
dependencies, Tcl source, packaged resource files, soundtrack inputs
and render helper, DejaVu TTF and atlas-generation helper. The existing
locally rendered soundtrack is packaged unchanged; no network fetch is
needed to rebuild the game. The historical soundtrack helper may fetch
its original Mutopia inputs if used; the provided local inputs are
already available and are not required for compilation.
The runtime Tcl library is the accepted copy from the hardware test.
The shell launcher stores saves and settings outside the RPM-owned tree.
