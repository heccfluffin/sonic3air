#!/bin/bash
# Sets up the 3DS emulator test environment on a fresh Linux (Ubuntu) machine: RetroArch, the Azahar 3DS emulator as a
# libretro core (pinned, with the PC sampling profiler patch and the one for local wireless between two of them), makerom, the A.I.R. game data and a virtual SD card.
# Takes about half an hour, mostly building Azahar. Running it again skips what's there already.
#
# Usage: setup.sh [path to Sonic_Knuckles_wSonic3.bin] [path to dspfirm.cdc]
#  -> The ROM is your own copy and never goes into the repository. Without a dspfirm.cdc, a stand-in with no firmware in
#     it is made: the emulator imitates the sound chip and only checks the file's structure.
set -e
source "$(dirname "$0")/env.sh"
AZAHAR_COMMIT=9103e90217ea1ca7252dd03e2cc73d366fe0c91f
MAKEROM_COMMIT=d52c2b0e788c2d085763d7c5dcc4b2edd9ffb7d8
AIR_ZIP_URL=https://github.com/Eukaryot/sonic3air/releases/download/v26.03.28.0-stable/sonic3air_game.zip
mkdir -p "$EMU_DIR" "$TOOLS_DIR" "$RESULTS_DIR" "$LOG_DIR"

echo "== Packages"
apt-get update -qq
DEBIAN_FRONTEND=noninteractive apt-get install -y -qq retroarch xdotool bc dbus imagemagick xvfb libsdl2-dev libgl-dev python3-pil > "$LOG_DIR/apt.log"

echo "== Azahar (libretro core)"
if [ ! -f "$EMU_DIR/azahar/build-libretro/bin/Release/azahar_libretro.so" ]; then
	if [ ! -d "$EMU_DIR/azahar/.git" ]; then
		git init -q "$EMU_DIR/azahar"
		git -C "$EMU_DIR/azahar" remote add origin https://github.com/azahar-emu/azahar.git
		git -C "$EMU_DIR/azahar" fetch -q --depth 1 origin "$AZAHAR_COMMIT"
		git -C "$EMU_DIR/azahar" checkout -q FETCH_HEAD
		git -C "$EMU_DIR/azahar" apply "$EMUTEST_DIR/azahar-pc-sampler.patch" "$EMUTEST_DIR/azahar-room.patch"
	fi
	git -C "$EMU_DIR/azahar" submodule update --init --recursive --depth 1 -j 8
	cmake -S "$EMU_DIR/azahar" -B "$EMU_DIR/azahar/build-libretro" -G Ninja -DCMAKE_BUILD_TYPE=Release -DENABLE_LIBRETRO=ON -DENABLE_QT=OFF \
		-DENABLE_SDL2=OFF -DENABLE_TESTS=OFF -DENABLE_ROOM=OFF -DENABLE_WEB_SERVICE=OFF -DENABLE_SCRIPTING=OFF -DENABLE_GDBSTUB=OFF \
		-DENABLE_CUBEB=OFF -DENABLE_OPENAL=OFF -DENABLE_LIBUSB=OFF -DCITRA_WARNINGS_AS_ERRORS=OFF -DENABLE_VULKAN=OFF > "$LOG_DIR/azahar_cmake.log"
	cmake --build "$EMU_DIR/azahar/build-libretro" -j "$(nproc)" > "$LOG_DIR/azahar_build.log"
fi

echo "== makerom"
if [ ! -x "$TOOLS_DIR/Project_CTR/makerom/bin/makerom" ]; then
	if [ ! -d "$TOOLS_DIR/Project_CTR/.git" ]; then
		git init -q "$TOOLS_DIR/Project_CTR"
		git -C "$TOOLS_DIR/Project_CTR" remote add origin https://github.com/3DSGuy/Project_CTR.git
		git -C "$TOOLS_DIR/Project_CTR" fetch -q --depth 1 origin "$MAKEROM_COMMIT"
		git -C "$TOOLS_DIR/Project_CTR" checkout -q FETCH_HEAD
	fi
	(cd "$TOOLS_DIR/Project_CTR/makerom" && make deps > "$LOG_DIR/makerom.log" 2>&1 && make -j "$(nproc)" >> "$LOG_DIR/makerom.log" 2>&1)
fi

echo "== RetroArch config"
mkdir -p "$EMU_DIR/ra/config" "$EMU_DIR/ra/saves" "$EMU_DIR/ra/system" "$EMU_DIR/ra/shots" "$EMU_DIR/run"
sed "s|@EMU_DIR@|$EMU_DIR|g" "$EMUTEST_DIR/retroarch.cfg.in" > "$EMU_DIR/ra/config/retroarch.cfg"
cp "$EMUTEST_DIR/core-options.cfg" "$EMU_DIR/ra/config/core-options.cfg"

echo "== Virtual SD card"
mkdir -p "$GAME_DIR/savedata"
if [ ! -f "$GAME_DIR/data/gamedata.bin" ]; then
	mkdir -p "$EMU_DIR/air_zip"
	curl -sSL -o "$EMU_DIR/air_zip/sonic3air_game.zip" "$AIR_ZIP_URL"
	rm -rf "$EMU_DIR/air_zip/unpacked" && mkdir -p "$EMU_DIR/air_zip/unpacked"
	unzip -q -o "$EMU_DIR/air_zip/sonic3air_game.zip" -d "$EMU_DIR/air_zip/unpacked"
	mkdir -p "$GAME_DIR/data" && cp "$EMU_DIR/air_zip/unpacked/sonic3air_game/data/"*.bin "$EMU_DIR/air_zip/unpacked/sonic3air_game/data/metadata.json" "$GAME_DIR/data/"
fi
if [ -n "$1" ]; then
	cp "$1" "$GAME_DIR/Sonic_Knuckles_wSonic3.bin"
fi
if [ -n "$2" ]; then
	cp "$2" "$SD_DIR/3ds/dspfirm.cdc"
elif [ ! -f "$SD_DIR/3ds/dspfirm.cdc" ]; then
	python3 "$EMUTEST_DIR/make_dspfirm_standin.py" "$SD_DIR/3ds/dspfirm.cdc"
fi
[ -f "$EMU_DIR/run/benchmark.txt" ] || printf '# default list\n' > "$EMU_DIR/run/benchmark.txt"

echo "== Done"
[ -f "$GAME_DIR/Sonic_Knuckles_wSonic3.bin" ] || echo "Still needed: the ROM at $GAME_DIR/Sonic_Knuckles_wSonic3.bin"
