#!/bin/bash
# Prepares the second emulator for testing local wireless: a copy of the first one's settings and SD card in $EMU_DIR/ra2.
# Then start both: EMU_INSTANCE=1 ./play.sh start, and EMU_INSTANCE=2 ./play.sh start
source "$(dirname "$0")/env.sh"
[ -e "$EMU_DIR/ra2" ] && { echo "$EMU_DIR/ra2 exists already"; exit 0; }
cp -r "$EMU_DIR/ra" "$EMU_DIR/ra2"
sed -i "s|$EMU_DIR/ra/|$EMU_DIR/ra2/|g" "$EMU_DIR/ra2/config/retroarch.cfg"
rm -f "$EMU_DIR/ra2/saves/Azahar/Azahar/sdmc/3ds/sonic3air/savedata/3ds_journal.txt"		# Has the console's own ID for swaps
echo "$EMU_DIR/ra2 is ready"
