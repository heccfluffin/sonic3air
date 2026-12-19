#!/bin/bash
# Builds the 3DS port, packs it for the emulator, runs the benchmark (see INSTALL.md) and saves the profiler's report and log
# as $EMU_DIR/results/<name>_report.txt and <name>_log.txt.
#   BENCH_FILE=<file>          a benchmark.txt with your own list of acts (default: the full list)
#   AZAHAR_PC_SAMPLE=<file>    also write a sampling profile of the main core (read it with profile_report.py)
set -e
source "$(dirname "$0")/env.sh"
NAME=${1:-bench}
mkdir -p "$RESULTS_DIR" "$LOG_DIR"
if ! docker info >/dev/null 2>&1; then
	(setsid nohup dockerd > "$LOG_DIR/dockerd.log" 2>&1 &)
	for i in $(seq 1 30); do docker info >/dev/null 2>&1 && break; sleep 1; done
fi
cd "$BUILD_3DS_DIR"
./build.sh > "$LOG_DIR/build3ds.log" 2>&1 || { grep -E "error" "$LOG_DIR/build3ds.log" | head; exit 1; }
"$TOOLS_DIR/Project_CTR/makerom/bin/makerom" -f cxi -o "$EMU_DIR/run/sonic3air.cxi" -target t -exefslogo -elf build/sonic3air.elf -rsf cia/sonic3air.rsf > /dev/null
rm -f "$GAME_DIR/benchmark_done.txt" "$GAME_DIR/savedata/profile_report.txt"
cp "${BENCH_FILE:-$EMU_DIR/run/benchmark.txt}" "$GAME_DIR/benchmark.txt"
"$EMUTEST_DIR/play.sh" start > /dev/null
for i in $(seq 1 120); do [ -f "$GAME_DIR/benchmark_done.txt" ] && [ -f "$GAME_DIR/savedata/profile_report.txt" ] && break; sleep 5; done
sleep 5; "$EMUTEST_DIR/play.sh" stop > /dev/null
cp "$GAME_DIR/savedata/profile_report.txt" "$RESULTS_DIR/${NAME}_report.txt"
cp "$GAME_DIR/savedata/profile_log.txt" "$RESULTS_DIR/${NAME}_log.txt"
echo "done: $RESULTS_DIR/${NAME}_report.txt"
