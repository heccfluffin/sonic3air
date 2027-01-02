# Sonic 3 A.I.R. on New 3DS — install guide

> [!WARNING]
> **This project is coded by Claude (an AI).** If you do not support projects that are coded by AI, this isn't for you.

This is an unofficial port by **heccfluffin** of [Sonic 3 A.I.R.](https://sonic3air.org) (by Eukaryot & contributors)
to the **New Nintendo 3DS / New 3DS XL / New 2DS XL**. It does not run on the original (Old) 3DS / 2DS models, which don't have enough memory and CPU speed.

The port contains **no game content**. You need two things the port can't include:
your own copy of the game's ROM, and the data files from the official A.I.R. PC release.


## What you need

| What | Where it comes from |
|---|---|
| A New 3DS / New 3DS XL / New 2DS XL with custom firmware (Luma3DS) | Follow the official guide at [3ds.hacks.guide](https://3ds.hacks.guide) |
| `sonic3air.cia` (or `sonic3air.3dsx`) | The [download page](https://github.com/heccfluffin/sonic3air/releases/tag/test-build), or Universal-Updater (step 5) |
| The `data` folder of Sonic 3 A.I.R. **version 26.03.28.0** | [This download of A.I.R. 26.03.28.0](https://github.com/Eukaryot/sonic3air/releases/download/v26.03.28.0-stable/sonic3air_game.zip) (the Windows version from [sonic3air.org](https://sonic3air.org)) |
| The game ROM, named **exactly** `Sonic_Knuckles_wSonic3.bin` | Your own copy of the game on Steam (see step 3) |
| `dspfirm.cdc` (needed for sound) | Dumped from your own console (see step 1) |


> **`3ds` is not the same folder as `Nintendo 3DS`.** All paths in this guide are in the folder named `3ds`
> (lowercase) in the top level of the SD card. `Nintendo 3DS` is the console's own system data: leave it alone.
> If there's no `3ds` folder yet, create it next to `Nintendo 3DS`.


## The easy way: let the mod patcher do steps 2 to 4

The mod patcher can set up the game files for you. On Windows it's `s3air_3ds_modpatcher.exe`: nothing to install, just
double-click it (Windows may warn about an unknown program the first time: **More info** -> **Run anyway**). On macOS or
Linux use `s3air_3ds_modpatcher.py`, which needs [Python 3](https://www.python.org/downloads/). Both are on the release page.

1. Download Sonic 3 A.I.R. **26.03.28.0** for Windows: [sonic3air_game.zip](https://github.com/Eukaryot/sonic3air/releases/download/v26.03.28.0-stable/sonic3air_game.zip) (just the .zip, no need to unpack it).
2. Put the 3DS SD card into your PC and double-click `s3air_3ds_modpatcher.exe` (or `s3air_3ds_modpatcher.py`).
3. Select the SD card at the top, then click **Set up game files...** and follow the two questions:
   - pick the downloaded A.I.R. .zip: it checks the version and copies the `data` folder
   - it looks for your Sonic 3 & Knuckles ROM in your Steam library (or you pick the file): it checks that it's the
     right ROM, exactly like the game does, and copies it **under the right name automatically**
4. It then shows a checklist of everything on the SD card. Step 1 (sound firmware) still has to be done on the 3DS.

A progress window shows how far the copying is. Leave the SD card in until it's done; if it gets cut off anyway, nothing
half-copied is left looking finished, and **Check SD card** spots damaged data files.

Command line alternative: `python3 s3air_3ds_modpatcher.py setup --air <A.I.R. zip> [--rom <your ROM>]`

The manual steps below do the same by hand.


## Step 1: Sound firmware (one time only)

Homebrew needs a dump of the console's sound firmware, otherwise the game has no audio.
If you have played other homebrew games with sound, you most likely have it already:
check that the file `sdmc:/3ds/dspfirm.cdc` exists on your SD card.

If it's missing: run the **DSP1** homebrew app once (it's in Universal-Updater, or on GitHub as "DSP1").
It creates `sdmc:/3ds/dspfirm.cdc` for you.


## Step 2: Game data files

1. Download Sonic 3 A.I.R. for Windows: [sonic3air_game.zip, version 26.03.28.0](https://github.com/Eukaryot/sonic3air/releases/download/v26.03.28.0-stable/sonic3air_game.zip).
   **It must be version 26.03.28.0**, the same version this port is built from. (sonic3air.org always offers the newest
   version, which may not fit once there's a newer one; the link here stays on 26.03.28.0.)
2. Unpack the download on your PC and find its `data` folder.
3. Copy the whole `data` folder to `sdmc:/3ds/sonic3air/data/` on your SD card.

The folder must contain at least these files:

```
data/
├── audiodata.bin
├── enginedata.bin
├── gamedata.bin
├── metadata.json
└── scripts.bin
```

`audioremaster.bin` is optional (the remastered soundtrack). If the PC release has it, you can copy it as well.
You don't need any other files from the PC download: the `.exe`, `.dll` and `config.json` files are not used.


## Step 3: The game ROM

> **The ROM file must be named exactly:**
>
> ```
> Sonic_Knuckles_wSonic3.bin
> ```
>
> Copy the name from above to avoid typos: capital **S** and **K**, underscores (`_`) instead of spaces,
> a lowercase **w** before `Sonic3`, and the ending `.bin`.
> The game only looks for this name, so a ROM called e.g. `Sonic 3 & Knuckles.bin` or `s3k.bin` is not found
> until you rename it.

Sonic 3 A.I.R. needs the Sonic 3 & Knuckles ROM from the Steam release of the game.
Other ROM dumps get rejected because their checksum doesn't match, even when they have the right name.

If you own the game on Steam, the file is in the game's install folder, for example in the
**"SEGA Mega Drive & Genesis Classics"** collection under `uncompressed ROMs`.
(In Steam: right-click the game → Manage → Browse local files.)

Copy it to `sdmc:/3ds/sonic3air/Sonic_Knuckles_wSonic3.bin`.

**Windows tip:** Windows hides known file endings by default. If you rename the file there and type `.bin`
yourself, it can end up as `Sonic_Knuckles_wSonic3.bin.bin`, which the game doesn't find.
Turn on File Explorer → View → "File name extensions" to see the full name.

Please don't share this file with others: it's the copyrighted game itself, and everyone needs their own copy.


## Step 4: Check the SD card layout

When you're done, your SD card should look like this:

```
SD card
└── 3ds/
    ├── dspfirm.cdc                       ← step 1 (sound)
    └── sonic3air/
        ├── data/                         ← step 2
        │   ├── audiodata.bin
        │   ├── enginedata.bin
        │   ├── gamedata.bin
        │   ├── metadata.json
        │   └── scripts.bin
        ├── Sonic_Knuckles_wSonic3.bin    ← step 3
        ├── savedata/                     ← created by the game on first start
        └── themes/                       ← created by the game: your own bottom screen pictures
```

The game creates `savedata/` and `themes/` itself. Your settings, save games, save states, the log file and mods go into `savedata/`.


## Step 5: Install and start

**With Universal-Updater (easiest, and gets you updates):**

1. Open **Universal-Updater** on the 3DS (get it from [its releases](https://github.com/Universal-Team/Universal-Updater/releases) if you don't have it).
2. Open the store list (the "UniStore" menu) and add a new UniStore, either by scanning this QR code with the camera:

   ![Sonic 3 A.I.R. store QR code](universal-updater/test-store-qr.png)

   or by entering this URL:

   ```
   https://github.com/heccfluffin/sonic3air/releases/download/test-build/sonic3air-3ds-test.unistore
   ```
3. Select the new store "Sonic 3 A.I.R. for New 3DS by heccfluffin (test builds)", pick **sonic3air.cia (recommended)** and install it.
4. Start **Sonic 3 A.I.R.** from the HOME Menu.

> The port is still in testing, so every build is a test build for now, and this store always has the newest one.
> Once there are numbered versions, they get a store of their own at
> `https://github.com/heccfluffin/sonic3air/releases/latest/download/sonic3air-3ds.unistore` (QR code: `universal-updater/store-qr.png`).
> That address only works after the first numbered version is out.

To update later: open the store in Universal-Updater. When a new version is out, it shows up there;
install it the same way. Your saves and settings are kept.
Universal-Updater only installs the app: the `data` folder and the ROM (steps 2 and 3) stay your job.

**CIA with FBI:**

1. Copy `sonic3air.cia` anywhere on the SD card, for example to `sdmc:/cias/`.
2. Open **FBI** on the 3DS → SD → find the file → "Install and delete CIA" (or "Install CIA").
3. Start **Sonic 3 A.I.R.** from the HOME Menu.

The CIA is recommended because it gets the New 3DS's full memory and CPU speed.

**3dsx (alternative):** copy `sonic3air.3dsx` to `sdmc:/3ds/sonic3air/` and start it from the Homebrew Launcher.
When started this way, the game may not get as much memory, so the CIA is the better choice.

**Updating:** use Universal-Updater (see above), or install the new CIA the same way. It replaces the old version, and your saves and settings
in `savedata/` are kept.


### Updating from inside the game

Once a build with the updater is installed (b139 or newer), the game gets the ones after it by itself: when a new one is out, a
card in the main menu says so. Press **Y** there, read what's new, and press **A**: it downloads the build, checks that it arrived
in one piece, installs it, and starts again. You can also look yourself: 3DS menu, Journal, **Look for Updates**.

- The game looks at most once an hour, in the main menu (and while you play, if the Sonic Gear is on ONLINE), and only if the 3DS is in a Wi-Fi network. It loads
  one small file from this project's GitHub page and sends nothing about you or your 3DS. Nothing gets installed without your OK.
- Each new build is announced once, also when a friend with the Sonic Gear has it already: consoles tell each other which build they have.
- Don't want that? Options, 3DS Updates, **Look for Updates**: Off. Looking yourself still works.
- The download needs about 35 MB of free space on the SD card. Saves, settings and mods aren't touched. If something goes wrong on the way,
  the version you have stays installed.
- With the `.3dsx`, the file gets replaced, and you start the game again from the Homebrew Launcher.
- Universal-Updater doesn't notice updates made this way, so it may still offer you one you already have. That's harmless.

## Controls

| 3DS | In the game |
|---|---|
| Circle Pad / D-Pad | Move |
| A, B, X, Y | Jump (all of them); in menus A confirms and B goes back |
| START | Pause / start |
| SELECT | Back |
| L / ZL, R / ZR | L and R |


## The bottom screen

While you play, the bottom screen shows:

- **The controls** on the left.
- **SAVE STATE / LOAD STATE** buttons. Tap them in a level to save your exact position and load it again later.
  Each save file has its own save state; the box below the buttons says whether the current one has a state.
  Save states only work in levels, not in menus, and not during the Chaos Challenge.
- **The clock and the battery** in the title bar (a lightning bolt shows while charging).
- **STATS** in the top right: performance numbers for test builds. Tap anywhere to go back.


## The 3DS menu

The main menu has a **3DS** entry (it can be hidden in Options → System). There you can spend the
**Play Coins** you earn by walking with your 3DS (up to 10 a day) on:

- **Themes** for the bottom screen. **Time of Day** (free) follows the 3DS clock: Aurora in the morning, Blue by day,
  Sunset Glow in the evening and Starry Night after dark, using the themes you own.
  **Night Mode** (free) gives both screens warmer colors, like a night light: off, after dark (8 pm to 6 am) or always.
- **Your own pictures** as themes, for free: put 320 × 240 PNG pictures into `sdmc:/3ds/sonic3air/themes/`.
  The `README.txt` and `template.png` there show where the buttons and panels go.
- **Your own mod browser music**, for free: put a song as `menu.ogg` (Ogg Vorbis) into `sdmc:/3ds/sonic3air/music/`, a folder you
  create yourself. It plays while you browse mods on GameBanana, instead of the song that comes with the port (made by celi).
- **Secrets** that you'd otherwise unlock by playing.
- **Starting shields** (10 Play Coins for three): you get one when an act or a new life starts and you have none. Only those you
  really get are used up, and you can choose the kind any time. Bought it when it still lasted forever? Then you have 15.
- **Bonus boxes** (15 Play Coins, buy as many as you like, on the Shield tab): the same boxes stamp cards give, opened
  in the Journal for a shield or 50 rings at the start of your next act.
- **A new challenge** (10 Play Coins, any time, on the Challenge tab): swaps one of today's challenges you haven't
  beaten yet for a different one of the same difficulty.

Play Coins are shared with the rest of the 3DS (StreetPass Mii Plaza and other games use them too).
What you bought and chose is saved in `savedata/3ds_shop.txt`.

The **Journal** tab keeps a stamp card: one stamp for each day you play (the days don't have to be in a row),
with the notification light glowing pink for it. Every full card of 7 stamps brings a **postcard** for the album
there: views of the zones (the first 14 are one from each zone, 50 in all) and funny ones, some with bosses in their
arenas, drawn from your own ROM (71 postcards in all). Select the album and press A to look closer; the first time
you open the Journal, a welcome postcard drops in. Each card also brings a little **medal** next to the clock on the
bottom screen, a **voucher** (10 Play Coins off your next purchase in the 3DS menu, used by itself) and a **bonus box**:
open it in the Journal with a Fire, Lightning or Bubble Shield or 50 rings inside (just rings if you have a starting
shield), and you get it at the start of your next act in a normal game. **What's New** (in the Journal) lists what changed in each build, newest first; after an update, the main menu points
you there once. **Who made this** shows who's behind the game and this port. **Stats** shows your play time, days, Sonic's
steps (running around in the game), Play Coins spent, achievements, screenshots and postcards on one page. It's all saved in `savedata/3ds_journal.txt`.

**Swap Postcards** (in the Journal) trades copies of postcards with a friend nearby, by **local wireless** like Download
Play: no Internet needed, just wireless switched on and both consoles running this port. Pick the postcard you share with
Left / Right, then both of you press A there at about the same time (within a minute). The consoles find each other by
themselves, and each gets a copy of the other's postcard with their name on it ("From ..."). Swapped postcards go into
the album after your own and don't change how many you've collected from stamp cards. You can swap with the same person
once a day, like StreetPass. (Real StreetPass isn't supported: homebrew can't safely set up its own StreetPass box yet.)

**Swap Ghosts** (in Time Attack) works the same way: you and a friend nearby both pick an act and a character you have a
time for, choose Swap Ghosts and press A. Each of you gets the other's best run there (the two don't have to be the same
act), and the menu jumps to it. From then on your friend runs along as a blue ghost with their name above it whenever you
play that act with that character, and the results tell you whether you beat them. Friends' times are listed below yours
and never take one of your five places. Each act and character keeps the ghosts of the last three friends, each one's
fastest. They're off if you've switched ghosts off in the options.

The **Challenge** tab has **Doctor Robotnik's Daily Challenge**: three new challenges every day (easy, medium and hard),
in zones you've already reached. They count in a normal game and in Act Select.

- **What they ask for:** collecting rings in a zone, destroying badniks, finishing an act in time, without a hit or as
  Tails or Knuckles, earning an extra life, finding a bonus stage, scoring points, getting all three elemental shields in
  one act, getting through Hydrocity without running low on air, breaking monitors, using moves (spindashes, and the drop
  dash, Super Peel-Out, insta-shield or Knuckles' glide only if you have them switched on), going Super (once you've had
  all the emeralds), popping Carnival Night's balloons, or turning the lights back on in Sandopolis 2.
- **Outrun your shadow** (a hard one): in that act a gray copy of you with a red trail runs your exact way 2.5 seconds
  behind, catching up to 1.5 seconds. He only sets off once you do, waits during cutscenes, fades away in boss fights and
  is gone for good once the boss is beaten. His touch is a hit, and loses that try. But Sonic's insta-shield or shield
  moves, Knuckles' glide, invincibility or Super knock him back further behind (hurt, like you losing rings), and then he
  catches up again.
- **Robotnik and your medal:** Robotnik (drawn from your ROM, in his Egg Mobile, in front of a Death Egg hall) taunts you
  about each challenge and laughs at you (shaking, squashing and stretching with each hop), jumps out to stomp mad (with
  dust flying) once one is beaten, and sulks when you've beaten them all. Every beaten challenge gives XP to your
  **Robotnik medal** (10, 20 or 30). Its first level takes 50 XP, each one after that 10 more (up to 150), and every
  level gives you a voucher.
- **Medal ranks:** its metal goes bronze (levels 1-4), silver (5-9), gold (10-14), diamond (15-19), platinum (20-25) and
  emerald (26 on), with a new rank every two levels up to "Robotnik's Nightmare". Past that it never stops: the rank
  gets numbered (II, III, ...), sparkles circle the medal (one more each level) and stars appear on its ribbon (one
  every 5 levels, changing color every three).
- **Extra challenges:** at level 10 an **Expert** challenge (40 XP) joins the daily ones, and at level 20
  **Robotnik's Special** (50 XP). In Robotnik's Special, your shadow starts 2 seconds behind and his touch is the end.
- **Team Challenge** (optional): three big goals for you and a friend, just for today, like 150 badniks or 8,000 of
  Sonic's steps. Both of you press A on it at about the same time to team up over local wireless (no Internet needed),
  then each plays on their own, in a normal game or Act Select: what you both do counts together. While you're near each other
  with the Sonic Gear on, your progress is shared by itself. Each of you has to do at least a quarter of a goal. A goal gives both of you 100 XP and a voucher,
  and all three another 200 XP and a **bonus box**. You can be in one team a day; at midnight it's over, reached or not,
  so meet before that. Both consoles need the right date.
- **Pinning:** press A on a challenge to pin it. It then shows on the main menu and in the pause menu (bottom left) with your progress, until
  it's beaten. The notification light glows red when you beat one.
- **New Challenge:** don't fancy one? Pick it with Left / Right on "New Challenge" and swap it for a different kind of
  challenge of the same difficulty, for 10 Play Coins (a voucher works too). Beaten ones can't be swapped, and the next
  day brings new challenges as usual.
- **Chaos Challenge:** one act a day, the same for everyone, with three rules turned upside down: one about how you move,
  one that's out to get you and one that's plain madness. Pick a character with Left / Right on its card and press A.
  Try as often as you like (lives don't run out); checkpoints work as usual. Reach the end of the act for 100 XP and a
  Robotnik voucher, then the next one comes tomorrow. Once it's beaten, SELECT takes you straight back to the Challenge
  tab. Save states are switched off while it's running. About every 12 days, it's a **Super** challenge: five rules at
  once, three of them dangers, for 400 XP and three vouchers. What can turn up:

  | Moving | Danger | Madness |
  |---|---|---|
  | **Moon Gravity**: big, floaty jumps | **One Hit**: rings won't save you | **Upside Down**: the world on its head |
  | **Turbo**: twice as fast | **Egg Robo Swarm**: one after the other, all act long | **Mirror World**: right is the new left |
  | **Slippery Floors**: everything is ice | **Shadow Hunt**: your shadow chases you | **Wrong Way**: left and right change places |
  | **Stormy Winds**: gusts carry you off in the air | **Ring Timer**: your rings run out; with none left, you have 10 seconds to find one | **Disco**: colored lights |
  | **Hiccups**: jumps out of nowhere | **Robotnik's Toybox**: see below | **Lights Out**: only a circle of light around you |
  | **Rubber Soles**: bounces off the ground; hold jump to keep going, or down to stop | **Loose Bumpers**: float in and bounce you around | **Seasick**: the whole world sways |
  | **Sugar Rush**: keeps running by himself; hold down to stay put | **Hot Floor**: stand still for three seconds, and it burns | **Chaos Roulette**: another rule every 15 seconds |
  | **Flap Flap**: jump again in the air, again and again, each time a bit weaker | **Where There's Smoke**: Lava Reef's Toxomisters on their poles. Their smoke slows you down and pinches your rings; shake it off by pressing left and right, or don't get near it (rolling and bubble shields keep it off) | **Too Close**: the camera moves in |
  | **Cannonball**: rolling gets faster and faster | **High Stakes**: the act only counts if you have 100 rings at once. The slot machine takes half your rings for each spin (L), and in boss fights it's free | **He's Just There**: Robotnik follows you to the music of Carnival Night. He won't do a thing |
  | | | **Robotnik Reacts**: he watches live from the window of his Lava Reef machine and comments on everything. Now and then he presses a button: he throws something, turns on lights or a fan, comes closer, takes a photo, scares you or gives you 10 rings. During bosses he's busy |
  | | **Timber!**: Mushroom Hill's Hey Ho comes along with his axe. Jump or roll into him, best while he winds up; three hits beat him | |
  | | **Bowling Night**: Launch Base's Death Ball machine drops iron balls. Roll into one to send it back up | |
  | | **Heat Arms**: Lava Reef's boss. Two of them shoot from the ends of the screen, then the big one reaches for you out of the ground. Move when it rumbles, and hit it once it's closed | |

  Beating one of these three brings 10 rings and some peace. They take turns, and they stay out of boss fights.

  In **Robotnik's Toybox** he flies along in his Egg Mobile and throws the items from Sonic 3's Competition mode at you:
  bombs, banana peels, springs, slow shoes (and, by mistake, speed shoes). Jump into him to chase him off for a while; he
  drops speed shoes when you do. He stays out of boss fights.

  In Super and Doom challenges, giant rings give 25 rings instead of leading to a special stage. With 100 rings, you can
  go Super (the usual button in the air); there's no Hyper form.
- **Chaos Emeralds:** another way to go Super, without the Blue Spheres. Every Chaos Challenge you beat brings a Chaos
  Emerald, except for Super ones, which are about the XP, and Doom (wins from before count too). With seven, choose one of your Data
  Select saves with Left / Right on the card and press A: it gets all the Chaos Emeralds it's missing, and everything else
  in it stays as it is. The next seven can go into another save.
- **Super Emeralds:** only a Doom Challenge brings one. It can go into a save that has handed in all seven Chaos Emeralds at
  Hidden Palace (through a giant ring, from Mushroom Hill on), and it's one special stage less to do there. Other saves
  aren't offered: with a Super Emerald in it, a save can't go Super again until it has all seven.
- **Ring Rush:** opens once 5,000 rings have gone into the Ring Bank, all in all. (A notice at the top right tells you, as it does for other new things to have or to buy.) Three golden acts in a row, full of rings, and the
  clock runs backwards. Reach the giant ring in each one before the time is up; the seconds left turn into rings.
  Pick a character with Left / Right on its card and press A. As often as you like, and there are no save states in it.
  - In the giant ring, a **wheel of prizes** turns: 10 to 200 rings, or the time bonus once more. A, B, X or Y skips the turning. A **perfect jump**
    (through the middle of the ring, in the air) doubles the prize, and in the last act, where the ring shines in the emeralds' colors, all prizes are doubled.
  - Star posts on the way give 15 more seconds, badniks 10 rings, big rings 10 and giant rings 50. A hit costs up to 32 rings, losing a life half of them.
  - The **flashing rings** start something for ten seconds: Ring Rain, a Ring Magnet, Double Rings, or Golden Shoes that leave a trail of rings.
  - Your best rush of the day goes into the Ring Bank, ring for ring: a better one later that day pays the difference.
  - **Golden Vaults:** about every other rush has one, and rarely it's nothing but vaults. A vault is built anew each time, from 16 usual
    and 10 rare, crazy kinds of rooms (pictures made of rings, a tower, a giant fall...), in yellow gold, rose gold, white gold or emerald.
    Some have a twist: Moon Gravity, a Ring Storm, or Rainbow Gold. The game walks through each one before you do, so there's always a way to the gate.
- **Robotnik's Quiz:** ten questions about the game each day, the same for everyone, with Robotnik as the host. Choose an answer with the
  Circle Pad or D-Pad and **A**. Being fast brings more points. There are two jokers for each show: **Y** takes away two wrong answers, and **X** asks
  Tails (who isn't always right). You can leave with **B** and go on later the same day. Each right answer is worth 5 XP and
  10 rings for the Ring Bank, and all ten bring 25 XP more and a voucher. The endless show (Left / Right) goes on until the
  third mistake, just for the record. Saved in `savedata/3ds_quiz.txt`. You play as whoever is chosen for the Chaos Challenge.
- **Eggspionage** (3DS menu, MODES; an idea by celi): six to twenty of you aboard Robotnik's airship, one to four of them spies in disguise.
  You're one of them, the others are CPUs or friends. In the lobby you choose Sonic's friends, badniks or both, who you are, how many, and your part (or a surprise).
  Walk with the Circle Pad or the D-Pad, jump with **A** (also up to the ledges), do something with **X**; Up on a red spring and Down on a trapdoor
  lead to the other deck. The bottom screen has the map with your jobs. It shows where you've been, and everybody's head where you saw them last, with
  an arrow for where they went. A job opens its little game there: play it with the stylus or the buttons, **B** stops.
  The crew wins by finishing all jobs or by throwing all spies off the ship.
  Spies lock somebody up with **Y**, turn off the lights with **L**, overheat the engine with **R**, use the vents with **X**, and have secret jobs (red
  crosses on the map); they win when there are as many of them as of the others, when nobody fixes the engine, or when all secret jobs are done.
  The **SABOTAGE** button on the bottom screen has the rest: cut the radio (no map, no job list, no vitals) or shut the doors of a room. While you do a job, you
  only see the job, so somebody may well sneak up on you. The panel on the wall (vitals) tells who's still free.
  With **special roles** (can be turned off in the lobby), some of you can do more, with **Y** or **SELECT**; the game tells you how when the round starts. Lots of them
  are inspired by [Town of Us](https://github.com/eDonnes124/Town-Of-Us-R), a mod for Among Us.
  The crew: Engineer, Medic, Noisemaker, Sheriff, Veteran, Tracker, Swapper, Detective, Scientist, Guardian, Hunter, Vigilante. The spies: Morphling, Shapeshifter, Swooper, Phantom, Bomber,
  Escapist, Hypnotist, Janitor, Viper, Illusioner. On nobody's side: the Jester (wants to be thrown out) and the Glitch (wants to be the last one). On top of that, somebody
  can be a Lover, Bait, Giant, Mini, Shy, a Tiebreaker, have a sixth sense, or call a meeting from anywhere (Button Barry).
  The **Illusioner** (an idea by celi) makes you see somebody who isn't there. **L** chooses what, **SELECT** does it: a *chaser* looks like somebody close by, runs after somebody else and dazes them
  for a moment; an *alibi* looks like the Illusioner and "works" at a place marked before, while the real one is far away; a *runaway* looks like somebody they've met and flees into a vent.
  Illusions can be found out: they don't show up on the cameras, leave no tracks in the snow, aren't in the machines' log, and sometimes flicker. Reach for one and it's gone. Detectives see it best.
  Rarely, a visitor drops in whom nobody has invited. His name is Wawario. He chooses somebody, and then he does something to them.
  CPU spies pretend to work like everybody else, take breaks, look at the cameras, and help with repairs when somebody's watching.
  A single sentence hardly ever gives them away: look at who was where, and who really got caught lying.
  In about one of five rounds, one of the CPU spies is Robotnik himself.
  Report a capsule with **X**, or press the red button in the Dining Hall, and everybody meets. The bottom screen then has your notes (who you saw, where
  and when) and the page with things to say: tap one, or use the D-Pad and **A**. The four questions at the bottom of it are for everybody. **SELECT** goes from one page to the other. If somebody asks you
  something, there are answers taken from your own notes; the others go on talking meanwhile. **START** votes: tap somebody and THROW OUT, or NOBODY
  (or D-Pad and **A**). What fits best is at the top of each list, and **More...** opens the rest. If somebody accuses somebody else, you can step in. The notes also show where everybody said they were: red if
  that doesn't fit what you've seen. **ROLE** on the bottom screen tells who you are. The hearts show how much each of them trusts you. If somebody innocent gets thrown out, whoever had that idea loses a lot of trust.
  Whoever's out goes on as a Flicky: the crew can still do their jobs, and spies can still turn off the lights and overheat the engine. The first three wins of a day bring rings for the Ring Bank.
  - **With friends nearby:** up to six 3DSes on one ship, and CPUs play the others. In the lobby, one of you sets "Playing" to "Open a ship" and presses
    **A**, the others choose "Join a ship". Everybody picks a character, and the captain picks the rest (also if all of you are spies together) and starts with **A**. Friends have light blue names.
    All of you need the very same build. If somebody leaves or loses the connection, a CPU takes over, and if it's the captain, everybody goes on alone from there.
  Saved in `savedata/3ds_eggspionage.txt`.
  Every round brings XP, and new levels unlock hats for whoever you play as (**Y** in the lobby: the wardrobe). Everybody you play with sees them.
- **Secret Goal** (3DS menu, MODES): a goal is hidden in each of three acts from three different zones. The bottom screen shows
  a photo of the place, very blurry at first. Every 22 seconds it gets sharper, and right away with a star post or one of the act's
  giant rings. HOW HOT it is (from FREEZING to BURNING HOT) stands on the top screen, a thermometer shows it more exactly, and close
  to it a detector beeps faster and faster. The goal appears once you're nearly there: jump in! Its prize wheel brings rings, and
  finding it within one or two minutes three or two stars. After two and a half minutes it moves somewhere else. "BACK TO THE START"
  and "HIDE IT AGAIN" on the bottom screen help if you went too far. The first three hunts of a day bring rings to the bank and XP.
  All places can be reached by the character you chose. **Together**: it's also the last choice of a co-op invitation (Sonic Gear,
  one back from the first act). Both look for the same goal, a second row of dots shows how close the other one is, and it's found
  for both as soon as one of them finds it.
- **Hide and Seek** (3DS menu, MODES, or "The game" in Eggspionage's lobby): on the same maps, for six to twenty. The seekers can't see anything for 25 seconds.
  With **X** you hide behind something, with **Y** you turn into something and can creep around as it. Things don't walk, so don't let anybody see that!
  Seekers look behind things with **X**, and only have to touch whoever runs around. Close to somebody hidden, they hear a heartbeat. Now and then
  everybody makes a noise, shown as rings on the seekers' map. Teasing them with **L** does that as well, for more XP. Whoever gets found seeks, too.
  Those who are still hidden at the end win. The first seekers win if they find half of the others, and whoever gets found can still win by finding two others. It brings XP for the same levels and hats.
- **Hide and Seek: Zones** (3DS menu, MODES): against up to eleven CPU players, or with friends, inside real zones with their real physics: 44 places in the game's
  own acts, or any act the Act Machine builds. Those who hide turn into something that belongs there (pick it on the bottom screen, and press **Y**) and stand still.
  The rules for winning are the same as in the other Hide and Seek.
  With friends, up to six of you, over local wireless: go to **Hide and Seek** (the other entry), set "Playing" to **Open a ship** and press **A**, then change "Where" until it says
  **Zones**: any zone, a certain one, or a new act from the Act Machine. The others choose **Join a ship**. Everybody needs the same build. Pausing doesn't stop the round for the others,
  whoever leaves becomes a CPU player, and the captain (who opened the ship) starts the next round.
- **Robotnik's Capsule Machine** (3DS menu, Journal): something to do with all those vouchers. One voucher turns the crank of the gumball machine
  once (**A**), ten of them do it ten times (**X**), and each capsule has a little figure in it. There are 48: all the badniks and the cast, on four
  shelves (**Y**). Some are rare, and any of them can be a golden one. Doubles are paid back in rings, there are never more than three of them in a
  row while something's still missing, and every eighth new figure brings a bonus box. All of them are worth 5,000 rings and 1,000 XP, all of them in gold
  20,000 rings. Saved in `savedata/3ds_capsules.txt`.
- **Act Machine:** builds a new act each time, from the pieces of a real one: Mushroom Hill, Sandopolis, IceCap, Carnival Night, Marble Garden,
  Lava Reef, Flying Battery, Death Egg, Robotnikland, his own theme park, or one of two zones that are made just for this port: Frostpine, a snowy forest and an ice cave, and Chimewood, a garden
  made of instruments with piano keys as its ground, and the inside of a giant music box. The ground and the instruments there can be played.
  Watch out for the **marching band** there (an idea by celi): whoever carries the baton tells three small badnik copies of the crew when to play, and each instrument attacks in its own way.
  One more zone shows up in the list as "?????" until you've met its owner. Left / Right picks the zone, or leaves it to the machine. Each zone has its own way of building: rolling hills with mushrooms,
  steep ice with towers, a carnival on several floors... There are up to three routes above each other, with springs, stairs and bridges to get up and
  gaps to fall down. Some acts of IceCap and Carnival Night are partly under water, with air bubbles on the ground. Routes split and meet, a few things from other zones turn up in each act (vines, bouncy mushrooms, balloons, bumpers, spiked
  balls, mines, flames, logs, mortars, parachute bombs, lightning, arrows, ice, fireballs, fans), sometimes with the background of another zone, and some walls hide a hall with monitors. Look for caves, too: a glimmer in the wall means that somebody hides in there. Each act has a name of its own, and a goal sign at the end. The game makes sure there's always a way through.
  Flying Battery is different from all the others: it's built from about 220 real rooms, corridors, staircases and shafts of the airship, with the doors, lifts, magnets and chains that belong there.
  They're joined into a new route each time, some acts are mirrored, and every side path leads to a reward or back to the main route.
  Any song of the game can play there, and six that were made for this port: Pressworks, Hauntville, Ironkeep, Lucky Grove, Skyline, and celi's arrangement of Sweet Mountain (from Sonic Colors, by SEGA).
  The acts under water usually play an arrangement of Deep Sea Zone, Act 2 from Sonic Robo Blast 2 (Sonic Team Junior).
  A big stone head with a bulging eye in a wall? Three hits, and it opens the way. And not every pit is bottomless: follow the rings.
  Each act pays rings and XP, more with a better medal (C, B, A or S: be quick, collect rings, don't get hurt). The first one of the day pays twice, and
  every tenth one brings a Bonus Box. After the goal, **A** goes on with another act and **SELECT** goes back to the menu.
  - **Full Zone:** act 1 and act 2 of the same place, with one of ten rides in between (a cannon, the Tornado, a rocket that lifts off and crashes in the next act, a geyser, Robotnik's taxi...) and a boss at
    the end. The machine makes it up: an Egg Mobile with two out of eight weapons and 8 hits or more, or sometimes Hey Ho, the Death Ball machine or the Heat Arms.
    There's a medal to collect for each of the nine zones, 500 to 1,500 rings, and a voucher once a day.
  - **The Gauntlet:** act after act with three lives, each in another zone. Every second one has a boss (they get tougher), from the third on
    there's a rule of the Chaos Challenge in each, and from the fifth on two. The more in a row, the more it pays, also if you leave with **SELECT**
    after an act. Three or more bring vouchers once a day.
  - Many bosses are one of **Robotnik's big machines**, and each one brings its own arena: the **Egg Driller** (digs through the floor and gets
    stuck), the **Egg Freezer** (slippery ice, and fog that freezes you: mash the buttons), the **Egg Geyser** (jump off the top of the water to
    reach him), the **Egg Thunder** (the floor's lights warn of the current; spin into the green ball to send it back), the **Egg Champion**
    (Big Arms in a boxing ring, with rocket fists and ropes to bounce off) and the **Egg Fortress** (as in Lava Reef: he stands
    in the lava, everything drifts towards him, so hop from rock to rock, and his own mines are what hits him). Once they've lost a third of their health, they get faster.
  - Two bosses get along without Robotnik: Sandopolis' **Guardian** (hit him on the head and he slides away as a rock) and Ice Cap's **Big Icedus** (stay
    away from him while the snowballs circle around him, and hit him once he has none left). Each of them has a few silly variants. And a **circus** is on tour.
  - Every third boss of the Gauntlet is **Mecha Sonic** (see below).
  - Whoever loses against a boss starts again right in front of it. All of it is saved in `savedata/3ds_machine.txt`.
- **Mecha Sonic:** a boss fight in two parts, with a song made by celi. First he homes in, bounces, drop dashes, spin dashes and slides: hit him
  six times while he isn't rolled up. Then the Master Emerald makes him Super Mecha Sonic, with jet dashes, energy orbs, rings that fly off in
  all directions, and dives. Nothing hurts him until the power bar below his name is empty, so dodge until he runs out of it, and hit him
  before he's charged again. His ball and his charges hurt you even if you're rolled up, and he aims where you jump. If you lose in the second part, that's where you go on. A win pays 1,000 to 3,000 rings (the faster, the more),
  the first one a Bonus Box, and there's a voucher once a day.
- **Norbert** *(spoiler!)*: a secret character, Sonic's cousin from accounting. He sometimes takes your place when Robotnik or a friend sends a
  **Switcheroo**, for the rest of the act or until you lose a life. Finish an act as him, and his card appears here: with **RUNS FOR SONIC**, he
  plays whenever it would be Sonic in the normal acts (not in races, co-op, Ring Rush or Time Attack). He gets a stitch from running, trips over his shoelaces, is allergic to
  rings (the sneeze blows badniks away), and his spin dash sometimes goes the wrong way. **A** in the air is a belly flop, and holding **Down** near a badnik
  *audits* it: denied, +5 rings. He keeps 10% of your rings at each star post, and pays them into your Ring Bank threefold at the goal. All of his
  pictures are made from Sonic's while the game runs. He leaves characters from the Standalone Characters Framework and from extra slots alone.
- **Challenge Calendar:** shows which Chaos Challenge comes on which day, up to a year ahead, and the ones you've beaten. D-Pad for the day,
  **L** / **R** for the month, **A** on today to go to the challenge. The next Doom day is also on the card.
- **Extra characters:** with the Extra Character Framework from GameBanana and characters for it (like Mighty, Ray or Amy) turned on, you can pick
  them with Left / Right for the Chaos Challenge and Ring Rush. They defend the vaults of the Ring Bank, too, if you've played as them last.
  Friends nearby see the name and a face in the right colors, also without the mod. In a live race, tap SONIC again to pick one of them:
  a friend with the same character sees the real one, others see Sonic in its colors.
- **Faces of characters from mods:** Amy, Mighty, Ray, Cream, Rouge, Metal Sonic, Mecha Sonic, Fang, Eggman, Shadow, Silver, Blaze, Espio and Vector have
  faces of their own in the Sonic Gear, for the emotes, too. They're recognized by the name in the mod, and friends see them without having the mod.
  Others get the mod's own icon where the mod is installed, and Sonic's face in their colors elsewhere. This works with the Extra Character Framework, the Standalone Characters Framework and MISC mods.
- **Holidays:** on some days, the Chaos Challenge is a party, with a rule that's only there on that day:
  - **Christmas** (December 24 and 25), in IceCap: it's snowing, and Santa Robotnik flies over the act. His presents have
    rings, a shield, speed shoes or invincibility in them, but there's coal as well. Jump into him, and he drops the lot.
  - **New Year** (December 31 and January 1), in Carnival Night: rockets take off, and you can ride them. They burst into
    stars worth 5 rings and sparks that hurt.
  - **Valentine's Day** (February 14), in Marble Garden: hearts rise, 5 rings each. The broken ones follow you: jump on them.
  - **Easter** (Sunday and Monday), in Mushroom Hill and Angel Island: catch the painted eggs before they roll away. A golden
    one brings a shield as well, a rotten one makes you slow.
  - **Sonic's birthday** (June 23), in Hydrocity: chili dogs on balloons, and every fifth one is so hot that you're
    invincible. Get away from the cakes when they tick.
  - **Halloween** (October 31), in Mushroom Hill by moonlight: smash the rolling pumpkins. It's trick or treat: candy, a
    shield, speed shoes, invincibility, or a spiked badnik jumps out. Don't jump on that one, roll into it.

  Holidays are easier than Super challenges and bring more: 500 XP, five vouchers, a Chaos Emerald and a bonus box. You
  start each try with 20 rings, and 50 are enough to go Super. A Doom day never falls on a holiday; it comes right after.
- **Doom Practice:** a Doom Challenge (see below) at any time, in the act you choose, in a random one, or only the escape.
  There's nothing to win, and it doesn't count as a try. You play as whoever is chosen for the Chaos Challenge.
- **Doom Challenge:** about once a month, the Chaos Challenge is DOOM. An alarm, a blood-red sky, Big Arms' theme, and
  attacks that take turns, each with a warning. Survive one without getting hurt for 10 rings. They stop for boss fights.
  Mecha Sonic and the twins are always there, plus four of the others. In acts with a wild song of their own (Hydrocity 2, Flying
  Battery, Launch Base, Lava Reef 1, Death Egg), that one sometimes keeps playing instead:

  | Attack | What to do |
  |---|---|
  | **Mecha Hunt**: Mecha Sonic drops in, again and again | Jump or roll into him, three times |
  | **Evil Twins**: two clones follow your every step | Keep moving, and don't run back into them. Jumping or rolling into one knocks both away, out cold for two seconds |
  | **Death Ray**: Red Eye hovers in, aims a red line at you, locks and fires | Get away from the line once it blinks, or jump into Red Eye: that knocks it away, and there's no beam that time |
  | **Meteor Shower**: from the sky, or rocks from the ceiling | Watch for the marks; jumping or rolling smashes them |
  | **Shy Ghosts**: up to three, from both sides | Look at them: they only come closer behind your back |
  | **Earthquakes**: three shocks | JUMP! On the ground they trip you and cost 10 rings |
  | **Broken Reality**: the world flips for five seconds | Stay calm |
  | **Ring Tax**: Robotnik hovers over you and takes your rings | Jump into him to get them back, and 10 more |
  | **Bad Company**: Hey Ho, the Death Ball machine or Heat Arms' hand, another one each time | Hit them, or keep moving |

  Beating the act isn't the end: the Death Egg's beam pulls you up through the clouds and aboard (jump or START skips
  the flight). It's about to explode, and you have 80 seconds to get out through the
  **Escape Zone**, with a wall of fire that is never far behind you and gets closer and closer. There are five ways out:
  past the reactors, through the turbine halls, the lift shafts, the tunnels or the hangar, another one each month (and a
  new one each time in Doom Practice). If you don't make it, only the escape starts again, also if you come back to it
  later that day. Get out for 666 XP, six vouchers and a Super Emerald. In Doom, being Super takes two rings a second, and it's not
  possible in the escape.

Two surprises can also turn up while you play. Both are set on the Challenge tab:

- **Shadow Ambush** (off, 1% of acts - the default -, 5%, 25% or every act): a WARNING with an alarm, then the Doomsday
  music, and your shadow chases you for the rest of the act (not in bonus stages or Doomsday). Giant rings and the bonus
  stage stars over checkpoints stay out of reach while he's there. Reach the end of the act for a Robotnik voucher.
- **Egg Robo Patrols** (off by default, rare, sometimes or often) send Sky Sanctuary's Egg Robos into the other zones.
  One flies in, takes a clear spot at your height, waits a moment, charges its laser gun (blinking) and fires when no
  wall is in between, aimed at where you're running to (a little up or down too). Three shots, then it flies off. Jump,
  roll or spindash into one to pop it like a badnik; an elemental shield bounces the laser off.
  - **Red Eye** guards every act: the Death Egg's first boss (as it is after breaking out of its pillar, in its own chrome
    colors), as a security camera with a post of its own somewhere along the way, a different one each time, several
    screens away from you and from star posts. It sweeps to and fro there, its eye following you. Get right below it and the alarm goes off: it flashes red with anger, its nozzle
    glows for a second, and it fires its laser straight down (following you slowly, so keep running) while two Egg Robos
    fly in from both sides. Then it goes back to its post and keeps watching. It can be destroyed too, if you get up there four times (but not before it
    has fired once: until then, you bounce off its armor and wake it up);
    like a badnik, it's back if you lose a life.
  - **Mecha Sonic** leads the squad: when Red Eye sounds the alarm, he drops in, rolled up, somewhere you were a moment
    ago, unfolds and comes after you, rolling along your own way a bit faster than you ran it. Now and then he stops,
    revs a spindash and lunges. Touching him hurts, unless you jump or roll into him: three hits and he's beaten, like a
    boss (1000 points), and his Egg Robos retreat. Hitting him mid-lunge only bounces you off. While he's around, he calls
    in more Egg Robos; after 40 seconds he gives up and jumps off. Once beaten, he stays away for the rest of the act.

Saved in `savedata/3ds_challenges.txt` (the Team Challenge in `savedata/3ds_team.txt`, the Chaos Challenge in
`savedata/3ds_chaos.txt`).

The **Friends** tab shows friends nearby and what they're doing, like "Playing Hydrocity 1 as Tails", by local wireless (no
Internet needed).

- **While the tab is open**, your 3DS looks for others all the time, and they can see you too. Someone waiting to swap ghosts
  or looking for a team partner shows up as well: press A on a friend who has the tab open to team up.
- **Visible while playing** (off by default) also tells friends what you're playing, wherever you are in the game. **LIVE**
  keeps the wireless on all the time: friends, emotes and gifts show up within seconds, but it uses more battery. **SAVER**
  only switches it on for about 20 seconds every 2 minutes, by the 3DS's clock. If your clocks are
  more than a few seconds apart, open the Friends tab once near each other: the consoles then get in step by themselves.
  It pauses while the Mods menu is open or the game is online, as the Internet needs the wireless for itself.
- **Your nickname** is what friends see in the list, swaps and teams, and how the game greets you: your 3DS's name, or
  one you type in there (up to 12 letters, digits or signs). Leave it empty to go back to your 3DS's name.

**The Sonic Gear** is the same on the touch screen, in the menus and while you play: tap the radar next to "CONTROLS". Its home
screen has three flowers of hexagons, with FLICKBOOK, the ring bank and EXTRAS below. EXTRAS has the radar, the radio, the photos, eight color themes and REPORT A BUG.
The button at the bottom shows how the Gear looks for friends; tap it to switch between OFF, SAVER, LIVE and ONLINE.

- **Mean Melon Machine** (MODES tab): Robotnik drops badniks in glass balls into a tank. Two of the same kind become the next larger one, from the Flicky up to
  Robotnik himself. **Left / Right** to aim, **A** to drop, **X** to kick the machine (three times per tank), **B** for a break. It's over once somebody sticks out at the
  top for three seconds. A tank you leave waits for you, and the first Robotnik of each day pays a voucher. Inspired by Suika Game (by Aladdin X), with own code,
  and everybody in the balls comes from your ROM. Saved in `savedata/3ds_melon.txt`.
- **Title Match** (MODES tab, called "???" until you've won it): three rounds of boxing against Wawario. It shows up once you've met him, with a riddle on the door, and opens once you've beaten him as the boss of three
  different zones (a toast counts them). It begins with an intro, which can only be skipped after you've seen it once. **Left / Right** to dodge, **Down** to duck, hold **L / R** to block, **A** and **Y** (or **B**) to punch, with **Up** for his face. Hitting him right when it goes
  "ping" gives a ring, and **X** turns that into a big punch. **START** for a break. After a knockout you can go on with the same round. The first win of each day pays a voucher, and
  from round 2 on he also leans aside (catch him with a quick punch on that side) and charges three quick punches (dodge away from the glowing glove, they can't be blocked), and after his bar is empty in the last round, he throws everything at once: dodge all nine, then bat the
  huge bowling ball back three times. Winning once unlocks a prank: 90 seconds in the ring for a friend (both need build 179 or newer). Saved in `savedata/3ds_boxing.txt`. The mood is inspired by Punch-Out!! (Nintendo)
  and by a fight in Deltarune (Toby Fox); rules, pictures and lines are the port's own, and Sonic, Tails and Knuckles come from your ROM.
- **FLICKBOOK** (an idea by celi): a small social network for you and the crew. It works without internet: everybody in it lives on your 3DS: Sonic, Tails, Knuckles,
  Robotnik and the others write posts, comment, like, dislike and argue on their own, also while you're away.
  - **WRITE** a post, a comment or a chat message: pick a sentence, tap the colored words to fill in the blanks (or RANDOM for a surprise), and add emojis. Posts can have a picture as well,
    of a zone or one of your own screenshots (L + R anywhere in the game), with a sticker on it.
  - **NEWS** tells you who has answered you, liked something of yours or written a message. The bell on the tab rings until you've had a look.
  - **Replies:** tap a comment to answer it. Whoever wrote it writes back, and they answer each other as well; replies are right below what they're for. Tap a face for that
    account's page.
  - **CHAT** with everyone: say hello, ask for a tip, gossip, or say sorry. They remember how you've treated them; the hearts on their pages show it.
  - Mind what you say about garlic.
  - Everything is saved in `savedata/3ds_flickbook.txt`, the photos of your posts in `savedata/flickbook`. Delete them to start over. Nothing of it is sent anywhere.
  - **Friends**: the crew writes the same posts on every 3DS (they follow the 3DS' clock, so set it right). What your friends post, like and comment shows up on
    yours while they're nearby with the Gear on (local wireless), or by friend code while you're both set to ONLINE. Nothing extra goes over the Internet for that: it
    travels in the small notes that the Gear sends anyway. It takes from a few seconds up to some minutes. Screenshots stay on your 3DS: friends see the post without them.
    You both need build 172 or newer. Set the Gear to OFF if you'd rather keep it to yourself.
- **Friends:** the radar and the list show who's nearby and what they're playing.
  - **Emotes:** tap one of the six faces, and it pops up on your friends' top screens.
  - **Gifts:** 10 rings, a shield or a buddy, who runs along for 3 minutes and jumps at badniks (Sonic, Tails, Knuckles or a
    character of a mod your friend has installed; needs b142 or newer). Tails brings it in the Tornado and drops it into your friend's act (not in Time Attack or
    the Chaos Challenge; it waits until they're in an act). One gift every 3 minutes for each friend.
  - **Pranks:** the first tap on one tells what it does, the second sends it. One a minute for each friend (three after the big ones). They wait until bosses and loops are over. **Call Robotnik** brings up a phone (its dialing sound is made by celi): tell him where
    your friend is, then choose what he does there: put a bounty on them, bomb them, lock them up (mash jump to break out), fire
    the Egg Ray or send the claw he took the Master Emerald with (mash jump, or he puts you in his jail). From b149 on, he also vacuums rings (you get them back),
    runs a speed trap, paints, sings, ties balloons to you, throws a disco, makes it snow, orders 40 pizzas, goes fishing or puts up statues of himself: OTHER IDEAS! shows more of them.
    From b160 on, he's also a coach (do what he shouts, or a ball comes flying), piles ice cream on your head, makes you invisible and forgets how to undo it,
    blows bubbles that lift you up (jump to pop them), finds the remote control of your game, or hatches chickens (they'll follow you anywhere).
    And sometimes, it isn't him who picks up. All of it can be dodged. **Banana Peels** make you slip, and with **Badnik Drop**, badniks come down on parachutes (those do take your rings if they get you). The fifth page has the mean ones (your friend needs b160 or newer): **Mixed Buttons** (left is right and up is down, on and off),
    **Fake Crash** (looks real for four seconds; nothing can happen to them meanwhile, and nothing's lost), **Hiccups** (water helps), **Lights Out** (find the switch, it glows), **Bee Swarm** (they sting whoever stands
    around; rolling scares them off) and **Scribbles** (a marker, all over the screen). Tap the phone to hang up. To not get any pranks, set **Pranks** on the Friends tab to NO THANKS,
    or to MAIN GAME ONLY to keep them out of the Act Machine (they wait until you're in a normal act). While you pick a prank, ON THE WAY shows the ones you've sent and how they're doing.
    The Surprise Trip sends them to a special or bonus stage, and afterwards back to where they were, with their rings and time.
    **Timber!**, **Strike!** and **Big Hand** send Hey Ho, the Death Ball machine and Heat Arms' hand, who only throw your friend around
    (or get beaten); your friend needs b139 or newer for these.
    The **Switcheroo** turns your friend into another character for 45 seconds, with all of the moves (or into somebody worse). The **Golden Switcheroo** on the same page
    lets you choose who it is, lasts 90 seconds and costs 20 Play Coins, even without the free one from the Ring Bank. If it can't get to your friend, or they're that
    character already, the next one is free. Your friend needs b159 or newer for it. **& Knuckles** sends Knuckles along,
    then more and more of him, and in the end the one from the Hidden Palace, who wants a fight: four hits beat him (from above while
    he glides, or right after he lands; he's ready for spin dashes), and he hands over 20 rings. Both need b142 or newer.
    Vines, springs and the 1000-ton weight only get those who stand around. The Surprise Trip's ring and the Banishment's hole can be dodged, with some luck. A
    **Out of Air** is the drowning countdown, on dry land as well. It never ends badly: at zero there's a honk, and new air for whoever really is under water.
    **Banishment** takes one minute (and can be sent to the same friend again after ten); then they're back where they were, or at a safe place close by.
    Robotnik has ideas of his own, too: about every 20 minutes of playing (in any mode), one of his pranks comes, and he can't help telling you it was him.
  - **ONLINE** does the same over the Internet, for friends who aren't nearby. Also when they're too far for the
    local wireless, which goes straight from one 3DS to the other: thick walls take a lot of its range. It needs a server (see below), and Wi-Fi set up in
    the 3DS's System Settings. Tap CODES on the FRIENDS page: there's your own friend code, and ADD A FRIEND for theirs. You only see each other once **both**
    have entered the other's code. Emotes, gifts, pranks, team challenges and raids work like by local wireless, only a few seconds
    slower. Live races and swapping ghosts need you to be near each other. The 3DS can't do local wireless and Internet at the same time,
    so while ONLINE is on, the friends next to you don't show up by themselves.
  - **The server** is a small letter box that anybody can run for free: see [online/README.md](online/README.md). To use another one than the
    game's own, put its web address into `savedata/3ds_online_server.txt`. Your friends need the same one.
  - **The round arrow** next to the radar starts the wireless over, if someone should be there but isn't, or if it says that something
    keeps the wireless busy.
  - Friends stay on the list for a day with what they did last, also after leaving the game.
  - **Nobody shows up?** The last line of the list tells what the radio did: how often it told about you (out), listened (in) and heard
    someone, and the last error, if there was one.
- **Race:** choose one of 19 acts and who you play, then invite a friend. Once they say yes, both games start the act at the same
  time, and you see each other as a ghost. The first one through wins. A race ends the game you're in, so save first. There are no
  save states in it, and lives and time don't run out. Knuckles has his own way through some acts.
- **Co-op:** switch RACE to CO-OP at the bottom left of the same page, choose an act and invite a friend. You play it at the same time, each on
  your own 3DS, and share one world: rings count for both, badniks, bosses and star posts are for both, and so is what's in a monitor if you're
  both near it (except for Robotnik). What's gone stays gone, also if one of you loses a try and starts again at the star post; only the monitors come back.
  - Besides the 19 acts there's the **Act Machine**, with a zone of your choice or a surprise: both 3DSes build the same new act. The last ones in the
    list are **full zones**: act 1, a ride, and act 2 with a boss. It has one health bar for both of you, and 11 hits.
  - **Hold SELECT** (or tap CATCH UP / TO THE GOAL) to get to the star post your friend has reached, or to the goal once they're there.
  - Everybody gets 100 rings for the Ring Bank and 10 XP for each act, 150 rings if you get there within 10 seconds of each other, and 50 if you
    were carried to the goal. Then **A** goes on with the next act, once both of you want to.
  - If the connection gets lost, you can finish the act alone. If your friend has mods that change the act, you're told, and nothing is shared.
  - Both need build b153 or newer, and the very same build for the Act Machine.
- **Bank:** the Ring Bank, Robotnik's vault on the Flying Battery. All rings you collect fall into its capsule as well, you don't have to do anything for it.
  When it's full, kick it three times: it pops open, and you get what's shown as the next prize. There are three color themes, five
  pranks, a bonus box and vouchers, the last of the eleven at 30,000 rings; after that, there's a bonus box or two vouchers every
  10,000. Friends nearby bring the rings they collect as well (up to 100 the first time, and 2,000 a day from each). They keep theirs.
  The bank also earns a few rings by itself each minute you play: one to three for each vault, one more at a vault's levels 2, 4, 7, 11 and so on, and one for the Savings Plan (a heist pays a lot more), and Robotnik pays 100 rings for each day you play, 50 more for each vault you bought
  and 10 for each upgrade of a vault.
  - **Upgrades:** the same rings also pay for new parts for the Gear. That takes nothing out of the capsule, and nothing away from the prizes.
    There's the **Badnik Radar** (300 rings), the **Egg Radio** (800), a **Savings Plan** that pays 50 rings each day you play (1,500), and for
    the radar a **Second Dish** for one more signal a day (2,500), a **Badnik Lure** for rare ones (4,000) and a **Gold Detector** (8,000).
  - **Vault Defense:** DEFEND, then the vault's own heist, starts a little game for the buttons: badniks sneak in from both sides, take rings out of the capsule and run.
    Jump on them, or roll into the ones with spikes, before they get out. You play as the character you have in the game (Sonic has his
    drop dash, Tails flies and dives with down, Knuckles glides), START pauses, and an act that's running waits until you're back. The bonus is two rings for
    each one saved, and 40 more if none is missing: 100 for a perfect first heist. A better try later that day pays the difference.
    Save half of the rings, and the robbers come back stronger: faster, more of them, more waves. Lose all, and they get careless.
    Each heist makes the bonus 10% bigger.
    The badniks do what they do in their zones. Some need more than a jump: a **Mega Chopper** bites, holds on and eats rings until you shake it off
    (left, right, left, right, or a spin dash), and **Toxomister's** gas makes you slow until you do the same. **Cluckoids** blow you away, and rings out of the capsule
    (duck, and you stay where you are), a **Rock'n** that plays dead can't be hurt (but a fast roll breaks through), and **Mushmeanies** lose their hat first.
    Most waves have something else going on: **bombs** that roll towards the capsule (spin into them, or pick one up with X or Y and throw it; next to the capsule, they make rings
    fly out that you can catch), a **claw** that takes rings from above (once it's hit, it goes after you and drops: get it while it's on the floor), **moles** who dig their way in (jump on the
    mound before they come out) and **power cuts** (jump into three switches, one after the other; the gadgets don't work until then, and the robbers get a shock after that).
    A job well done is 1,000 points and up to two rings. In the first heist, in most others and in every heist of the day, there's also a **getaway**: an Egg Robo takes off with Robotnik's
    Egg Mobile and twelve rings, and you run after it. LEFT and RIGHT move you on the screen, DOWN rolls below bars and through crates, spikes have to be jumped over. Jump at the Egg Mobile
    or spin into its bombs; after four hits, all of the rings come back, or else just those you caught on the way.
    After each wave but the last, take one of three **power-ups** (with the buttons or a tap); they last until the heist is over. The badniks come from all zones, others each time,
    with the attacks they have there: they flash for a moment before. Roll into thrown things to send them back.
    From the second heist on, some stay at the edge and shoot at the capsule or at you: roll into their shots to send them back, and catch the ring that falls out. From the
    third heist on, each has a **twist**, never the same twice in a row; a golden robber's jackpot is 25 rings on top of the best try's bonus. Every
    fifth heist has a **boss** instead: a giant Rhinobot (not from the front!), Knuckles (or Sonic, if you play as Knuckles), Mecha Sonic,
    Hey Ho with his axe, Heat Arms (break both arms, then hit the hand while it's closed) or the Death Ball machine (roll into its balls to send them back). From
    the sixth on, some robbers wear **helmets** and take another hit; from the tenth on, some carry a **shield**: get them from behind, from
    above, or with a full spin dash.
  - **Heist of the day:** the same waves, twist and boss for everybody with the same date, in any of the eight vaults (you don't need to own it),
    without gadgets. Up to 200 rings for the best try. Friends nearby see each other's best score.
  - **Raid a friend:** build a crew, and send it to a friend nearby (one raid every 5 minutes each). They get an alarm, and five minutes to
    open the Gear and defend their vault, with their gadgets. Nobody loses rings from their bank: the defender gets two for each one
    saved, you get two for each one stolen, for up to six raids a day in total. Raids can be switched off (see below).
    There's room for three crews. For each of the three waves, choose who leads it (six badniks are always there, all others once you've caught them with the Badnik
    Radar) and what they bring along: pairs, helmets, shields, bombs, the claw, tunnels or a power cut. Then a twist for the whole raid, a boss for the end, and
    what your friend reads when the alarm goes off. Everything costs crew points: you have 8, and one more for every 25 rings your raids ever stole, up to 18.
    A golden robber helps the other side, so that one gives you two points. **TRY IT** sends the crew into your own vault, without any rings at stake.
    A friend with an older build than b165 gets the same kinds of badniks, but without everything else.
  - **Vaults:** tap Robotnik, or the bar on the page of the upgrades. Seven more are for sale, on two pages: the **Sky Deck** (5,000 rings), where gusts of
    wind push everyone around, the **Engine Room** (10,000) with a lift, and the **Cargo Belt** (20,000), whose floor moves,
    the **Mushroom Cellar** (30,000) with mushrooms that bounce you up high, the **Sunken Palace** (40,000), where the tide comes in and slows everybody down, the **Ice Box** (50,000),
    slippery, and its icicles hit the robbers as well, and **Las Eggas** (60,000), a casino full of bumpers. Each has its own
    capsule, robbers, record and daily bonus, 25% bigger than the one before. You can move between yours at any time.
    Each vault can also be made better, without a last level, for 250 rings times its level: 5% more bonus, robbers need longer at the
    capsule, and the lucky ring is worth 5 more. The ring around the hatch gets a new color every five levels.
  - **Gadgets:** four helpers for the Vault Defense, on the page of the upgrades. They work in every vault and have five levels; each costs
    its first price times the level. The **Egg Zapper** (1,000 rings) zaps a robber every few seconds, **Sticky Oil** (500) slows down the
    ones on the floor near the capsule, the **Flicky Patrol** (1,200) snatches rings back from a robber on the run, and the
    **Bubble Shield** (800) takes a hit for you and then comes back after a while.
  - **Bank alarm:** after beating an act there's a chance of 1 in 100 that one of your vaults is being robbed. Open the Gear within ten minutes
    and defend it: that pays twice the bonus, on top of the daily one. Ignoring it costs nothing. There's none in Time Attack or a race.
  - **Lucky ring:** when a shining ring comes through the pipe, tap it: that's 25 rings, once a day, and more in a better vault.
  - **Capsules:** after 4 prizes you get a golden one, after 8 one like a Super Emerald, in another color each time. The vaults you buy have capsules of their own.
- **Radar:** a wild badnik sends a signal each day, and a friend nearby brings one more. Tap SCAN, then keep your finger on the signal while it
  drifts around, until it's locked. Nothing is lost if it doesn't work out: try again whenever you like. Most signals come from the zone you're
  in. There are 40 badniks to collect, with a voucher for each complete zone and bonus boxes for all of them.
  - **Pet:** a badnik you've caught can live with you: PET on the radar's page, then choose one and tap ADOPT. Stroke it with your finger, tap
    next to it to throw a ring, or FEED it (10 rings from the Ring Bank, up to three meals a day). COLOR paints it, HAT dresses it up, and COMES / STAYS
    tells whether it follows you through the acts. That's how you become friends, and with each of the five levels there's another hat. From level 2 on it
    finds rings now and then, from level 3 on it bops badniks that come close (not bosses), from level 4 on it brings back up to 10 of the rings you lose and
    a bubble of air when you're about to drown, and at level 5 it brings a shield when you've been without rings and shield for a while. The last three
    work once in each act. Tap the panel with its name to see what it can do.
    A pet at level 5 is a **best friend**: that's a voucher, and a rainbow color for it. Every tenth best friend brings a bonus box, five of them a halo for
    all pets, and friendship grows twice as fast with five of them and three times with fifteen. It never
    gets sad or runs away, and you can change pets at any time: each one remembers its friend. In Time Attack and races it stays at home, and in the
    Chaos Challenge and Ring Rush it's only there to look cute. With a friend nearby, their pet comes to visit.
- **Radio:** plays any zone's music in every act, or one of ten songs made for this port, instead of the act's own. Boss fights, invincibility and the like keep theirs, and so does the
  Chaos Challenge.
- **Log:** who you've met, how often, and how your races went, along with all rings you've collected.
- **With mods:** friends with mods show up as "with mods". A character or zone that only exists in a mod shows a stand-in face
  or "a level" on the other console, and gifts work there, too.

Only the nickname, what's being played, whether mods are on, whether pranks are welcome, the medal's level, how many rings you've collected, emotes, gifts, pranks,
raids and how they ended, the best score in the heist of the day, what your pet looks like, race invitations and a random number that tells consoles apart are sent; in a race also where your character is and how it looks.
The Log, the Ring Bank, the badniks and how you get along with your pet stay on your SD card.

**Switching things off:** everything this version adds to the game is optional. In the main menu, **Options → System → 3DS Extras** has a switch for each: the 3DS
menu, the Sonic Gear, Robotnik's challenges, the shadow ambush, the Egg Robos, the bank alarm, being visible to friends, their pranks and raids, and the card
about updates. **All 3DS Extras** switches them off together, starting shield and bonus box included, for just the game. Nothing you've collected is lost: it's
all there again when you switch them back on. The save state buttons on the touch screen and the screenshots have their own switches below.

**Screenshots:** press L and R together to save the top screen as a PNG in `sdmc:/3ds/sonic3air/screenshots/`.


## Mods

**The easiest way: right from GameBanana.** In the game's **Mods** menu, choose **Browse mods on GameBanana** (or press
**START** once you have mods). You get the Sonic 3 A.I.R. mods from [gamebanana.com](https://gamebanana.com/games/6878)
with their preview pictures: **L / R** switch between Recommended (characters that ran in long tests with this port), Popular, New, Top and Search, **left / right** turn the
pages, **Y** searches (with the 3DS keyboard), **A** shows a mod's description, its preview pictures (**L / R** for the
others) and its files. Mods you installed from there show **INSTALLED**, or **UPDATE!** once there's a newer version. Press **A** there to download
and install it: it's unpacked to the SD card and turned on. Mods come as `.zip`, `.rar` or `.7z`, and the 3DS unpacks
all three (`.rar` and `.7z` take longer and need more memory; a really big one may be too much, then unpack it on a PC). The 3DS needs an Internet connection
set up in System Settings. The connection is encrypted and the server is checked, so the downloads really come from GameBanana.

You don't have to wait for the downloads: leave the browser, and they go on in the background, even while you play. Once they're there, a
message tells you. They get unpacked and turned on the next time you open the **Mods** menu. While something uses local wireless (like a race), they
pause, and closing the game ends them.

Two mods in that list aren't on GameBanana, and come straight from where their makers uploaded them: **Extra Slot Cosmo** by ZeroGrandark (from
MediaFire) and **Extra Character Slots** (ESU) by FadeInside, iCloudius and Lave sIime, the framework for all Extra Slot characters (from the Sonic Hacking
Contest 2023, only that part of the download is installed). Cosmo gets the framework along with her. The port doesn't contain either of them. They're
only installed if they're exactly the files that were tested; if one of the links is gone one day, the browser tells you.

**Only the pictures, for Eggspionage:** press **Y** on a mod's page, and the character joins Eggspionage's crew without the mod. The 3DS downloads the mod, keeps only
the few pictures it needs (standing, walking, ducking, rolling) with the names of the mod and its author, and deletes the rest. **Y** again removes them. Mods that are installed
don't need that: Eggspionage takes the pictures from the SD card, and they don't have to be turned on. Tangle, Whisper and Lanolin (Talerth Despailer), Marine (Lobzik228), Silver (Danic305,
Jesus.B) and Surge (Befee, CRaZyK15, Madz, ManiaMadnez) are in Recommended for that. The port doesn't contain any of them.

**From your phone or PC: over Wi-Fi.** In the game's **Mods** menu, choose **Install mods over Wi-Fi** (or press **SELECT** once
you have mods). The 3DS shows its address, like `http://192.168.1.23/`, and a QR code for it. Open that on your phone or PC
(in the same Wi-Fi) and pick a mod's `.zip`, `.rar` or `.7z`: it's sent straight to the SD card, unpacked and turned on -
nothing to install anywhere. The page warns about things the 3DS can't do (custom shaders, very big images or music). The 3DS needs an Internet
connection set up in System Settings, and the Wi-Fi screen has to stay open while you upload.

Or use the mod patcher (`s3air_3ds_modpatcher.exe` on Windows, or `s3air_3ds_modpatcher.py`, see its README) with the SD card in your PC.
It copies mods to the right folder, unpacks zip files, and turns them on. When it updates a mod, the old version stays
in place until the new one is completely copied.
You can also copy mod folders to `sdmc:/3ds/sonic3air/savedata/mods/` yourself and enable them in the game's Mods menu.

Prefer unpacked mod folders over `.zip` files on the 3DS: the game keeps everything it reads from a zip in RAM,
which is limited on the console. The patcher unpacks zips for you, and so does the game: copy the `.zip`, `.rar` or `.7z` files to
`sdmc:/3ds/sonic3air/savedata/mods/` and choose **Unpack mods from the SD card** in the Mods menu. Archives with several mods in them work, too.

Some mods need another one, for example a framework: the browser shows it as **Needs:** on the mod's page. Install that one as well.
Characters of the Extra Character Framework (like Amy, Mighty or Ray) and of MISC mods (like Metal Madness or Eggman Rampage) can be on at the same time: they're all in one list in Act Select and Data Select.
**Extra Slot** characters (the ones for "Extra Character Slots", also called ESU) can be on together with those, too: in Act Select, start the act with one of the game's own characters, and a page with the Extra Slot ones comes up. In Data Select, they're in the same list as the others.
For the Standalone Characters Framework, press SELECT in an act to choose the character. Its TEMPLATES are only for making your own characters. They stay off, you don't need them to play.


## Music and sprites in Eggspionage and Robotnik's Quiz

- **"Who's the Spy?"** (meetings), **"Cornered!"** (when nearly everybody accuses the same one), **"Final Answer"** (Robotnik's Quiz) and **Wawario's theme** were composed
  and arranged by Claude for this port. The game plays them with its own sound driver, and with instruments and drums from your ROM. They borrow from other songs, with love:
  - "Cornered!": the mini-boss theme of Sonic 3 & Knuckles, and "Team Chaotix" from Sonic Heroes (Jun Senoue)
  - "Final Answer": the quiz song of Deltarune's chapter 3 (Toby Fox), the boss theme of Sonic 3, "2 Player vs." from Dr. Robotnik's Mean Bean Machine
    (David Javelosa), and the melody of "Ode to Shattered Illusions" from Sonic Before the Sequel (Falk)
  - Wawario's theme: the tune of "Mario, Luigi, Wario, Waluigi, Wawario and Wawaluigi", and the style of Knuckles' theme from Sonic & Knuckles
  - His mini boss, boss and final boss themes: motifs of the mini-boss, act 2 boss and final boss themes of Sonic 3 & Knuckles, reworked. His race through space: those of the Doomsday Zone.
    The two songs of his castle are new, apart from the knocks of his own theme, and so is the one of the place he takes people to. Special stages that he gets into play
    their real theme from your ROM, with ten bars of his own after it
- **The long Big Arms theme** (Doom Challenge, the Act Machine's Big Arms, Egg Radio) goes on where the final boss theme of Sonic 3 would start over. The new parts are from VetoedCarotene's MIDI arrangement of
  "Big Arm" from Sonic Generations (Nintendo 3DS), which names Cash Cash and Jun Senoue. The theme itself is by SEGA's sound team of Sonic 3; who of them wrote it isn't certain, Tatsuyuki Maeda and Sachio Ogawa
  are named most often. Its own notes and instruments are read from your ROM. Planned by heccfluffin and celi, written for the Mega Drive's sound by Claude ([bigarms.py](music/bigarms.py)). Thank you, all of you!
- **The Glowmoss Depths**, a map of Eggspionage, are inspired by the mood of Sector 6 (NOC) of Metroid Fusion, by Nintendo. The layout and all of the art are this port's own, nothing has been copied. Idea by heccfluffin.
- **The title match's songs** are arrangements of "Giga Size" (intro) and "Knock You Down !!" (fight) from Deltarune by Toby Fox, with Wawario's theme (MIDI by MrCheese_-) woven in. Arranged for the instruments of
  Sonic 3 by Claude, as heccfluffin wished. Thank you!
- **"Deep Sea Zone, Act 2"** is from Sonic Robo Blast 2 by Sonic Team Junior: music by Arrow and Shane Strife, mixed by CobaltBW. Arranged for the instruments of Sonic 3 by Claude. Thank you!
- **Espio's sprites:** Geo the Fox, Deebs, Tanuke, Radth, Silverbolt, Skylights, Someoneo2040, Toadkarter, Yuski, Deekman, Akuma, Nash, Cylent Nite, Sparks, Darkshrine,
  T0ms0nic, Fox Omega, Bonzai, Damien, Zach "Zin" Furr, Tails Fox, MKAmeX, Motoroach, Dolphman. Thank you!
- **Trip's sprites:** "Trip, S3&K Style" by miniluv73, with credit to sleppyspirit, guerreroend, Selphy Geumja, zacky4209, emeraldbonus, benkoopa, sjett34, Tarkan809,
  \_sumgaiondicord, ritz_blitz09, kaching720, Rookie, deltaconduit, A+Start and SEGA. Thank you!
- **The Sonic 1 badniks** of the badnik prank, in the style of Sonic 3: made by T.I.S. Thank you!
- **Wawario** is a fan character, let in by heccfluffin. His sprites were made for this port (what he takes away from the bosses comes from your ROM), and his theme borrows melodies from a MIDI by
  [MrCheese_-](https://onlinesequencer.net/members/131317). Thank you!

## Report a bug

1. Something odd on the screen? Press **L + R** right then. That takes a photo of both screens, and keeps the **10 seconds before it** as a clip.
2. Now or later: **SONIC GEAR** > **EXTRAS** > **REPORT A BUG**. Left and right choose the photo. A tap on the text opens the keyboard: write
   what went wrong, and what you did right before that.
3. **SEND**. The 3DS needs Wi-Fi for that. Not in the middle of a round with a friend.

- **Nothing is sent before you press SEND.** It goes to the same small server as the online mode, where those who fix the bugs pick it up. It's
  deleted from there once they have, or after 30 days.
- What's in it: your text, the photo, and where in the game it was taken, with the build, the character and the list of your mods. The **clip** and
  the **game log** can be switched off. The names of your friends, friend codes and network addresses get taken out of the log. What's on the photo
  stays on the photo, and that's also the bottom screen.
- Only the newest three photos keep their clips (up to a few MB each, in `sdmc:/3ds/sonic3air/reports`), and a clip gets deleted from the SD card
  once it's been sent.
- It didn't get through? The report waits for **SEND AGAIN**. Or scan the code on the **PHOTOS** page with a phone: it can save the report as a file,
  which you can send any way you like.
- After a crash, the end of the last game's log goes along, too. A report without a photo is fine.
- The clips can be turned off in the options: **3DS Buttons** > **Clips for Bug Reports**.

## Troubleshooting

| Problem | What to do |
|---|---|
| "Game data not found" | The `data` folder is missing or in the wrong place: it must be `sdmc:/3ds/sonic3air/data/` (step 2). |
| "Failed to load 'scripts.bin'" | The data files are from another game version. Use the data from **version 26.03.28.0** (step 2). |
| The game asks for the ROM / "ROM could not be loaded" | Check that the file is named **exactly** `Sonic_Knuckles_wSonic3.bin` (not `.bin.bin`), is directly in `sdmc:/3ds/sonic3air/`, and comes from the Steam version (step 3). |
| No sound | `sdmc:/3ds/dspfirm.cdc` is missing (step 1). |
| The game doesn't start at all on an Old 3DS / 2DS | Only New 3DS models are supported. |
| The game crashes or shows an error after turning on a mod | First, make sure you have the newest build (mods using `? :` in their scripts crashed before b105). If it still happens, turn the mod off: in the Mods menu, or if the game doesn't get that far, with the mod patcher (Enable / Disable), or by deleting the mod's folder in `sdmc:/3ds/sonic3air/savedata/mods/`. Then report it with the log (see below) and the mod's name. |
| GameBanana: "The secure connection failed" | Check that the 3DS's date and time are right (System Settings). The connection is checked with certificates, which only work with the right date. |
| GameBanana: "Couldn't reach the server" / Wi-Fi install: "The 3DS isn't connected" | Turn on wireless and make sure there's an Internet connection set up in System Settings. For the Wi-Fi install, your phone or PC has to be in the same Wi-Fi. |
| Friends: "Something else keeps the wireless busy" (`e06113f9`) | A 3DS can't be online and use local wireless at once. Plugins that are online while you play (like those that show your game on Discord) or the debugger in Luma's Rosalina menu can keep it busy: turn them off there (**Plugin Loader**, **Debugger options**), then turn the 3DS off and on again. |
| Anything else | The game writes a log to `sdmc:/3ds/sonic3air/savedata/logfile.txt`. Include it when you report a problem. |


## Playing in an emulator (Citra / Azahar)

1. Turn on **New 3DS mode** in the emulator's system settings.
2. Open the emulator's SD card folder (File → Open Citra Folder → `sdmc`).
   Inside it, create the `3ds/sonic3air/` folder and copy the files there exactly as in step 4.
3. Install the CIA via File → Install CIA, then start it from the game list.

Performance in emulators depends a lot on the emulator's CPU clock setting and on your PC,
so it doesn't tell you how fast the game runs on a real console.


## Benchmark (for testing performance)

To measure how fast the game runs on your console, put an empty text file named `benchmark.txt` into
`sdmc:/3ds/sonic3air/` and start the game. It then plays 30 seconds of 11 acts by itself (Angel Island 2 to Death Egg 1,
always with the same inputs), saves the measurements and quits back to the HOME Menu after about 6 minutes. The results
are in `savedata/profile_report.txt` and `savedata/profile_log.txt`. The file gets renamed to `benchmark_done.txt`,
so the next start is a normal one again. It doesn't count as playing: your save games, journal and daily challenges
aren't touched, and the Shadow Ambush and Egg Robo patrols stay away.

You can also pick the acts: one per line, the zone and act number in hex and the seconds, like `0100 30` for
Hydrocity 1 (zones count from `00` Angel Island, acts from `00`), and `characters 1` for Sonic alone
(0 Sonic & Tails, 2 Tails, 3 Knuckles; from 5 on characters of MISC mods, from 16 on those of the Extra Character Framework).
The log also gets a checksum of the game's memory each second: two builds that play the same have the same ones.


## Current state of the port

- Test builds include a performance profiler (STATS on the bottom screen). It writes its numbers to
  `savedata/profile_log.txt` and doesn't change how the game plays.
- Rendering is done mostly on the CPU; the 3DS's GPU shows the finished picture.
  Performance work is ongoing, so speed differs between zones.
