#!/bin/sh
set -eu
cd "$(dirname "$0")"
case "${1:-host}" in
    host|aarch64) exec make "${1:-host}" ;;
    switch2)
        : "${DEVKITPRO:?Set DEVKITPRO to the authorized libounce devkit installation}"
        test -f "$DEVKITPRO/libounce/cmake/Switch2.cmake"
        cmake -S . -B build/switch2 -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/libounce/cmake/Switch2.cmake"
        exec cmake --build build/switch2
        ;;
    *) echo "usage: sh build.sh [host|aarch64|switch2]" >&2; exit 2 ;;
esac
