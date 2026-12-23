# 3DS emulator tests

Scripts for testing the 3DS port in the Azahar emulator on a Linux machine (like a cloud session): run the game on a
virtual display, take screenshots, press buttons, and run the benchmark (see INSTALL.md, "Benchmark") with the
profiler. None of this is part of the game or the CI build.

**Set up** (about half an hour, mostly building the emulator; running it again skips what's there):

```bash
Oxygen/sonic3air/build/_3ds/emutest/setup.sh path/to/Sonic_Knuckles_wSonic3.bin [path/to/dspfirm.cdc]
```

The ROM is your own copy: it goes onto the virtual SD card only, never into the repository. Without a `dspfirm.cdc`, a
stand-in with no firmware in it is made (Azahar imitates the sound chip and only checks the file's structure).
Everything lands in `/home/user/emu` and `/home/user/tools` (`EMU_DIR` and `TOOLS_DIR` change that, see `env.sh`).

**Run a benchmark:** `bench.sh <name>` builds the port (docker), runs the benchmark and saves the profiler's report and log
in `$EMU_DIR/results/`. `BENCH_FILE=my_list.txt` picks the acts.

**Profile:** `AZAHAR_PC_SAMPLE=$EMU_DIR/results/samples.txt bench.sh <name>` also records where the main core spends
its time (core 0's program counter every 20,000 cycles, from `azahar-pc-sampler.patch`); `profile_report.py` turns it
into a list of functions.

**Play by hand:** `play.sh start`, `play.sh key <key>` (x = A, z = B, Return = START, arrows, q / w = L / R),
`play.sh shot <name>`, `play.sh stop`.

**Two consoles, for local wireless:** build the emulator core with `azahar-room.patch` (`setup.sh` applies it), run
`pair.sh` once to make the second one its own SD card, then `EMU_INSTANCE=1 play.sh start` and `EMU_INSTANCE=2 play.sh
start` (the first one opens the room, so start it first). All `play.sh` commands take `EMU_INSTANCE`.

Note: the emulator's timing counts instructions, not the real console's speed (it doesn't model the memory and caches), and
its CPU cores take turns rather than running at the same time. It shows where the work is, the real 3DS how fast it is.
