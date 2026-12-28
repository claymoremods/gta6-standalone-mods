# Shots from a long distance that do nothing (FarShots.asi)
Clare, 2026-12-23: "i still want them to fix things if they can you know?" Rockstar's line (930.087.001, Nov 30): attacks did no damage from a long distance. Picked from her list, nobody saw it happen here.
Marks: **[file]** read in the exe or her weapon files · **[ran]** the game's own code run here, outside the game · **[guess]**. Nothing here has been seen in the game.

**0.1: INSTALLED 2026-12-23 19:05 (Clare: "Install it"), not seen in the game yet, backup before-far-shots-0.1-20261223-190517 (15 save files).** `python far-shots\install-far-shots.py [--install|--undo]`, package `ready\far-shots-0.1-20261223`. One new file, in and out by itself at any time, game and launcher closed.

## What happens to a far shot
1. **Every bullet ends at its gun's range. Meant so.** Pistols, SMGs, rifles, C7A2, E-11: 250 m. Shotguns 80. Snipers 2000. The ships' shared laser 2000. Before that it only gets weaker in steps, never to nothing (snipers never below 0.7). **[file]**
2. **Simple people cannot be hurt. This is the fault, together with 3.** People on the street are born in a simple state (3) and made real (5) when there is a reason. In states 2, 3, 4 the game forbids the part that takes damage (component 15h; vehicles: states 7, 8). A hit is thrown away without a word (1AC9120). It does not ask who fired. **[file]**
3. **When he is made real** (4F924C0) **[ran]**: seen, and nearer than 250 m x zoom of the view (300 with few people about; 150 in a car above 15 m/s; 73 for a small animal, x zoom). Not seen: 40 m. With a SCOPED gun in hand the game also asks about everybody within 4 degrees of the view, farther off, whether he can be seen. The graphics card says yes, and the answer is dropped (4F92773: "not in range" is looked at first). So with a sniper and little or no zoom, people past 250 to 300 m take nothing. At zoom 4 the limit is 1000 m, at 8 2000 m: that is why it does not always happen.

How sure: that the code does this, sure (it was run). That it is what Rockstar repaired: likely, not shown. Whether people stand that far out in the first place, and whether bullets touch simple ones: only the game can show.

## The cure
One jump (4 bytes at 4F925F9) goes through a few lines of ours: seen + out of range = counts as seen. The game does the rest its own way, with its own limits (8 a frame, how many people at once). No range, damage or gun is changed; without a scope nothing changes. Bytes and version compared first, put back at the end. Menu page "Far Shots": switch, state, how many.

## Checked
- `addon\run.sh` (4 s): 45 right, 0 wrong. The bench reads the decision code out of her exe and runs it. 720 mixed cases: 22 change, all seen through a scope. In and out 3000 times under six running threads. Switch off = as the game came.
- `addon\test\break.py`: 11 faults, all found. `addon\test\rehearse.py <folder>`: install and undo on a copy, 0 wrong.
- Played by us in the bench: where people stand, what the graphics card answers, zoom, the last step to state 5.

## Look for in ViceHook.log ("local.far-shots")
"a person 412 m away, seen through a scope: made real, can be hurt now (state 5 after 1 s)", or "still simple". Try: sniper, lowest zoom, somebody 300 m or more away; then the same with the switch off.

## Not cured, on purpose or not known
- Shots from a ship or car: no scope in hand, so people past 250 to 300 m stay simple.
- The game holds 100 bullets at once; the next ones vanish (12C9A00). An E-11 bolt lives 1 s, so a big trooper battle could fill it. Never measured. **[guess]** that it matters.
- The soldiers and troopers of the add-ons are probably always real. **[guess]**

## Addresses
State ped+C0 (now), +C2 (wanted). Table: manager [AB56E30]+40, filled by 5ADB160 (people), 5ADAF20 (vehicles), 5ADB2A0 (objects). 117BB0 makes him real; request 13C72A0. Record of a simple person (38h bytes): +14 size, +18 distance squared, +1E in the picture (1 yes, 4 no), +25 in range, +28 question to the graphics card, +2A held back (FF no). Numbers: F8A60, [926ABD0]. Scope in hand 926ABB2, crowd level 926ABB0. Zoom A15E128. Bullets: life 12C9A60, flight 1207160, falloff 100E590. Tools and dumps: `F:\dev\far-shots-scratch` (`tool\states.py` prints the table of states).

- 0.2 (2026-12-23): no menu page any more (Clare: "it just makes so much clutter for me in my mod menu"); what it did is in `ViceHook.log`. Same code; the bench runs a build with the page (`/DWITH_PAGE`, its switches are the handles) and then the quiet one. In and out: `python game-fixes\quiet-fixes.py`, undo that BEFORE `install-far-shots.py --undo`.
- First time in the real game (her log, 2026-12-23 23:04:02): "a person 100 m away, seen through a scope: still simple (state 3 after 1 s)". Read 12-23 night, no fault shown. The cure only lets somebody through who is OUT of the game's range; at 100 m that fits a small animal (73 m x zoom), not a person (250 m x zoom) **[guess]**. She had got on Kaneda's bike 8 s before, so the look was likely a passing one, and whoever leaves the view is not made real **[guess]**. What it does show: the jump runs in the real game. Still to see: a scoped gun held on somebody 300 m or more away for over a second.
