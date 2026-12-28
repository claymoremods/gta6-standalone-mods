# gta6-standalone-mods

A collection of small, standalone **ViceHook / ModMenu (Kerosene ABI)** single-player fixes and utilities for GTA VI.

> **No game files or binaries included.** Source code only, MIT licensed.

| Mod | Folder | What it does |
|---|---|---|
| **All Weapons Wheel** | [`all-weapons/`](all-weapons/) | Lifts the inventory slot-capacity gate (`0x08F77FF`) and keeps all weapons/melees + Signature tier in the native weapon wheel |
| **Calm Haze** | [`calm-haze/`](calm-haze/) | Softens excessive heat haze |
| **Camera Back** | [`camera-back/`](camera-back/) | Keeps first-person view active after using the phone |
| **Earth After Humans** | [`earth-after-humans/`](earth-after-humans/) | Empty-world mode (removes people, traffic, parked cars, trains, boats, police, far lights, and urban ambience) |
| **Far Detail** | [`far-detail/`](far-detail/) | Extends LOD/detail distances to reduce pop-in |
| **Far Shots** | [`far-shots/`](far-shots/) | Allows scoped shots to register on distant pedestrians |
| **Let Go** | [`let-go/`](let-go/) | Prevents stuck sweat / clock-speed issues |
| **No HUD** | [`no-hud/`](no-hud/) | Toggles HUD visibility off |
| **No Kill Effect** | [`no-kill-effect/`](no-kill-effect/) | Blocks jarring kill/death slow-mo and screen effects |
| **Steady Hands** | [`steady-hands/`](steady-hands/) | Fixes hidden/floating weapons and stuck weapon swaps |
| **Street Race** | [`street-race/`](street-race/) | Shareable plain-text tracks, solo time trials, and community UDP host/join lobby |
| **Tactical Optics** | [`tactical-optics/`](tactical-optics/) | Toggleable Night Vision & Thermal optic overlays (`F8`) with live contact rangefinder |
| **Way Out** | [`way-out/`](way-out/) | Black-screen rescue and hold-to-escape utility |

## Building
Each folder contains its own `build.bat` (MSVC x64) or `build.sh` (Rust/cargo). Point `MENU` at your `menu-src` folder (containing `include\kerosene_addon.h` and `sdk\vicehook\`).

## License
MIT
