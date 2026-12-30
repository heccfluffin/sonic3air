> [!WARNING]
> **This project is coded by Claude (an AI).** If you do not support projects that are coded by AI, this isn't for you.

# Sonic 3 A.I.R. for New 3DS — v0.1.0

The first numbered release of the unofficial **New 3DS / New 3DS XL / New 2DS XL** port of
[Sonic 3 - Angel Island Revisited](https://sonic3air.org) (by Eukaryot & contributors), after 111 test builds.

Sonic 3 & Knuckles, the A.I.R. way, in your pocket: A.I.R.'s widescreen view filling the whole top screen, its options
and extras, save states on the bottom screen, mods straight from GameBanana, and a few 3DS-only treats on top.


## Before you play

No game content is included. You need:

- a **New** 3DS, New 3DS XL or New 2DS XL with custom firmware (the Old 3DS / 2DS models are too slow and lack the memory)
- the `data` folder of **A.I.R. 26.03.28.0** (exactly this version)
- your own **Sonic 3 & Knuckles ROM** from Steam, named exactly `Sonic_Knuckles_wSonic3.bin`
- `sdmc:/3ds/dspfirm.cdc` for sound (run DSP1 once if you don't have it)

**INSTALL.md** (below) walks through every step. The **mod patcher** sets up the data folder and the ROM for you from
a PC: it finds the ROM in your Steam library and checks both.


## Downloads

| File | What it's for |
|---|---|
| `sonic3air.cia` | Install with FBI or Universal-Updater. **Recommended**: it gets the New 3DS's full memory and speed |
| `sonic3air.3dsx` | For the Homebrew Launcher |
| `s3air_3ds_modpatcher.exe` | Windows: sets up the game files and installs mods with the SD card in your PC. Nothing to install |
| `s3air_3ds_modpatcher.py` | The same for macOS / Linux (needs Python 3) |
| `sonic3air-3ds.unistore` | Universal-Updater store for numbered releases (see "Updating" below) |
| `INSTALL.md` | The full install guide |


## What's in it

### Playing
- The whole of Sonic 3 A.I.R. 26.03.28.0: Sonic 3 & Knuckles with A.I.R.'s options, characters, Time Attack, Act Select and secrets.
- **Save states** on the bottom screen: tap SAVE / LOAD in any level, one state per save file.
- **Screenshots:** L + R together saves the top screen as a PNG.
- The bottom screen shows the controls, a clock and the battery, in a theme of your choice.

### Mods
- **Browse GameBanana on the 3DS:** popular, newest, top rated and search, with preview pictures and descriptions.
  One press downloads, unpacks (`.zip`, `.rar` or `.7z`) and turns a mod on. INSTALLED and UPDATE! badges show what you have.
- **Install over Wi-Fi from your phone or PC:** scan the QR code, pick a mod, done. The page warns about things the 3DS can't do.
- **Mod patcher** for the PC, with safe copying: an update only replaces the old mod once the new one is fully copied.

### The 3DS menu
Spend the **Play Coins** you earn by walking with your 3DS:

- **Bottom screen themes** (16 of them, plus your own pictures for free), **Time of Day** and **Night Mode**
- **Secrets** unlocked early, and **starting shields** (Classic, Fire, Lightning or Bubble; three at a time)
- **Bonus boxes** and **new challenges**, as often as you like

### The Journal
- A **stamp card** for each day you play. Every full card brings a **postcard** from your own ROM
  (71 to collect: zones, bosses and some funny ones), a medal on the bottom screen, a voucher and a bonus box.
- **Swap Postcards** with a friend nearby over local wireless: no Internet needed.
- **Swap Ghosts** in Time Attack the same way, and race your friend's best run.
- **Stats:** play time, Sonic's steps, Play Coins spent and more, on one page.

### Friends
- See **friends nearby** and what they're playing, by local wireless, with a nickname of your choice.

### Doctor Robotnik's Daily Challenge
- Three new challenges every day (Expert and Robotnik's Special join as your **Robotnik medal** levels up),
  from ring hunts and time trials to outrunning your own shadow.
- **Team Challenge:** three big goals a day for you and a friend nearby, with big rewards.
- **Chaos Challenge:** one act a day with three wild rules, like moon gravity, a world on its head, or Robotnik in his
  Egg Mobile throwing Competition mode's bombs and banana peels at you. Now and then, a Super one with five rules.
- Win **Chaos Emeralds** in it: seven of them can go into any of your saves, another way to go Super.
- **DOOM:** about once a month, the Chaos Challenge turns the sky red and sends Mecha Sonic, two clones, death rays,
  meteors, ghosts and earthquakes after you. And then you have 80 seconds to escape from the exploding Death Egg.
- **Holiday challenges:** Santa Robotnik drops presents at Christmas, and there's more at New Year, Valentine's Day, Easter,
  Halloween and on Sonic's birthday, with the biggest rewards apart from DOOM.
- Pin one to the main menu to track it; beaten ones give XP and medal levels give vouchers.
- Optional surprises: a **Shadow Ambush**, and **Egg Robo patrols** with **Red Eye** keeping watch and
  **Mecha Sonic** leading the squad. Both are set on the Challenge tab (patrols are off by default).

<!-- If the custom challenge song is in by then: add a line about it here. -->


## Known limitations

- **New 3DS only.** It won't run on the Old 3DS / 2DS.
- **Speed differs between zones.** Rendering is mostly done on the CPU, and performance work is ongoing.
- **Some mods can't work on the 3DS:** custom shaders, and very big images or music, don't fit its memory.
- **Swap Postcards, Swap Ghosts, the Team Challenge and the Friends tab** have only been tested between emulated consoles so far. Please report how it goes on real ones!
- **StreetPass isn't supported.** Homebrew can't safely set up its own StreetPass box.


## Updating

- **From a test build:** install this CIA over it. Your saves, settings, journal and mods in `savedata/` are kept.
- **Universal-Updater:** the test-build store keeps getting every test build. For numbered releases only, add this store:
  `https://github.com/heccfluffin/sonic3air/releases/latest/download/sonic3air-3ds.unistore`
  (or scan `universal-updater/store-qr.png`).


## Reporting problems

Please include `sdmc:/3ds/sonic3air/savedata/logfile.txt`, your 3DS model, and the build shown in the game
(and the mod's name, if a mod is involved).


## Thanks

- **Eukaryot and the Sonic 3 A.I.R. contributors**, for A.I.R. itself
- **devkitPro** and the 3DS homebrew community, for the tools this is built with
- The **GameBanana** modders, whose mods you can now play on a 3DS
