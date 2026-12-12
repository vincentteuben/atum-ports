#!/bin/sh
set -eu
cd "$(dirname "$0")"
case "${1:-all}" in
    all|spark|flame|burner) exec make "${1:-all}" ;;
    *) echo "usage: sh build.sh [all|spark|flame|burner]" >&2; exit 2 ;;
esac
