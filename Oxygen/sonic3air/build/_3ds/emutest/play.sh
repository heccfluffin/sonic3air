#!/bin/bash
# Runs the game in RetroArch + Azahar on a virtual display (:99). Commands:
#   start                start the game (the CXI in $EMU_DIR/run/sonic3air.cxi, or $EMU_CXI)
#   stop                 stop it (and do the check below)
#   check                did the game use memory that isn't there? That crashes a real 3DS, but not the emulator
#   shot <name>          screenshot of the window to $RA_DIR/shots/<name>.png
#   key <keysym> [ms]    press a key (RetroArch defaults: x=A z=B s=X a=Y Return=START Shift_R=SELECT arrows=D-Pad q=L w=R)
# For local wireless, two of them can run and find each other: EMU_INSTANCE=1 and EMU_INSTANCE=2 (each on its own display, with its
# own SD card; needs the emulator core with azahar-room.patch). "pair.sh" prepares the second one.
source "$(dirname "$0")/env.sh"
case "$EMU_INSTANCE" in
	1) export AZAHAR_ROOM_HOST=1 AZAHAR_ROOM_NICK=ConsoleOne ;;
	2) export AZAHAR_ROOM_NICK=ConsoleTwo ;;
esac
RA_DIR=$EMU_DIR/ra; NUM=99
[ "$EMU_INSTANCE" = 2 ] && { RA_DIR=$EMU_DIR/ra2; NUM=98; }
export DISPLAY=:$NUM
CORE=$(find "$EMU_DIR/azahar/build-libretro" -name "azahar_libretro.so" | head -1)
case "$1" in
	start)
		pgrep -f "Xvfb :$NUM " >/dev/null || (setsid Xvfb :$NUM -screen 0 800x600x24 > "$RA_DIR/xvfb.log" 2>&1 &)
		sleep 1
		pkill -f "retroarch --config $RA_DIR/"; sleep 0.5
		setsid dbus-run-session -- retroarch --config "$RA_DIR/config/retroarch.cfg" -L "$CORE" "${EMU_CXI:-$EMU_DIR/run/sonic3air.cxi}" --verbose > "$RA_DIR/retroarch.log" 2>&1 &
		sleep 3
		echo "started (log: $RA_DIR/retroarch.log)" ;;
	stop)
		pkill -f "retroarch --config $RA_DIR/"; echo stopped
		"$0" check ;;
	check)
		# Reads and writes through a null pointer (or any other address that's not there) crash a real 3DS, but the emulator only
		# notes them in its log and goes on
		COUNT=$(grep -c "unmapped" "$RA_DIR/retroarch.log" 2>/dev/null)
		if [ "${COUNT:-0}" -gt 0 ]; then
			echo "WOULD CRASH A REAL 3DS: $COUNT accesses to unmapped memory, from:"
			grep -o "unmapped.*" "$RA_DIR/retroarch.log" | sort | uniq -c | sort -rn | head -10
			exit 1
		fi
		echo "no accesses to unmapped memory" ;;
	shot)
		WID=$(xdotool search --class retroarch | tail -1)
		[ -z "$WID" ] && { echo "no emulator window"; exit 1; }
		timeout 10 import -window "$WID" "$RA_DIR/shots/$2.png" && echo "$RA_DIR/shots/$2.png" ;;
	key)
		WID=$(xdotool search --class retroarch | tail -1)
		xdotool windowfocus --sync "$WID" 2>/dev/null
		xdotool keydown --window "$WID" "$2"; sleep "$(echo "${3:-120}/1000" | bc -l)"; xdotool keyup --window "$WID" "$2" ;;
esac
