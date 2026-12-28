#!/bin/bash
# install-haze.sh [--install|--undo] : CalmHaze.asi, a calmer heat haze (Clare, 2026-12-23: "i just need the fix"). One new file; no existing file touched, any order.
# Without a word: only look. Installing needs Clare's own yes. Game and launcher must be closed. For a rehearsal on a copy: VODKA_MODS.
set -e; R="/c/Users/clare/Desktop/Game Dev/larp-tinkering"; LIVE=/d/Games/vodka/mods; M="${VODKA_MODS:-$LIVE}"; N="$R/ready/calm-haze-0.1-20261223"; F=CalmHaze.asi
(cd "$N"; sha256sum -c --quiet sum.txt); [ -d "$M" ] || { echo "no mods folder at $M"; exit 1; }
closed() { [ "$M" = "$LIVE" ] || return 0; if tasklist | grep -qiE "^(maple|vodka|larp|launcher|game_scar)[^ ]*\.exe"; then echo "The game or its launcher is open. Nothing changed."; exit 1; fi; }
if [ ! -e "$M/$F" ]; then S=out; elif cmp -s "$N/$F" "$M/$F"; then S=in; else S=other; fi
echo "now: $S"; [ -n "$1" ] || exit 0
case "$1" in
 --install) [ $S != in ] || exit 0; [ $S = out ] || { echo "Another CalmHaze.asi is there. Nothing changed."; exit 1; }; closed; cp "$N/$F" "$M/$F"; cmp "$N/$F" "$M/$F"; echo "installed";;
 --undo) [ $S != out ] || { echo "nothing to undo"; exit 0; }; [ $S = in ] || { echo "Another CalmHaze.asi is there. Nothing changed."; exit 1; }; closed; rm "$M/$F"; echo "the calmer haze is out, everything as it was";;
 *) echo "--install or --undo"; exit 1;;
esac
