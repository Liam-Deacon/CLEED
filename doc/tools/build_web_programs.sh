#!/bin/sh
# Compile the programs for the page doc/try_it.rst into doc/web_programs (needs Emscripten, like
# doc/webassembly.rst). Without this folder the page has a fixed picture instead of the calculation.
set -eu
root=$(cd "$(dirname "$0")/../.." && pwd)
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
emcmake cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DWASM_FOR_WEB=ON -DWITH_QT=OFF \
    -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF -DBUILD_TESTING=OFF
cmake --build "$build" --parallel "${JOBS:-4}" --target cleed_nsym crfac
mkdir -p "$root/doc/web_programs"
cp "$build"/src/leed_nsym/cleed_nsym.js "$build"/src/leed_nsym/cleed_nsym.wasm \
    "$build"/src/rfac/crfac.js "$build"/src/rfac/crfac.wasm "$root/doc/web_programs/"
