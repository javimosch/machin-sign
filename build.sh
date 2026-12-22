#!/usr/bin/env bash
# build.sh [out] — needs machin + a machin-desktop checkout (see ci/toolchain).
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-$PWD/build/machin-sign}"
mkdir -p build "$(dirname "$out")"
# the freetype/sha shim, then the generated extern block with its absolute path
gcc -O2 -fPIC -c app/ftshim.c -o build/ftshim.o $(pkg-config --cflags freetype2)
ar rcs build/libftshim.a build/ftshim.o
sed "s|__LIBDIR__|$PWD/build|" app/ffi.src.tmpl > app/zzffi.src
MACHIN="${MACHIN:-machin}" "${MDK_DESKTOP:-$HOME/ai/machin-desktop}/mdk" build app -o "$out"
echo "built: $(ls -la "$out" | awk '{print $5, $9}')"
