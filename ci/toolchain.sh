#!/usr/bin/env bash
# Builds the exact machin compiler and fetches the exact toolkit machin-sign
# is tested with. The desktop pin must include the img() tree element and
# extern-link threading (both in master since b76a12b). Usage:
#   ci/toolchain.sh <dir>   (needs Go and git)
set -euo pipefail
MACHIN_REV=dfca17332f15d495073f77f4a1b61fc0aa21fd6d
DESKTOP_REV=b76a12b9f0ec08f849894e073b4252ae59d4f7cf
dir="$(mkdir -p "${1:?usage: ci/toolchain.sh <dir>}" && cd "$1" && pwd)"
fetch() { # repo rev target
    git init -q "$3"
    git -C "$3" fetch -q --depth 1 "https://github.com/javimosch/$1.git" "$2"
    git -C "$3" checkout -q FETCH_HEAD
}
fetch machin "$MACHIN_REV" "$dir/machin-src"
(cd "$dir/machin-src" && CGO_ENABLED=0 go build -o "$dir/machin" .)
fetch machin-desktop "$DESKTOP_REV" "$dir/machin-desktop"
echo "MACHIN=$dir/machin"
echo "MDK_DESKTOP=$dir/machin-desktop"
