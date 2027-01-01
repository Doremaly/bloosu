#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
app=build/Bloosu.app/Contents
mkdir -p "$app/MacOS" "$app/Resources"
cp tools/Info.plist "$app/Info.plist"
cp tools/Bloosu.icns "$app/Resources/Bloosu.icns"
cp host/tablets.txt "$app/Resources/tablets.txt"
blood build bloosu.main --lto thin -o "$app/MacOS/bloosu"
strip -x "$app/MacOS/bloosu"
codesign --force --sign - build/Bloosu.app
du -sh build/Bloosu.app
