# Earth After Humans (EarthAfterHumans.asi 0.1)

Clare, 2026-12-24: "could we go into game code and find a turn off everything mode?", "just... earth?", "that should also be a mod in my menu. earth after humans", "just an empty world".
My Mods > Earth After Humans > Empty World. Off at every start; Turn Everything Off ends it too.

State: built, bench 29 right, 0 wrong (`build.bat test`; the pretend game is Occupied's, F:\dev\soldier-scratch\wm30\test). In the test copy since 15:32. NOT seen in the game, not in her real game. No installer yet: it is EarthAfterHumans.asi in mods\ and one line in mods\ModMenu\my_mods.txt.

On: no people, traffic, parked cars, trains, boats, police; who is there is gone within a second or two, and the place travels with her. Stays: she, her car and the one she used last, animals (if the game still makes any: not known), everybody a script made (her partner, missions, other mods). Buildings, trees and things stay.
Off: the game fills the world by itself again.

## The game's switches (1.0.2.1; code read, first used here)
- every frame, 0.0: vehicle, random vehicle, parked vehicle, people, scenario people, ambient people (six density multipliers, tried in Occupied)
- 817D5675EEA93911 SET_RANDOM_TRAINS, B1C924780BB2BB92 SET_RANDOM_BOATS: one byte each, 0 off, 1 on. 7A0E80085CEDF5EC DELETE_ALL_TRAINS (not while she rides)
- 0F2D2B4ABDB00346 (4A8DEF0), in the name list "_SET_ALL_VEHICLE_GENERATORS_DISABLED_FOR_VOLUME": box, ON, a third cell the missions leave 0. The list's name misleads: 0 shuts the places, 1 opens the same box again. The box has to live until then. It looks at no more than 750 places at a time, so 600 m, moved with her
- E5062379AFDFDD05 _CREATE_VOLUME_BY_HASH: 7 cells: joaat("volBox") 9FDE1AC6, middle, turn, size (also volSphere, volCylinder). 124CCD5C6D5872F4 is it there, A3B9C5ACBC079810 delete
- found, not used: 1A24ECD6B3C636A5 / 391D6299CE2E948B scenario blocking for a box; 577DA37A39233D5C / 1ADD715E436F420B road population, which goes by the running script and is not ours to give back; B0584804833510A0 / 7191C011FD1040FD world layers: pieces the story swaps. No switch found that takes buildings away
- 0BAB99D665EFF0E3 GET_IS_ANIMAL, 3E120E8B03F73707 is this model a train, F4F4E615D069188D the vehicle she used last

still.inc is shared with Occupied (a copy lies in its source): change it here, copy it there. Both may be on at the same time.

## 2026-12-24, 0.2: people made by the game's scripts go too
- Clare on 0.1 [game]: "theres still like 2 people", and human sounds stay (a bicycle bell). She wants "the entire world off".
- 0.2: a person whose GET_ENTITY_SCRIPT is not our own script goes as well. Her partner, the menu's bodyguards, and everybody while a mission runs or a battle is on stay. The log names up to 40 of them. Bench 33 right, 0 wrong. In the test copy since 16:06, not seen in the game.
- Still to do: the city's sounds and its lights (maple fixes reads which switches the game has).

## 2026-12-24, 0.3: the city's far lights go out too
- 953D811632D7B1D0 (3C07380, read): one switch, 1 = far lights off; said again every five seconds, given back when it is turned off. Bench 35 right, 0 wrong. In the test copy since 16:30, not seen in the game.
- Near lights, windows, signs: only with a newer ViceHook (0.18: timecycleVarSet). Clare's decision, not asked yet.
- City sounds: no single switch found (maple fixes). Likely way: our own silent general_urban_ambience.awc and ambience.general.awc; they change only at a start, so the city would be quiet in normal play as well. Clare's decision.

## 2026-12-24, 0.4: the city's sounds go out while playing (replaces the last point of 0.3: no silent files needed)
- sounds.inc: every ambient zone is put out with the game's own command, a hundred a tick, new ones every ten seconds; all are given back when it is turned off, also after Insert (the list lies in named memory). Found and read by maple fixes (vodka-next/NOTES.md, "City sound"), call path read again here.
- Bench 44 right, 0 wrong. In the test copy since 16:45, not heard in the game. Look in the log for "sounds: N zones put out; M play now": M should fall to about 0.
- NOT KNOWN: whether birds, insects and the sea hang on the same zones and fall silent too. If so: tell nature's zones apart (their sounds come from ambience.insects.awc and the like).
- Not covered: engines of real cars, people talking, weather, music. Real cars and people are gone anyway.

## 2026-12-24, 0.5: nature stays
- nature.inc: 461 of the game's 11,372 zones stay on (rain, water, piers, gulls, insects; nothing known to be human). The 140 mixed ones (lines "B" in vodka-next/nature-zones.txt) go quiet: Clare wants every human sound gone. If it is too silent, add those first.
- Dogs and farm animals count as human there. Sorted by file names, part of it a guess; not heard in the game.

## 2026-12-24, 0.6: farm animals keep their sounds (Clare: "hmm keep dogs and farm animals they would still exist out there")
- 483 zones stay on now: chickens and pigs in 17 each, cows 3, a horse. nature-zones.txt and nature.inc here are the ones that count; made by F:/dev/soldier-scratch/research/farm.py.
- DOGS: only 2 zones. The other 572 zones with dogs also hold hedge trimmers or machines, always as rules of their own in the same zone, and the game's command knows only whole zones. Needs a gate per rule in Maple (asked).
- The animals themselves: those there are never taken away. NOT KNOWN whether new ones come while the crowd numbers are 0 (title+6DD5880, 5888, 588C, set by our three calls; 5884 has no command and may be the animals'). The log counts them every 30 s: "animals within 900 m".

## 2026-12-24, 0.7: dogs stay, and animals should keep coming
- Needs Maple 0.10 or newer: 932 single sounds of people and machines (quiet-sounds.txt, quiet.inc) are left out inside the zones, all zones stay on, so dogs, farm animals, birds and water stay. With an older Maple: whole zones, as in 0.6.
- Log: "sounds: N times one was left out, M let through". N stays 0: the numbers differ in memory, tell maple fixes. About 750 sounds have no known name; they stay on, so a wrong one may be heard.
- Animals: title+6DD5880 (SET_PED_DENSITY...) may count for them too, not settled by reading. After 90 s with fewer than 3 animals round her it is let go and only the people's own number (6DD5888) stays at 0; who comes all the same is taken away within half a second. Log: "animals within 900 m", "animals: only N".
- Bench 56 right, 0 wrong. In the test copy with Maple 0.10, not seen or heard in the game. Undo there: backups/before-maple-0.10 (Maple 0.9 and Earth 0.6).

## 0.8, 2026-12-24 17:42: the police patrol
- Clare, watching 0.7 in the test game: "a cop just drove by". Log: model 48FA43A3052A9F80 = s_m_x_kl_policedispatch_00 (Key Lento police dispatch), kind 8, script 00000008, and "ours" is 00000008 too: the game script our add-ons run in makes these patrols itself, so GET_ENTITY_SCRIPT cannot tell them from the menu's men.
- Now: police (that model, or group COP A49E591C) go whoever made them, and the car they sit in with them; one who appears within 40 m of her after the first 3 seconds stays (the menu's spawner). The log names each kind of person once instead of 40 times the same man.
- Bench 58 right, 0 wrong. In the test copy (backup testgame\backups\before-earth-0.8), not yet seen in the game.
- Seen with 0.7 in the game: road empty, 12 to 27 animals within 900 m over seven minutes (none let go was needed), 72 sounds left out in the first 20 s and none after. Whether it sounds right: only Clare can say.

## 0.9, 2026-12-26: nobody but our own (in the TEST COPY, desktop icon Empty World Test; not seen in the game)
- Clare: "remove every human from the game except the war participants", "add it to empty world mod and from there we can start from scratch ... control every single one".
- Every person goes who is not on our own list (`g_mine`, empty so far); her partner and her driver stay. The menu's bodyguards and spawned people now go too. During a mission or a battle of Occupied the old rule holds (scripts' people stay).
- A persistent character (`_GET_PERSCHAR_INDEX_FROM_PED_INDEX` C2AFEF69CD5E1C47) is put away with `_FORCE_DESPAWN_PERSCHAR` 093C2D7884DFB077 before the person is deleted: both calls only read in the code; the put-away path is not in the bench.
- `build\EarthAfterHumans.asi` = 0.9, `build\EarthAfterHumans-0.8.asi` and `earth-0.8.cpp` = before. Bench 58 right, 0 wrong: `set WORLD=...\earth\test` then `build.bat test` (copy of Occupied's pretend game plus one new call).
- Not covered: people more than 900 m away (they go as they come near), scenario blocking volumes (arguments not read), sounds of people as before.

## 0.10, 2026-12-26: one person at a time, then orders (in the TEST COPY, desktop icon Empty World Test; not seen in the game)
Clare: "add people into the matches and control every single one"; asked one at a time or a squad: "One at a time".
- Menu (same page, `people.inc`): Place a Person (where the middle of the screen meets the world; the war mod's canada_soldier with a C7A2, so that add-on must be in the game), Choose Who I Look At, Stay, Follow Me, Go Where I Look, Attack Who I Look At, Send Them All Away. Orders go to the chosen one: the last placed, or the one chosen. At most 20. No key bindings yet.
- Each is a mission person on her side, deaf to the game's own events, and on `g_mine`, so Empty World spares them. They stay when Empty World is turned off.
- Making and arming: `spawn.inc`, copied from Occupied. STAND (TASK_STAND_STILL) only read in the code; the rest has run in the war mod.
- `build\EarthAfterHumans.asi` = 0.10, `build\EarthAfterHumans-0.9.asi` and `earth-0.9.cpp` = before. Bench 69 right, 0 wrong.
- Not checked in the game: whether he holds still and obeys with the events off, the height he appears at, his heading, whether Go and Follow walk.
- Test copy: installed 2026-12-26; before: G:\soldier-testgame\backups\before-earth-010-20261226\EarthAfterHumans.asi (copy it back over mods\). The icon runs `Play Vodka.cmd` there; icon picture earth\empty-world.ico.
- **0.11, 2026-12-26 (in the test copy):** her first try of 0.10: the log had three people placed and armed, none to be seen. The game's async create leaves people invisible; now SET_ENTITY_VISIBLE after making (bench checks it, 70 right).
- **SEEN IN THE GAME 2026-12-26 14:35 (0.11, test copy; her recording 14-35-10):** placed person appears at ground height with a rifle, Follow Me and Go Where I Look walk him. Stay, Choose and Attack not tried. A parked car or two stayed with Empty World on (why not looked at).
