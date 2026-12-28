# Heat haze: what is wrong with it (2026-12-23, read only, nothing changed)
Clare: ">Fixed a graphics issue with the heat haze effect" and "there is an issue with the heat haze effect in the game itself can you find it?"
Marks: **[file]** read in files or code · **[web]** reported by others · **[guess]** neither. Nothing here was seen in the game.

## Answer
- The line is Rockstar's, from the console patch of 2026-12-08 (1.003.001, Xbox 1.0.3.1) **[web]**. Clare's game is 1.0.2.1 **[file]**, older, so she most likely still has that fault **[guess, a strong one]**. It is the game's own.
- What it looked like **[web]**: far scenery, signs, trees and horizon shimmer or look smeared, "painterly", even when standing still. Comes and goes, not for everybody. After the patch some PS5 players find the haze stronger.
- The exact mistake Rockstar corrected: NOT found. They did not say, and the patched game is not here to compare with.
- Not known: whether Clare has seen it, and whether what she sees is this.

## How the haze works in 1.0.2.1 [file]
Addresses are offsets in game_scarlett_master.exe.
1. `668840` fills the settings each frame, from `data/effects/heathaze` (data.rpf, entry 261, 395D8F513AA5A133) and the weather's values.
2. `28EDF70` draws a mask (`PS_HeatHaze` 0ae87df57872cddb), mixes in .7 of last frame's mask, then spreads it (`PS_HeatHazeDilate` a9f81cb27f8acf70). Under water: `PS_HeatHazeUnderwater` b2df6d3e752b4000.
3. `CS_(Indirect)ApplyDiffusionInScattering_HeatHaze` (2c2075d881142585, 731a39171b568298), before the upscaler: where there is haze it (a) blends in a HALF-SIZE copy of the picture, bent by noise, and (b) writes FALSE MOTION into the motion data.
4. `PS_EarlyComposite_HeatHaze_*` (four) bends the finished picture's coordinates.
- Three layers: from 100-200 m, 500-1000 m and 1000-2000 m; the last ends at 3.5-10 km.
- Strength runs from .1 to 1 as an input at `AB46358` goes from 20 to 26. Degrees C **[guess]**; it would make haze full from 26 C and never quite off.
- False motion: times 20 with the game's own upscaler, times 3 on the AMD upscaler path (`AA0FC0`, `5400190` = 7). Vodka's DLSS goes through that path, so Clare gets 3.

## Why it can look smeared or shimmer
- (a) alone softens everything hazy past 100 m. **[file]** for the blend, **[guess]** for how much it shows. A player's "blurry beyond about 100 m" (after the patch) fits.
- (b) makes an upscaler look in the wrong place. DLSS and XeSS frame generation (she has 2x on) both read that motion data, so far things could wobble more on her PC than on a console. **[guess]**, not measured.

## Ruled out
- **Vodka**: all nine programs translate and have pipelines, no errors in her logs, none is among its replaced shaders. Its changelog up to 0.8.1 names only an on/off switch, no haze fault. 0.9.1/0.9.2 notes not read.
- **Her mods**: no stand-in or table covers the haze settings, nothing in shaders.rpf, no haze program in shader-replace. The .asi add-ons' code was not searched for it. The haze is drawn without particles, so `veh_core` (jet flames) is not part of it.
- **A mask that sticks** (8-bit, mixed with itself): looked like the culprit, is not. At .7 it fades in about 10 frames.
- **Series S getting the strong false motion**: no, 7 means the AMD upscaler path, not Series X.
- Not worked out: two shader constants (+614 of the view block, which scales the false motion; +B60/B64, from where the half-size blend starts), particle-made heat shimmer.

## What can be done (nothing done)
1. **Vodka's own switch, no install**: F10, "Heat haze" off, restart the game. Takes out the bending, the half-size blend and the false motion; sky and fog stay **[file]**. Vodka calls it experimental. Same as `heat_haze = off` in settings.ini or `LARP_HEAT_HAZE=0`. It is also the test: fault gone = it was the haze.
2. **CalmHaze 0.1**: built, see below.
3. The real fix is in Rockstar's newer build; all our addresses belong to 1.0.2.1, so changing builds would break the mods.

## CalmHaze 0.1: INSTALLED 2026-12-23 18:39 (Clare: "Yes, install it"), not seen in the game yet; next: read ViceHook.log for "[CalmHaze]"
Ours, not Rockstar's fix: that one is not known. Aimed at the likely causes above; whether it cures what she sees is a **[guess]** until she looks.
- One new file, `CalmHaze.asi` (`addon\calm_haze.rs`). Four numbers of the haze settings in memory (`7659CA0`): false motion 20 and 3 -> 0; strength .1 to 1 -> 0 to .5. So: half the haze, none at 20 and below. The half-size blend is not switched off, only gets less to do.
- Writes only when the game's own numbers are there (build, distances and ramp checked), again if the game reloads them; puts them back when unloaded. No game function called. Says "[CalmHaze] in: ..." in ViceHook.log and the warmth once a minute (30 times), which will show whether 20 to 26 are degrees.
- Tested in a pretend game with the game's own file: 11 of 11 (`bash addon/build.sh <folder>`). Install and undo rehearsed on a copy of her add-ons, byte for byte. Not seen in the game.
- `bash heat-haze/install-haze.sh` looks, `--install`, `--undo`. Any order, touches nobody's files. Package `ready\calm-haze-0.1-20261223`.
- Too calm or not enough: change the last number of CHANGES (.5) and build again.
- For everybody: entry 261 is ENCRYPTED. A stand-in for it was made and reads back right (`F:\dev\heat-haze-scratch\pack`, `put`), but was not used: the loader covers data.rpf only for DirectStorage reads, and no installed stand-in lies on an encrypted entry, so it might silently do nothing.

## Sources
engadget.com/2339410 · gta6bugs.com (bugs 0123 and 0583) · gamebrief.net (heat haze too strong) · gtaviinfo.com/gta-6-patch-notes. Rockstar's page itself was not opened.
Scratch: `F:\dev\heat-haze-scratch` (shader listings `dis\`, code `r_*.txt`, settings as text `xw\out\try\395D8F513AA5A133.xml`).
