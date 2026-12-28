# Stuck looks: sweat, weather and clock, temporary clothes (started 2026-12-23 evening)
Lines of Rockstar's Title Update 930.087.001. Her build 1.0.2.1 is older. The game was never run. Marks: **[log]** · **[file]** read in scripts or code · **[guess]**.
**Let Go 0.1: INSTALLED 2026-12-23 20:58** (by the lightsaber session; Clare also said yes in this topic's own session, 22:18: files match the package, saves copy is there). Not seen in the game yet. Section "Let Go".

## Short answer
- **Sweat: a fault found in the game's code** (a script pins it, some ways out never unpin it, the game then neither adds nor dries). Cure built.
- **Clock racing**: speed is a plain number that stays when a script is cut off in the middle. No example. A small safety net is in the same add-on.
- **Weather stuck**: possible the same way, but a stuck weather and one she chose look the same. No cure; by hand Time & Weather > Back to Normal Weather.
- **Temporary clothes, wardrobe**: looked at briefly, no fault found, no cure.
- Her logs: nothing about sweat or weather in ViceHook.log or the two folders in played\ (searched by word; the logs do not record sweat, so this is weak evidence). Clothes lines there are our own menu's.

## Sweat: the mechanism is found [file]
- Each person has a looks record (game+4E726B0, by the entity's number at +9C). +374 = how sweaty (0..1), **+368 = "a script holds it"**.
- SET_PED_SWEAT A69C82E0D84FBFA0 (person, amount) > 21444F0: amount 0 or more sets +368 AND the amount; **only a negative amount clears +368** (the game's own scripts use -1.0).
- The updater 6E8550 (heat, effort, drying) leaves at once while +368 is set: sweat neither rises nor dries, for good.
- Reading the amount: 3EBFABE9D5A7677E (person) > 2145420. Reading the mark: no script function known.
- **The gym is where it goes wrong.** Script 9EDAAB12 (`00225010`, the exercises: deadlift, squat, treadmill, bike..) raises her sweat with effort (func_00154309) and never releases. Its host 0E8E47D1 (`01504010`) releases for all kinds at what reads as the END of an exercise, but for `treadmill` (C98031BF) and `bike` (E77840DC) only at what reads as the START of the next one (func_00311CF5). So after treadmill or bike the mark stays on until she trains again. [file] for the calls; start/end and "treadmill and bike use func_00154309" are my reading, not proven; that it is Rockstar's bug: likely, [guess].
- Another way out without a release: func_000923FD leaves early when f_E0 is set.
- 02be1010 (074C5C69) has a release function for her and the partner (func_00062597) that nothing in the readable scripts calls.
- Pins the player and shows no release: 02eda010 (0.7) and 01db6010 (1.0); not identified, 02eda010 also clears her Wanted level, so probably missions.
- Cure needs script functions only: amount above 0 and exactly the same for a minute = held; SET_PED_SWEAT(her, -1) = let go, the game then dries her itself, slowly. Letting go when nothing holds does nothing.

## Weather and clock [file]
- Plain global numbers, no owner: forced weather [game+AB461CC] (-1 = none), override AB46418, frozen AB461D0 (byte), ms per game minute 7F028E4 (**normal 5000**), clock paused 92E0031 (byte). Functions: SET_WEATHER_TYPE > 3E950F0; let go of forced 3EB8510 > 2370E70 (also unfreezes); let go of override 2372030; speed 30138D0; speed back to normal = script function D20E6BAF34F4CF18 (our list wrongly files it under CAM).
- A whole-state restore exists (3346330: pause off, 5000, freeze off, both weathers off), run by a data-driven time/weather block, not at every script end.
- Speed is changed by 4 scripts (0040b010, 01a91010 6000, 02be1010, 02d00010 2000 = 2.5 x faster); all four also put it back, so racing needs one that is cut off in the middle.
- Script end [file] (19035D0): the engine unpauses a clock that script had paused (mark +123 bit 1). It gives back neither weather nor clock speed.
- CHECKED AND FINE: CLEAR_WEATHER_TYPE_PERSIST on a weather outside the cycle (am_...) leaves the hold on at first, but starts a blend to a random weather of the cycle, and when that ends 2371B40 > 2370C10 clears the hold. The menu's note "stays stopped" is only true for the first moments.
- Left over: scripts that force a weather and show no let-go: 01cba010, 01164010, 01d97010, 01fda010, 02475010, 00603010, 0070e010 (hurricane), 01ba9010; 01ad2010 freezes and never unfreezes. Which are missions is not known.
- No weather cure: a weather held by a script and one Clare chose in the menu look the same to the game (same function, same number). By hand it is one press: the menu's own back-to-normal.

## Temporary clothes, wardrobe [file], looked at briefly: no fault found, no cure
- The leads' clothes go on and off by the worn mark on their own things (equip 7AD89F2F8CBCEE1D), through one wrapper in 0263a010 (func_00694EC7) and a second system in 013a8010 (func_002A0F1E takes a list off). Who remembers what she wore before was not found; whole outfits by script (_SET_PERSCHAR_OUTFIT) are used in 10 scripts, by number, no "put back" to compare with.
- Not cured on purpose: a temporary piece and one she chose carry the same mark, so an add-on would guess about her own clothes. By hand: menu > Wardrobe > Restore Story Outfit, or Wear Outfit.

## Let Go 0.1 (`addon\`)
One add-on, no menu page, nothing on the screen, no Vodka code; it only calls script functions, writes no game file and no game memory.
- **Sweat**: exactly the same amount (0.01 or more) for 60 s = pinned: let go with -1; the amount stays and the game dries her itself. Three tries, then left alone until it moves. During an exercise the amount keeps changing, so it waits; if it does let go between two sets, the exercise pins it anew.
- **Clock**: a game minute not 5000 ms while she has moved faster than 3 m/s for 120 s in all: the game's own "normal speed" is called. Sitting through a time lapse does not count. The menu's Freeze Clock and set time are other things and are not touched.
- A story scene that wants her sweaty for over a minute would lose that; Clare plays without the story.
- Tested outside the game: `addon\run.sh` 130 right 0 wrong (30, 60, 144 ticks); `addon\test\break.py` 25 of 25 planted faults found; `addon\test\rehearse.py F:/dev/stuck-looks-scratch` (in and out on a copy) 0 wrong. The bench behaves as I read the code.
- **Only the game can show**: whether the treadmill or bike really leaves her pinned, how fast she dries, whether 5000 is what the game runs at in free roam.
- In, game and launcher closed: `python stuck-looks\install-let-go.py --install`. Out: `--undo`. Package `ready\let-go-0.1-20261223`. Switches: LetGo.ini.
- Look for in ViceHook.log, "local.let-go": "after a minute: sweat .., a game minute takes 5000 ms"; "it was held; it dries now" = the fault was real and is cured. "let go (1 of 3)" alone proves nothing.
- To try the fault: treadmill in a gym until she sweats, walk away, wait a minute or two.

## Tools (`tool\`; scratch `F:\dev\stuck-looks-scratch`)
`natidx.py` table of all script calls; `nn.py <words>` script functions by name with how often used; `who.py <module>` who imports a module and its sweat calls; `field.py`, `bytef.py <offset>` which functions touch a field.

- Let Go 0.1: INSTALLED 2026-12-23 20:58 by the session "lightsaber animations" (Clare there, going out: "i wont be here to say yes install, but yes install lol"), not seen in the game yet.

- **0.2 (2026-12-24, INSTALLED 2026-12-24 00:03 (Clare: "yes instal lboth"), not seen in the game yet)**: the clock half only steps in below 2500 ms (racing). 2500 itself is left alone: her log of 12-23 shows it for exactly 60.0 s and then back by itself, and nothing in our menu or Vodka sets it **[log]**, so the game does it on purpose **[guess]**; slower clocks (6000) are left alone too. If somebody sets it again after each cure it stops after three. Bench 151 right, 0 wrong; 29 of 29 planted faults; rehearsal 0 wrong. Package `ready\let-go-0.2-20261224`. In: `python stuck-looks\install-let-go.py --install`; back to 0.1: `--back`. All out: `--undo`.
- 0.2 in her play of 2026-12-24 00:08 **[log]**: 2500 ms came at the start for 11 s, then for 80 s (not always 60 s), and ended by itself with her teleport to another part of the map; left alone, as meant.
