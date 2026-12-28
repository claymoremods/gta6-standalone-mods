#!/bin/bash
# bench of Far Shots: builds it and plays its scenes in a pretend game. run.sh [talk]
cd "$(dirname "$0")"; tasklist | grep -iE "^(maple|vodka|larp|launcher)[^ ]*\.exe" && { echo "her game is open: not now"; exit 9; }
# first the whole bench on a build with the old menu page (its switches are the bench's handles), then the quiet one she gets, on the same code; that one stays in build\
export CL=/DWITH_PAGE; mkdir -p build; MSYS_NO_PATHCONV=1 nice -n 19 cmd /c ".\\build.bat test" > build/b.txt 2>&1; grep -i "error\|warning C\|Built\|stopped" build/b.txt; grep -q "^Built" build/b.txt || exit 1
(cd build && nice -n 19 timeout 60 ./host.exe $1) || exit 1
unset CL; mkdir -p build; MSYS_NO_PATHCONV=1 nice -n 19 cmd /c ".\\build.bat test" > build/b.txt 2>&1; grep -i "error\|warning C\|Built\|stopped" build/b.txt; grep -q "^Built" build/b.txt || exit 1
cd build && nice -n 19 timeout 60 ./host.exe quiet
