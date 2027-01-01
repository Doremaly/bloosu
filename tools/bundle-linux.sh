#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
app=build/bloosu-linux-x64
mkdir -p "$app"
blood build bloosu.main -o "$app/bloosu"
strip "$app/bloosu"
cp host/tablets.txt "$app/"
du -sh "$app"
