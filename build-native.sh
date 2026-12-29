#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
ROOT="$(pwd -P)"
test "$(uname -m)" = aarch64 || {
    echo "Run this inside the AArch64 Sailfish SDK target (sb2)." >&2
    exit 1
}
TCL="$ROOT/build/dependencies/tcl/official-source"
TCLBUILD="$ROOT/build/dependencies/tcl/official-build"
RUNTIME="$ROOT/build/dependencies/sdl-runtime"
mkdir -p "$TCLBUILD" "$RUNTIME" "$ROOT/build/native"
# Link to libraries supplied by the target, not bundled shared binaries.
for name in SDL2 SDL2_image SDL2_mixer; do
    dest="$RUNTIME/lib$name.so"
    found=""
    if [ -n "${TR8020_SDL_LIB_DIR:-}" ]; then
        test -d "$TR8020_SDL_LIB_DIR"
        dirs=("$TR8020_SDL_LIB_DIR")
    else
        dirs=(/usr/lib64 /lib64 /usr/lib /lib)
    fi
    for dir in "${dirs[@]}"; do
        for lib in "$dir/lib$name.so" "$dir/lib$name-2.0.so.0"; do
            if [ -f "$lib" ]; then found="$lib"; break 2; fi
        done
    done
    test -n "$found" || { echo "Target SDL library missing: $name" >&2; exit 1; }
    if [ -L "$dest" ]; then
        test "$(readlink "$dest")" = "$found"
    else
        test ! -e "$dest"
        ln -s "$found" "$dest"
    fi
done
(
    cd "$TCLBUILD"
    "$TCL/unix/configure" --prefix="$ROOT/build/dependencies/tcl/official-install" \
        --disable-shared --disable-load --enable-threads
    make -j"${JOBS:-4}"
    test -s libtcl8.5.a
)
cmake -S "$ROOT" -B "$ROOT/build/native/cmake-engine" \
    -DTR8020_BUILD_ENGINE=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS= -DCMAKE_C_FLAGS= -DCMAKE_EXE_LINKER_FLAGS=
cmake --build "$ROOT/build/native/cmake-engine" --target tuxracer8020 --parallel "${JOBS:-4}"
file "$ROOT/build/native/cmake-engine/tuxracer8020"
readelf -h "$ROOT/build/native/cmake-engine/tuxracer8020" | grep 'Machine:.*AArch64'
echo 'Independent SDK source build: PASS'
