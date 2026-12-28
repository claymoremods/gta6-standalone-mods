#!/bin/bash
# bench of the way out: builds it and plays its scenes in a pretend game. run.sh [talk [30|60|144]]
cd "$(dirname "$0")"; tasklist | grep -iE "^(maple|vodka|larp|launcher|game_scar)[^ ]*\.exe" | grep -v larp-menu-preview && { echo "her game is open: not now"; exit 9; }
mkdir -p build out; MSYS_NO_PATHCONV=1 nice -n 19 cmd /c ".\\build.bat test" > build/b.txt 2>&1; grep -i "error\|warning C\|Built\|stopped" build/b.txt; grep -q "^Built" build/b.txt || exit 1
/c/Users/clare/.venvs/gbaccess/Scripts/python.exe test/real.py || exit 1
cd build && nice -n 19 timeout 120 ./host.exe $1 $2
