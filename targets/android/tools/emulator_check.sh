#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
app=org.atum.ports.android
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell pm clear "$app"
run() {
    local stage="$1" expected="$2"
    adb shell am force-stop "$app"
    adb logcat -c
    adb shell am start -n "$app/.MainActivity" --es stage "$stage"
    for _ in $(seq 1 90); do
        logs="$(adb logcat -d -s ATUM_ACCEPTANCE:I '*:S')"
        if grep -F 'FAIL' <<< "$logs"; then exit 1; fi
        if grep -F "$expected" <<< "$logs"; then
            printf '%s\n' "$logs"
            return 0
        fi
        sleep 1
    done
    adb logcat -d -t 200
    return 1
}
run spark 'SPARK PASS'
run flame 'VISUAL PASS'
run install 'BURNER INSTALL PASS'
run stored 'BURNER STORED PASS'
# Same exact framebuffer oracle as upstream desktop, including process restart.
run show-install 'SPECTACLE INSTALL PASS | 10 chapters | 30 frames'
run show-stored 'SPECTACLE STORED PASS | 10 chapters | 30 frames'
