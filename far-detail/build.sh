#!/bin/bash
# build.sh <F:/dev/... folder>: builds FarDetail.asi there and plays it through the pretend game. <folder>/../table.txt = both columns, read out of the game's code by pop-in/tool/table.py.
set -e; cd "$(dirname "$0")"; O="$1"; mkdir -p "$O"; R='C:\Users\clare=C:\src'
rustc --edition=2021 --crate-type cdylib -C opt-level=3 -C strip=symbols -D warnings --crate-name far_detail --remap-path-prefix "$R" far_detail.rs -o "$O/FarDetail.asi" & A=$!
rustc --edition=2021 --crate-type cdylib -C opt-level=2 --crate-name vicehook test/vicehook.rs -o "$O/ViceHook.dll" & B=$!; rustc --edition=2021 test/host.rs -o "$O/host.exe" & C=$!; wait $A; wait $B; wait $C
"$O/host.exe" "$O/ViceHook.dll" "$O/FarDetail.asi" "$O/../table.txt"; if grep -aqiE "users.clare|poirier|gmail" "$O/FarDetail.asi"; then echo "BAD: a name in the file"; exit 1; else echo "no name in the file"; fi
