#!/bin/sh
set -eu
cd "$(dirname "$0")"
case "${1:-all}" in
    all) exec pio run -e cardputer-adv-spark -e cardputer-adv-flame -e cardputer-adv-burner ;;
    spark|flame|burner) exec pio run -e "cardputer-adv-$1" ;;
    *) echo "usage: sh build.sh [all|spark|flame|burner]" >&2; exit 2 ;;
esac
