#!/bin/sh
set -eu
cd "$(dirname "$0")"
app=build/bloosu-windows-x64
mkdir -p "$app"
blood build bloosu.main -o "$app/bloosu.exe"
cp build/sdl/lib/x64/SDL3.dll "$app/"
runtime=$(ls -d "/c/Program Files/Microsoft Visual Studio/2022/"*/VC/Redist/MSVC/14.*/x64/Microsoft.VC143.CRT | tail -1)
cp "$runtime/vcruntime140.dll" "$app/"
ls -la "$app"
