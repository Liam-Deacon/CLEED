#!/bin/sh
# Tests an installation of CLEED, for example the unpacked archive of a release, after a copy to another place:
# all programs start, cleed_nsym and crfac give the numbers of the reference, and examples/library compiles with CMake
# and with pkg-config, with the shared and with the static library.
#    packaging/check.sh <folder> [<folder for the results of packaging/results.sh>]
# A .deb or .rpm package:         packaging/check.sh /usr       (without a copy)
# The Intel package on an Arm Mac: ARCH=x86_64 packaging/check.sh <folder>
# Needs cmake, a C and C++ compiler, python3 and pkg-config. On Windows in Git Bash, without pkg-config.
set -eu
if [ -n "${ARCH:-}" ]; then export CMAKE_OSX_ARCHITECTURES="$ARCH" CFLAGS="-arch $ARCH"; fi
source="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
python=python3
if ! python3 -c "" 2> /dev/null; then python=python; fi # Windows
version="$(sed 's/-.*//' "$source/VERSION")" # the programs do not write "-rc.1"
fail() { echo "$*" >&2; exit 1; }

if [ "$1" = /usr ]; then
    prefix=/usr data=/usr/share/cleed
else
    cp -R "$1" "$work/another place"
    prefix="$work/another place" data="$prefix"
fi
bin="$prefix/bin"
for file in "$data/licenses/LICENSE.txt" "$data/licenses/GPL-3.txt" "$data/phase/ORIGINS.txt" "$prefix/include/cleed_core.h"; do
    [ -s "$file" ] || fail "$file is missing"
done
if [ -f "$bin/cleed_nsym.exe" ]; then
    grep -q "GNU LESSER GENERAL PUBLIC LICENSE" "$data/licenses/MPIR.txt" || fail "the licence of MPIR is missing"
fi
if [ -f "$data/licenses/tiff.txt" ]; then # the libraries in the program mkiv
    grep -q "^tiff: .*libtiff.*@v[0-9]" "$data/licenses/SOURCES.txt" || fail "the source of libtiff is missing in SOURCES.txt"
    cat "$data/licenses/SOURCES.txt"
fi

for program in cleed_nsym cleed_sym cleed crfac csearch latt patt ftsmooth mkiv; do
    "$bin/$program" --version > "$work/version" 2>&1 || fail "$program does not start: $(cat "$work/version")"
    grep -q "$version" "$work/version" || fail "$program has another version: $(cat "$work/version")"
done
if [ "$(uname -s)" = Darwin ] && otool -L "$bin"/* 2> /dev/null | grep "/opt/\|/usr/local/"; then
    fail "a program needs a library of this computer"
fi
"$bin/debye" -D 343 -M 63.546 > "$work/debye"

# with the phase shifts and the example of the package
cp -R "$data/examples/models/nicu" "$work/nicu"
cd "$work/nicu"
CLEED_PHASE="$data/phase" "$bin/cleed_nsym" -i Ni111_Cu.inp -b Ni111_Cu.bul -o nicu.res > nicu.log 2>&1 || fail "$(cat nicu.log)"
"$python" "$source/tools/compare_results.py" "$source/tests/data/nicu.res" nicu.res
"$bin/crfac" -c Ni111_Cu.ctr -t nicu.res -r rp > rfactor
cat rfactor
grep -q "^0\.248147 " rfactor || fail "wrong R factor"
if [ -n "${2:-}" ]; then
    cd "$source"
    packaging/results.sh "$bin" "$2"
fi

cd "$work/nicu"
if command -v cygpath > /dev/null; then prefix="$(cygpath -m "$prefix")"; fi
cmake -S "$source/examples/library" -B "$work/example" -DCMAKE_PREFIX_PATH="$prefix" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/example" --config Release
PATH="$bin:$work/example/Release:$work/example:$PATH" # Windows looks there for the DLL
expected="Rp = 0.0028, shift 0.0 eV, range 290 eV"
for program in compare compare_static; do
    "$program" nicu_11.smo2 nicu_11.fsm | grep -F "$expected" || fail "$program: wrong result"
done

case "$(uname -s)" in MINGW* | MSYS*) exit 0 ;; esac
case "$prefix $(pkg-config --version)" in
"/usr "*) ;;
*" 0."*) mv "$prefix" "$work/moved" && prefix="$work/moved" ;; # the old pkg-config cannot read a blank, pkgconf can
esac
for lib in lib lib64; do
    if [ -d "$prefix/$lib/pkgconfig" ]; then PKG_CONFIG_PATH="$prefix/$lib/pkgconfig:${PKG_CONFIG_PATH:-}"; fi
done
export PKG_CONFIG_PATH
[ "$(pkg-config --modversion cleed_core)" = "$(sed 's/-/~/' "$source/VERSION")" ] || fail "cleed_core.pc has another version"
eval "cc ${CFLAGS:-} '$source/examples/library/compare.c' $(pkg-config --cflags --libs cleed_core) \
    -Wl,-rpath,'$prefix/lib' -o pc_shared"
./pc_shared nicu_11.smo2 nicu_11.fsm | grep -F "$expected"
if [ "$prefix" != /usr ]; then # without the shared library the linker takes the static one
    rm -f "$prefix"/lib*/libcleed_core.so* "$prefix"/lib*/libcleed_core*.dylib
    eval "cc ${CFLAGS:-} '$source/examples/library/compare.c' $(pkg-config --static --cflags --libs cleed_core) -o pc_static"
    ./pc_static nicu_11.smo2 nicu_11.fsm | grep -F "$expected"
fi
echo "programs, header, libraries, CMake package and pkg-config file work"
