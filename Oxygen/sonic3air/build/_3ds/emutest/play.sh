#!/bin/bash
# Runs the game in RetroArch + Azahar on a virtual display (:99). Commands:
#   start                start the game (the CXI in $EMU_DIR/run/sonic3air.cxi)
#   stop                 stop it
#   shot <name>          screenshot of the window to $EMU_DIR/ra/shots/<name>.png
#   key <keysym> [ms]    press a key (RetroArch defaults: x=A z=B s=X a=Y Return=START Shift_R=SELECT arrows=D-Pad q=L w=R)
source "$(dirname "$0")/env.sh"
export DISPLAY=:99
CORE=$(find "$EMU_DIR/azahar/build-libretro" -name "azahar_libretro.so" | head -1)
case "$1" in
	start)
		pgrep -x Xvfb >/dev/null || (setsid Xvfb :99 -screen 0 800x600x24 > "$EMU_DIR/ra/xvfb.log" 2>&1 &)
		sleep 1
		pkill -x retroarch; sleep 0.5
		setsid dbus-run-session -- retroarch --config "$EMU_DIR/ra/config/retroarch.cfg" -L "$CORE" "$EMU_DIR/run/sonic3air.cxi" --verbose > "$EMU_DIR/ra/retroarch.log" 2>&1 &
		sleep 3
		echo "started (log: $EMU_DIR/ra/retroarch.log)" ;;
	stop)
		pkill -x retroarch; echo stopped ;;
	shot)
		WID=$(xdotool search --class retroarch | tail -1)
		[ -z "$WID" ] && { echo "no emulator window"; exit 1; }
		timeout 10 import -window "$WID" "$EMU_DIR/ra/shots/$2.png" && echo "$EMU_DIR/ra/shots/$2.png" ;;
	key)
		WID=$(xdotool search --class retroarch | tail -1)
		xdotool windowfocus --sync "$WID" 2>/dev/null
		xdotool keydown --window "$WID" "$2"; sleep "$(echo "${3:-120}/1000" | bc -l)"; xdotool keyup --window "$WID" "$2" ;;
esac
