# gta6-standalone-mods

A collection of small, standalone **ViceHook / ModMenu (Kerosene ABI)** single-player fixes and utilities for GTA VI.

> **No game files or binaries included.** Source code only, MIT licensed.

| Mod | Folder | What it does |
|---|---|---|
| **Calm Haze** | [`calm-haze/`](calm-haze/) | Softens excessive heat haze |
| **Camera Back** | [`camera-back/`](camera-back/) | Keeps first-person view active after using the phone |
| **Earth After Humans** | [`earth-after-humans/`](earth-after-humans/) | Empty-world mode (removes people, traffic, parked cars, trains, boats, police, far lights, and urban ambience) |
| **Far Detail** | [`far-detail/`](far-detail/) | Extends LOD/detail distances to reduce pop-in |
| **Far Shots** | [`far-shots/`](far-shots/) | Allows scoped shots to register on distant pedestrians |
| **Let Go** | [`let-go/`](let-go/) | Prevents stuck sweat / clock-speed issues |
| **No HUD** | [`no-hud/`](no-hud/) | Toggles HUD visibility off |
| **Steady Hands** | [`steady-hands/`](steady-hands/) | Fixes hidden/floating weapons and stuck weapon swaps |
| **Way Out** | [`way-out/`](way-out/) | Black-screen rescue and hold-to-escape utility |

## Building
Each folder contains its own `build.bat` (MSVC x64) or `build.sh` (Rust/cargo). Point `MENU` at your `menu-src` folder (containing `include\kerosene_addon.h` and `sdk\vicehook\`).

## License
MIT
