#!/bin/bash
# install-nohud.sh [--install|--undo] : F4 (or My Mods > No HUD in the mod menu) hides the game's whole interface (Clare 2026-12-23: "Yes, build it"). Without a word: only look.
# Changes: vodka.exe and vodka.pdb (branch no-hud on a74b82e, the one that is in: may leave the interface's picture out); new: mods\NoHud.asi. Nothing else, no game file.
# Her saves are copied first. Game and launcher must be closed. For a rehearsal: VODKA_HOME, NOHUD_READY.
set -e; H="$(cd "$(dirname "$0")" && pwd)"; N="${NOHUD_READY:-$H/../ready/no-hud-0.1}"; D="${VODKA_HOME:-/d/Games/vodka}"; B="$D/backups/before-no-hud-0.1"; WAS=011b4c9ae31e5353; A="$D/mods/NoHud.asi"
sum() { sha256sum "$1" 2>/dev/null | cut -c1-16; }
closed() { if tasklist | grep -qiE "^(maple|vodka|larp|launcher|game_scar)[^ ]*\.exe"; then echo "The game or its launcher is open. Nothing changed."; exit 1; fi; }
(cd "$N" && sha256sum -c new.sha256 > /dev/null 2>&1) || { echo "The package is not whole. Nothing changed."; exit 1; }
now=$(sum "$D/vodka.exe"); new=$(sum "$N/vodka.exe"); in=no; [ "$now" = "$new" ] && cmp -s "$N/NoHud.asi" "$A" && in=yes
case $in$now in yes*) echo "now: No HUD is in";; no$WAS) echo "now: the Vodka it was built on is in, add-on $([ -e "$A" ] && echo there || echo not there)";; *) echo "now: another Vodka or add-on is in ($now)";; esac; [ -n "$1" ] || exit 0; closed
case "$1" in
 --install) [ "$now" = $WAS ] && [ ! -e "$A" ] || { echo "Not the Vodka this was built on, or it is in already. Nothing changed."; exit 1; }; [ ! -e "$B" ] || { echo "$B is there already. Nothing changed."; exit 1; }; [ -d "$D/data/7952987A/saves" ] || { echo "Her saves are not where I know them. Nothing changed."; exit 1; }
  mkdir -p "$B.part"; cp -rp "$D/data/7952987A/saves" "$B.part/saves"; diff -rq "$D/data/7952987A/saves" "$B.part/saves" > /dev/null; for f in vodka.exe vodka.pdb; do cp -p "$D/$f" "$B.part/$f"; cmp "$D/$f" "$B.part/$f"; done; mv "$B.part" "$B"; closed
  for f in vodka.exe vodka.pdb; do cp "$N/$f" "$D/$f"; cmp "$N/$f" "$D/$f"; done; cp "$N/NoHud.asi" "$A"; cmp "$N/NoHud.asi" "$A"; echo "installed: Vodka and the add-on, with $(find "$B/saves" -type f | wc -l) saves copied; before: $B";;
 --undo) [ $in = yes ] || { echo "Not exactly what I put in. Nothing changed."; exit 1; }; [ "$(sum "$B/vodka.exe")" = $WAS ] && [ -e "$B/vodka.pdb" ] || { echo "The backup is gone or not whole. Nothing changed."; exit 1; }
  for f in vodka.exe vodka.pdb; do cp -p "$B/$f" "$D/$f"; cmp "$B/$f" "$D/$f"; done; rm "$A"; mv "$B" "$B.undone-$(date +%Y%m%d-%H%M%S)"; echo "out again: Vodka as before, the add-on gone";;
 *) echo "--install or --undo"; exit 1;;
esac
