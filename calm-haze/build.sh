#!/bin/bash
# build.sh <F:/dev/... folder>: builds CalmHaze.asi there and plays it through the pretend game. <folder>/heathaze.bin = the game's file (`xw take data.rpf 261`).
set -e; cd "$(dirname "$0")"; O="$1"; mkdir -p "$O"; R='C:\Users\clare=C:\src'
rustc --edition=2021 --crate-type cdylib -C opt-level=3 -D warnings --crate-name calm_haze --remap-path-prefix "$R" calm_haze.rs -o "$O/CalmHaze.asi"
rustc --edition=2021 --crate-type cdylib -C opt-level=2 --crate-name vicehook test/vicehook.rs -o "$O/ViceHook.dll"; rustc --edition=2021 test/host.rs -o "$O/host.exe"
"$O/host.exe" "$O/ViceHook.dll" "$O/CalmHaze.asi" "$O/heathaze.bin"; if grep -aqiE "users.clare|poirier|gmail" "$O/CalmHaze.asi"; then echo "BAD: a name in the file"; exit 1; else echo "no name in the file"; fi
