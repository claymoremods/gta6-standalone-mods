# Warped across the map, loss of control, black screens, stuck inside (2026-12-23 evening)
Clare's list, lines of Rockstar's Title Update 930.087.001 (30 November and 8 December 2026). Her build 1.0.2.1 is older. The game was never run, nothing in it was changed.
**Way Out 0.1: INSTALLED 2026-12-23 20:34 (Clare: "Yes, install it"), not seen in the game yet** (section 4). Backup `D:\Games\vodka\backups\before-way-out-0.1-20261223-203433` (15 saves). Next: read her log.
Marks: **[log]** her own logs · **[file]** read in the game's scripts or code · **[guess]**.

## Short answer
- No real example in her logs [log]. Rockstar's own causes were not found; no single fault to mend was found.
- The game is sturdier here than the lines sound: a script that ends loses its black screen by itself, and the game's teleport ends after 20 s whatever happens [file].
- Three weak spots are real in the code [file]; that they are behind Rockstar's lines is a [guess].
- So the cure is a rescue, not a repair.

## 1. Her logs
- Looked at: `mods\ViceHook.log`, `played\20261223-1647`, the three `run-logs\play-*` folders with a ViceHook.log, and all `logs\play-2026122*.log` by search words. ViceHook.log is overwritten at each start, so most evenings are gone.
- The only jumps in them are the menu's teleports, each logged with its place. "The view jumped round" (the Force) is the camera. No black screen, nothing stuck. The logs do not record a black screen or a warp of the game's own, so "nothing found" is weak evidence.
- Ours, to be ruled out first when it happens: menu teleport, model changer, Freeze Player, noclip (it freezes and places every frame), the ships' berths, Safe Ground. T. rex, horse and air test: not read for this. Vodka: nothing about it in its logs; its code was not read for it.

## 2. How the game does it [file]
**Black screen.** One manager ([game+A9EC928]) keeps bookings of seven kinds, 16 bytes each: +0 groups, +4 how many, +8 the table (0x190 a group: 16 marks, then 16 x 0x18: script, name). Kind 3 is the black screen. Black as long as at least one booking is there.
| What | Where |
|---|---|
| script function "to black" / "back" (no names in our list) | F9D89F596FC8A650 (name, ms, r, g, b, ..) / 4CEEDCC24AA10604 (name, ms, 21) |
| book / give back / clear one kind / clear all of one script | 1DC53D0 / 1DC5300 / 2B1D110 / 2B1D330 |
| a script ends: 2B1D330 is called for it | 29D18B0 |
| picture on and off | 2B1CBB0 |
| the game's own booking while it loads | name 28DC4BEA, script 0 |
- 85 scripts use it. In 6 a name is asked for and never given back by the same script (00756010, 01839010, 0200d010, 024ff010, 02bc5010, 02f06010); where looked at it is the script's own name, cleared when it ends. In 46 places the name could not be read.
**Teleport.** START_PLAYER_TELEPORT 1C2D220, step 21C3ED0. It waits for the ground at most 20,001 ms, then puts her there WITHOUT it. It goes on if the script that asked ends.
**Held still, hidden.** Hardly any script does it to the player herself: 9 freezes, 20 releases in 745 scripts (only the places where the player is named directly). 001a7010 freezes the vehicle she sits in and shows no release; what it is and whether it runs in free roam is not known.

## 3. Weak spots
1. **A teleport asked for while another runs is dropped without a word**, and UPDATE_PLAYER_TELEPORT then answers "done" when the first one ends (1C0F870 refuses; B17190 only asks "is one running?"). The second script believes she is at its place. Would look like: warped, or stuck where a door never opens. [file]; how often: not known.
2. **After 20 s she is dropped without ground**: falls through. Safe Ground catches that.
3. **The last booking given back while the game loads a save (byte 98F84AA set): the picture is not brought back, and the booking is gone.** Black for good unless something else books and gives back. [file]; normally the game's own booking is still there then, so it may never happen.
Loss of control: which function takes the controls away was NOT found (the two best-looking candidates were something else). Stores, garages, lifts: which script is which is not known (names are numbers), so no fault there was found or ruled out.

## 4. Way Out 0.1 (`addon\`): INSTALLED 2026-12-23 20:34 (Clare: "Yes, install it"), not seen in the game yet
One add-on, no page in the menu, no message on the screen (her rule for fixes, 2026-12-23), no Vodka code, no game file, no game memory written.
- **Black for 40 s** with no loading, death, change of person or teleport going on: the bookings are cleared with the game's own function, at most three times. The game's own booking (it is loading) is left alone unless she asks. After 15 s of black the log gets who booked it.
- **Stuck anywhere: hold L3 + R3, or F5, for 3 s.** Lifts a black screen, lets go of her (or unfreezes the vehicle), and takes her with the game's own teleport to the last good place under the open sky, vehicle included. Again within 30 s: farther back (5, 40, 150 m). Within a minute of a jump of over 100 m: back to before it.
- **A jump** is only written down, never undone by itself: a fault and a wanted teleport look the same.
- Switches in `WayOut.ini` (0 = off), read again every 3 s while playing; each change is in the log. What it did: `mods\ViceHook.log`, "local.way-out".
- **It cannot** give back controls that are held in a way not known here; it cannot know that she wants to leave; a cutscene that is black for over 40 s would be shown (none known). A script that waits for its own black screen may stay confused after the rescue.
- Tested: `addon\run.sh`, 226 right 0 wrong (30, 60, 144 ticks), switches changed in the middle included; `addon\test\break.py`, 41 of 41 faults found; `addon\test\rehearse.py` (in and out on a copy) 0 wrong.
- **Only the game can show**: whether the clearing brings the real picture back, whether "inside" is right for shops and garages, how the teleport looks, and F5 (the bench only has the pad). The bench's booking table is built the way I read the code.
- In, game and launcher closed: `python warps\install-way-out.py --install`. Out: `--undo`. Package: `ready\way-out-0.1-20261223`.
- Look for in the log: "after a minute: N good places known, inside says .., black screen watched yes".

## 5. Way Out 0.2: INSTALLED 2026-12-23 23:31 (Clare: "yes"), not seen in the game yet
- Fault, from her log of 22:49 ("not the game this was made for"): 0.1 looked for the first bytes of 2B1D330 (clear one script) at 2B1D110 (clear one kind). So the black-screen half was off; the hold (L3 + R3, F5) was not. The bench's pretend game had the same wrong bytes, so it could not see it.
- Address, arguments, manager, lock and the booking kind 3 checked again in the game's code (F9D89F596FC8A650 and 4CEEDCC24AA10604 use the same ones): only the bytes were wrong. The black-screen half has never run in the real game.
- New: `addon\test\real.py` (in `run.sh`) compares the bytes with the real game image. The log now names a place that does not fit, and says "the game's code is as expected" when all do.
- Bench 76 right, 0 wrong at 30, 60 and 144; rehearsal 0 wrong. `python warps\install-way-out.py --install` takes 0.1 over and keeps her .ini; `--back` = 0.1 again; `--undo` = all out. Package `ready\way-out-0.2-20261223`.
- Look for in the log: "black screen watched yes".

## Tools (`tool\`; scratch `F:\dev\warps-scratch`)
`natidx.py` every script call into one table (3 s), then `names.py <book> <give back>` who does not give back, `holds.py` what is put on the player. `raw.py` reads small functions without a .pdata entry. They need `map-collision\tool` and the readable scripts in `F:\dev\map-collision-scratch\dec`.

- **0.3 (2026-12-24, INSTALLED 2026-12-24 00:03 (Clare: "yes instal lboth"), not seen in the game yet)**: after a way out, the places newer than the one used are forgotten (the stuck spot and the way to it), and none is learned while the game is taking her away; so a second hold only goes farther back, or nearer if nothing is that far. Found by the code review of 12-23. Bench 244 right, 0 wrong; 44 planted faults, all found; rehearsal (0.2 taken over, back, out) 0 wrong. Package `ready\way-out-0.3-20261224`. In: `python warps\install-way-out.py --install`; back to 0.2: `--back`. All out: `--undo`.
- 0.3 in her play of 2026-12-24 00:08 **[log]**: "the game's code is as expected", "black screen watched yes"; two teleports by the menu written down as jumps; no hold used, nothing black.
