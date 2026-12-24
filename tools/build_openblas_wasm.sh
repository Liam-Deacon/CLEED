#!/bin/sh
# Build OpenBLAS for WebAssembly:
#
#   tools/build_openblas_wasm.sh <folder>
#
# Then configure CLEED with
#
#   emcmake cmake -S . -B build -DWITH_BLAS=ON -DBLAS_LIBRARIES=$PWD/<folder>/lib/libopenblas.a
#
# Needs emcc (Emscripten), make, curl and a C compiler for this computer.
set -eu
[ $# -eq 1 ] || { sed -n '2,10s/^# \{0,1\}//p' "$0"; exit 1; }
VERSION=0.3.34
CHECKSUM=cd7e129868320cc2d033afa920e31202dfe0b8066a5b66661900ccc0f197dfed

mkdir -p "$1"
target=$(cd "$1" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
curl -fsSL --proto '=https' -o "$work/source.tar.gz" "https://github.com/OpenMathLib/OpenBLAS/archive/refs/tags/v$VERSION.tar.gz"
found=$( (sha256sum "$work/source.tar.gz" 2>/dev/null || shasum -a 256 "$work/source.tar.gz") | cut -d ' ' -f 1)
[ "$found" = "$CHECKSUM" ] || { echo "wrong checksum of the source code: $found" >&2; exit 1; }
tar -xzf "$work/source.tar.gz" -C "$work"

run_make() {
    make -C "$work/OpenBLAS-$VERSION" "$@" CC=emcc AR=emar RANLIB=emranlib HOSTCC="${HOSTCC:-cc}" \
        TARGET=WASM128_GENERIC NOFORTRAN=1 NO_LAPACK=1 NO_LAPACKE=1 NO_SHARED=1 \
        USE_THREAD=0 USE_OPENMP=0 MAKE_NB_JOBS=-1 PREFIX="$target" > "$work/log" 2>&1 ||
        { tail -n 30 "$work/log" >&2; exit 1; }
}
run_make -j "$(getconf _NPROCESSORS_ONLN)" libs
run_make install
ls -l "$target/lib/libopenblas.a"
