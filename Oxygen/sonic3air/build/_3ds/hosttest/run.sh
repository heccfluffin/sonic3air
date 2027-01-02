#!/bin/bash
# Host test for the 3DS port: builds the real 3DS bottom screen, 3DS menu data, profile and file writer code for this PC,
# against a fake 3DS (fake3ds.cpp), runs all scenarios and makes a contact sheet of the bottom screen pictures.
# Needs g++, zlib (zlib1g-dev) and Python 3 with Pillow. Output goes to ./out (not committed).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/../../../../oxygenengine/source"
ART="$HERE/../bottomscreen"
OUT="$HERE/out"
rm -rf "$OUT"
export OUT
mkdir -p "$OUT/gen" "$OUT/shots"

# The embedded artwork, like devkitPro's bin2s does for the 3DS build
python3 - "$ART" "$OUT/gen" <<'PY'
import os, sys
art, gen = sys.argv[1], sys.argv[2]
files = [f for f in os.listdir(art) if f.startswith('s3air_bottom_screen_') and f.endswith('.bin')] + ['s3air_theme_template.png', '../guests/espio.guest', '../guests/trip.guest']
with open(os.path.join(gen, 'embedded.c'), 'w') as c:
	c.write('#include <stdint.h>\n')
	for f in sorted(files):
		name = os.path.basename(f).replace('.', '_')
		data = open(os.path.join(art, f), 'rb').read()
		with open(os.path.join(gen, name + '.h'), 'w') as h:
			h.write(f'#pragma once\n#include <stdint.h>\n#ifdef __cplusplus\nextern "C" {{\n#endif\nextern const uint8_t {name}[];\nextern const uint32_t {name}_size;\n#ifdef __cplusplus\n}}\n#endif\n')
		c.write(f'const uint8_t {name}[] = {{' + ','.join(str(b) for b in data) + '};\n')
		c.write(f'const uint32_t {name}_size = {len(data)};\n')
PY

FLAGS="-I$HERE/../../../../../librmx/source/rmxbase/_jsoncpp -DN3DS_HOST_TEST -DHOSTTEST_DIR=\"$HERE\" -I$HERE/../../../../../framework/external/zlib/zlib/contrib/minizip -std=c++17 -O1 -g -Wall -Wno-unused-function -DPLATFORM_3DS -DN3DS_PROFILER -I$HERE/fake -I$HERE -I$SRC -I$HERE/../../../source -I$OUT/gen"
gcc -c -O1 "$OUT/gen/embedded.c" -o "$OUT/embedded.o"
MINIZIP="$HERE/../../../../../framework/external/zlib/zlib/contrib/minizip"
gcc -c -O1 -w -DUSE_FILE32API -I"$MINIZIP" "$MINIZIP/ioapi.c" -o "$OUT/ioapi.o"
gcc -c -O1 -w -DUSE_FILE32API -I"$MINIZIP" "$MINIZIP/unzip.c" -o "$OUT/unzip.o"
JSONCPP="$HERE/../../../../../librmx/source/rmxbase/_jsoncpp"
for f in json_reader json_value json_writer; do g++ -c -O1 -w -std=c++17 -I"$JSONCPP" "$JSONCPP/$f.cpp" -o "$OUT/$f.o"; done
ar rcs "$OUT/jsoncpp.a" "$OUT/json_reader.o" "$OUT/json_value.o" "$OUT/json_writer.o"
# A few at a time; most of them take a moment
SOURCES=(
	"$SRC/oxygen/platform/3ds/N3DSBottomScreen.cpp"
	"$SRC/oxygen/platform/3ds/N3DSShop.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFeatures.cpp"
	"$SRC/oxygen/platform/3ds/N3DSProfile.cpp"
	"$SRC/oxygen/platform/3ds/N3DSGuests.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFileWriter.cpp"
	"$SRC/oxygen/platform/3ds/N3DSJournal.cpp"
	"$SRC/oxygen/platform/3ds/N3DSPostcardSwap.cpp"
	"$SRC/oxygen/platform/3ds/N3DSChallenges.cpp"
	"$SRC/oxygen/platform/3ds/N3DSNearby.cpp"
	"$SRC/oxygen/platform/3ds/N3DSGhostSwap.cpp"
	"$SRC/oxygen/platform/3ds/N3DSTeam.cpp"
	"$SRC/oxygen/platform/3ds/N3DSChaos.cpp"
	"$SRC/oxygen/platform/3ds/N3DSMadeAct.cpp"
	"$SRC/oxygen/platform/3ds/N3DSMadeRooms.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSnowZone.cpp"
	"$SRC/oxygen/platform/3ds/N3DSTuneZone.cpp"
	"$SRC/oxygen/platform/3ds/N3DSCastleZone.cpp"
	"$SRC/oxygen/platform/3ds/N3DSCastleArt.cpp"
	"$SRC/oxygen/platform/3ds/N3DSPineZone.cpp"
	"$SRC/oxygen/platform/3ds/N3DSEscapeMaps.cpp"
	"$SRC/oxygen/platform/3ds/N3DSLook.cpp"
	"$HERE/../../../source/sonic3air/menu/N3DSEmotes.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFriends.cpp"
	"$SRC/oxygen/platform/3ds/N3DSOnline.cpp"
	"$SRC/oxygen/platform/3ds/N3DSRaceTalk.cpp"
	"$SRC/oxygen/platform/3ds/N3DSRace.cpp"
	"$SRC/oxygen/platform/3ds/N3DSPassersby.cpp"
	"$SRC/oxygen/platform/3ds/N3DSRingBank.cpp"
	"$SRC/oxygen/platform/3ds/N3DSHeists.cpp"
	"$SRC/oxygen/platform/3ds/N3DSRaidCrew.cpp"
	"$SRC/oxygen/platform/3ds/N3DSRingRush.cpp"
	"$SRC/oxygen/platform/3ds/N3DSGoldVault.cpp"
	"$SRC/oxygen/platform/3ds/N3DSBadniks.cpp"
	"$SRC/oxygen/platform/3ds/N3DSPet.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFlickbook.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFlickbookTexts.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFlickbookItems.cpp"
	"$SRC/oxygen/platform/3ds/N3DSFlickbookChats.cpp"
	"$SRC/oxygen/platform/3ds/N3DSMelon.cpp"
	"$SRC/oxygen/platform/3ds/N3DSBoxing.cpp"
	"$SRC/oxygen/platform/3ds/N3DSQuiz.cpp"
	"$SRC/oxygen/platform/3ds/N3DSTaxForms.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyGame.cpp"
	"$SRC/oxygen/platform/3ds/N3DSWawaRaps.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyRoles.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyIllusions.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyHats.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyHunt.cpp"
	"$SRC/oxygen/platform/3ds/N3DSZoneHunt.cpp"
	"$SRC/oxygen/platform/3ds/N3DSHideNav.cpp"
	"$SRC/oxygen/platform/3ds/N3DSGoalHunt.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSongLayers.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyMaps.cpp"
	"$SRC/oxygen/platform/3ds/N3DSSpyNet.cpp"
	"$SRC/oxygen/platform/3ds/N3DSMachine.cpp"
	"$SRC/oxygen/platform/3ds/N3DSCapsules.cpp"
	"$SRC/oxygen/platform/3ds/N3DSUnlocks.cpp"
	"$SRC/oxygen/platform/3ds/N3DSModServer.cpp"
	"$SRC/oxygen/platform/3ds/N3DSQRCode.cpp"
	"$SRC/oxygen/platform/3ds/N3DSBugReport.cpp"
	"$SRC/oxygen/platform/3ds/N3DSCrashNote.cpp"
	"$SRC/oxygen/platform/3ds/N3DSUpdater.cpp"
	"$SRC/oxygen/platform/3ds/N3DSMemoryPool.cpp"
	"$SRC/oxygen/platform/3ds/N3DSPackedPicture.cpp"
	"$SRC/oxygen/platform/3ds/N3DSModRemover.cpp"
	"$SRC/oxygen/platform/3ds/N3DSWhatsNew.cpp"
	"$SRC/oxygen/platform/3ds/N3DSHttp.cpp"
	"$SRC/oxygen/platform/3ds/N3DSGameBanana.cpp"
	"$SRC/oxygen/platform/3ds/N3DSModsElsewhere.cpp"
	"$SRC/oxygen/platform/3ds/N3DSExtraSlots.cpp"
	"$HERE/fake3ds.cpp" "$HERE/main.cpp"
)
export FLAGS HERE
mkdir -p "$OUT/obj"
compile() { g++ $FLAGS -include "$HERE/fake/3ds.h" -c "$1" -o "$OUT/obj/$(basename "$1" .cpp).o"; }
export -f compile
printf '%s\n' "${SOURCES[@]}" | xargs -P "$(nproc)" -I{} bash -c 'compile "{}"'
g++ "$OUT"/obj/*.o "$OUT/jsoncpp.a" "$OUT/ioapi.o" "$OUT/unzip.o" "$OUT/embedded.o" \
	-Wl,--wrap=time -Wl,--wrap=write -lcurl -lturbojpeg -larchive -lz -pthread -o "$OUT/hosttest"

# Each scenario has its own folder as the SD card, so a few of them run side by side; the output comes in order afterwards
SCENARIOS="boxing clock24 clock12 idle timeofday nightmode taps greeting birthday unusualname filewriter bugreport shopreload shopshields postcards postcardsall rewards rewardsreload postcardswap postcardswapreload challenges challengeslots challengetypes challengetypes2 challengetypes3 challengegeneration challengeswap nearby ghostswap team teamreload chaos chaosreload friends race coop looks modfaces online passersby passersbyreload ringbank ringbankreload heists ringrush goldvaults features badniks badniksreload flickbook pets petsreload spygame spymaps spyhats spyhunt goalhunt taxes raidcrew spynet spyguests songlayers quiz quizreload machine machinereload unlocks capsules melon capsulesreload zonehunt nickname nicknamereload challengelights editedfiles modserver updater memorypool packedpictures uninstall downloads queue gamebanana"
run_scenario() {
	mkdir -p "$OUT/sd_$1/sdmc:"		# The SD card itself, which always exists on the 3DS
	(cd "$OUT/sd_$1" && "$OUT/hosttest" "$1" "$OUT/shots") > "$OUT/$1.log" 2>&1 || touch "$OUT/$1.failed"
}
export -f run_scenario
rm -f "$OUT"/*.failed
printf '%s\n' $SCENARIOS | xargs -P 4 -I{} bash -c 'run_scenario {}'
FAILED=0
for scenario in $SCENARIOS; do
	echo "== $scenario"
	cat "$OUT/$scenario.log"
	if [ -e "$OUT/$scenario.failed" ]; then FAILED=1; fi
done

python3 - "$OUT/shots" "$OUT/bottom_screen_tests.png" <<'PY'
import os, sys
from PIL import Image, ImageDraw
shots = sorted(f for f in os.listdir(sys.argv[1]) if f.endswith('.ppm'))
cols = 3
sheet = Image.new('RGB', (cols * 330 + 10, ((len(shots) + cols - 1) // cols) * 262 + 10), (30, 30, 30))
d = ImageDraw.Draw(sheet)
for i, f in enumerate(shots):
	x, y = 10 + (i % cols) * 330, 10 + (i // cols) * 262
	img = Image.open(os.path.join(sys.argv[1], f))
	img.save(os.path.join(sys.argv[1], f[:-4] + '.png'))
	d.text((x, y), f[:-4], fill=(255, 255, 255))
	sheet.paste(img, (x, y + 14))
sheet.save(sys.argv[2])
print(f'Contact sheet with {len(shots)} pictures: {sys.argv[2]}')
PY

if [ $FAILED -ne 0 ]; then echo "SOME CHECKS FAILED"; exit 1; fi
echo "All checks passed"
