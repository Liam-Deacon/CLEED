#!/bin/sh
# Installs the overlay port with vcpkg, builds test_package with it and compares the result. Also in Git Bash.
#    VCPKG_ROOT=<folder> packaging/vcpkg/check.sh <triplet> ...
set -eu
cd "$(dirname "$0")/../.."
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT
for triplet in "$@"; do
    # classic mode: with vcpkg.json in the current folder vcpkg would install the dependencies of CLEED instead
    (cd packaging && "$VCPKG_ROOT/vcpkg" install cleed --classic --overlay-ports=vcpkg --triplet "$triplet" \
        --host-triplet "$triplet")
    case "$triplet" in # vcpkg does not tell CMake which runtime of Visual Studio its libraries take
        *-windows-static) runtime=MultiThreaded ;;
        *) runtime=MultiThreadedDLL ;;
    esac
    cmake -S test_package -B "$build/$triplet" -DCMAKE_BUILD_TYPE=Release -DCMAKE_MSVC_RUNTIME_LIBRARY="$runtime" \
        -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DVCPKG_TARGET_TRIPLET="$triplet" -DVCPKG_MANIFEST_MODE=OFF \
        -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
    cmake --build "$build/$triplet" --config Release
    (
        cd examples/models/nicu
        PATH="$build/$triplet:$build/$triplet/Release:$PATH"
        compare nicu_11.smo2 nicu_11.fsm | grep -F "Rp = 0.0028, shift 0.0 eV, range 290 eV"
    )
    "$VCPKG_ROOT/installed/$triplet/tools/cleed/cleed_nsym" --version
done
