# Things popping in, low detail (2026-12-23)
From Clare's list of Rockstar's patch lines (LOD pops, low-detail cars, cars appearing or vanishing, lights, grass and water popping in). She has not named a sighting; the topic was picked for her.
Marks: **[file]** read in the game's or Vodka's code or files · **[log]** measured in her play logs · **[test]** run outside the game · **[guess]** neither. Nothing here was seen in the game.

## Answer
**Mostly the game, on purpose: Vodka tells it "I am a Series S", and on a Series S the game itself cuts detail distances.** Sure of the cuts [file]; that they are what she sees is likely, not shown. Vodka adds one small cut of its own.
1. **A table of detail distances with a column per console** (game+5EFEEE0, picked by "device type is 6"). Series S against the bigger consoles: batches of one thing 0.5 / 0.8 (entity type 13; plants and rocks by GTA V's numbering, a [guess]); objects of class 4: 0.3 0.6 0.4 0.4 0.4 0.8 / 0.5 0.8 0.8 0.8 0.8 0.9; class 5: 0.7 0.5 0.4 0.4 0.7 / 0.8 0.6 0.5 0.85 0.8. No menu option reaches it. [file]
2. **Rockstar's own presets** (data/settings/presets in data.rpf, plain names: `pop-in\tool\presets.txt`). Series S / Series X: full-detail cars 0 / 2 (the code makes 0 into 1 on a Series S), grass 0.8 / not given (1), trees, stand-ins, terrain, texture streaming Low / Medium, car textures Medium / Ultra. Object distance is 1 on all. [file]
3. Texture streaming "Low" makes textures sharpen at HALF the distance of Medium (game+21F9650, squared distance times 4). [file]
4. All car detail distances times 0.8 on a Series S (game+1A66010). [file]
5. **Vodka** trims the game's texture budgets by about 10% (1029 to 930 MB) on cards under 10 GiB. Hers reports 10,051 MB and misses the line by 189 MB. [file, log]

**Not the cause:** memory. In 55 runs the card used 4.7 to 6.8 GB of about 9.1; Vodka thinned textures in one run only (12-22 17:40, when something else filled the card). Live textures pile up at 750 to 1,050 MB and hardly go past it: fits a full budget, not proven. [log]

**Cars made and taken away:** in view they are made 250 to 350 m out, behind her 65 to 150 m, the same on every console (data/gameconfig, game+5BB1260 and BD1CC0), growing up to 6 times with a scale. Not changed: a wider ring spreads the same number of cars thinner and costs processor time. Cars VANISHING in front of her: no cause found. Lights and water popping in: no cause found, nothing done.

## The package, 0.1: INSTALLED 2026-12-23 18:55 (Clare: "Yes, install it"), not seen in the game yet
`python pop-in/pop-in.py` looks, `--install`, `--undo`; a part's name behind it does only that part. Copies saves and both files first. Never overwrites a value she chose herself.
| Part | From > to | Where | Works | Cost (all estimated, none measured) |
|---|---|---|---|---|
| far_detail | table 1, half way to Series X | FarDetail.asi; `strength` 0 to 100 in mods\FarDetail.ini, read every 5 s | at once | more plants and objects drawn: the batches 1.3 times as far, 1.7 times the area |
| texture_streaming_quality | low > medium | F10 | at once | more texture loading; stays inside the game's own budget |
| tree_quality | low > medium | F10 | at once | some graphics card time |
| grass_lod | 0.8 > 1 | F10 | at once | up to 1.6 times the grass area. The place in the game that reads it was not found |
| vehicle_lod_bias | 0 > 0.5 | F10 | at once | cars keep their better model 1.5 times as far (0.8 > 1.2; Series X 1.0; Vodka offers no step between) |
| vehicle_hd_count | 0 (acts as 1) > 2 | F10 | next start (the game reads it once) | one more full car |
| budget | 930 > 1029 MB textures | launch.ps1, `--stream-budget 3977` | next start | up to about 135 MB |
- FarDetail steps back by itself when the game's streaming memory is over 93% full (highest seen so far 88%), moves slowly (10 s all the way, no jumps), and writes one line a minute into ViceHook.log ("[FarDetail] now 50% ... stepped back N times").
- Left out: car textures "Ultra" (would eat the same texture budget), Series X mode as a whole (bigger memory pools, not for 10 GB), object distance (same on all consoles).
- No shader cache is thrown away: neither the settings nor the launch option are in its key [file].

**Tested [test]:** Vodka's own settings code on the packaged settings.ini: exactly five numbers change, at the places the game reads. Its budget code: 930.4 today (as in her log), 1029 with the option. Its command line reader on the new launch line. FarDetail in a pretend game: 23 checks. Install and undo on copies: 15 checks, out byte for byte.
**Only the live game can show:** whether she sees less popping, the frame rate in busy places (she runs 30 with 2x), and whether more loading brings hitches.
**If it gets slower:** F10 trees and grass back to default first, then strength 0. All out: `python pop-in/pop-in.py --undo`, game and launcher closed.

## After the next run read
`grep FarDetail /d/Games/vodka/mods/ViceHook.log`; in the play log "card memory summary" (card_mb, pool_mb, refused, level), "fps", "hitch", and "category budgets" (should be missing or say unchanged).

## For the next one (shadows, ghosting)
- Series S presets for shadows are Low where Series X has High or Medium (local, sun, alpha, grass, hair): `tool\presets.txt`. Compare before calling a shadow fault Vodka's.
- game+75140 answers "is this a Series S?"; 70 places in the game ask it. game+22434A0 hands every F10 value to the game. Overall detail scale A15E200; live tables A15E100 and A15E180.
- crash-guards' installer expects launch.ps1 as it was: with `budget` in it refuses (safely). Whoever builds the next Vodka: start from the launch.ps1 that is installed then.
- Tools: `tool\q.py` (many look-ups in the game's code at once, 1 to 2 s; keeps its index in F:\dev\pop-in-scratch), `tool\table.py` (both columns), `tool\rbf.py` + `cmp.py` (the presets as text). Source and test of the add-on: `addon\`.
