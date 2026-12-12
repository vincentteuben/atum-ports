#!/bin/sh
set -eu
cd "$(dirname "$0")"
node vendor/tools/make_flame_fixture.mjs flame.rgb565
exec xcodebuild -project ATUM.xcodeproj -target ATUM -configuration Debug -sdk iphoneos CODE_SIGNING_ALLOWED=NO "$@"
