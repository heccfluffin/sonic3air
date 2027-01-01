/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what's in the airship of Eggspionage (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyFurniture.h"
#include "sonic3air/menu/N3DSGearActors.h"
#include "sonic3air/menu/N3DSGearCanvas.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		namespace furniture
		{
			namespace
			{
				using romsprites::ArtLoad;
				using romsprites::RomSprite;

				// The game's own things first, they get read from the ROM. The others have been painted for this port, with the Flying Battery's colors and
				// the same tricks: two shades meet in a row of single pixels, lights come in pairs, rivets, seams, and no outline is quite black
				enum Kind { POSTER = 0, BOX, BOX_OPEN, BOMB, DRUM, SCREW, MAGNET, MONITOR, NUM_REAL, SHELVES = NUM_REAL, COUNTER, SOFA, SHOWER, BED, CABINET, NUM_KINDS };

				struct Thing
				{
					int8 mRoom;
					uint8 mKind;
					int16 mX, mY;			// Its left side, and where it stands or hangs from
					bool mHangs;
					uint8 mFrame;
				};
				const Thing THINGS[] =
				{
					{ 4, POSTER, 191, 52, true, 0 },
					{ 5, SHELVES, 8, FLOOR_Y, false, 0 },
					{ 5, MONITOR, 104, FLOOR_Y, false, 4 },
					{ 5, MONITOR, 104, FLOOR_Y - 32, false, 8 },
					{ 9, BOX, 250, FLOOR_Y, false, 0 },
					{ 9, BOX, 250, FLOOR_Y - 32, false, 0 },
					{ 9, BOX, 284, FLOOR_Y, false, 0 },
					{ 9, BOMB, 322, FLOOR_Y, false, 0 },
					{ 9, BOMB, 340, FLOOR_Y, false, 0 },
					{ 9, BOMB, 358, FLOOR_Y, false, 0 },
					{ 10, DRUM, 100, FLOOR_Y, false, 0 },
					{ 11, POSTER, 191, 52, true, 0 },
					{ 12, SHOWER, 14, FLOOR_Y, false, 0 },
					{ 12, SHOWER, 68, FLOOR_Y, false, 0 },
					{ 13, SOFA, 68, FLOOR_Y, false, 0 },
					{ 14, BOX, 34, FLOOR_Y, false, 0 },
					{ 14, BOX, 34, FLOOR_Y - 32, false, 0 },
					{ 14, BOX, 68, FLOOR_Y, false, 0 },
					{ 14, BOX, 372, FLOOR_Y, false, 0 },
					{ 14, BOX, 372, FLOOR_Y - 32, false, 0 },
					{ 14, MAGNET, 256, 44, true, 0 },
					{ 14, BOX, 264, 74, true, 0 },
					{ 18, COUNTER, 196, FLOOR_Y, false, 0 },
					{ 19, SCREW, 150, FLOOR_Y, false, 0 },
					{ 19, SCREW, 150, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 168, FLOOR_Y, false, 0 },
					{ 19, SCREW, 168, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 186, FLOOR_Y, false, 0 },
					{ 19, SCREW, 186, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 204, FLOOR_Y, false, 0 },
					{ 19, SCREW, 204, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 270, FLOOR_Y, false, 0 },
					{ 19, SCREW, 270, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 288, FLOOR_Y, false, 0 },
					{ 19, SCREW, 288, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 306, FLOOR_Y, false, 0 },
					{ 19, SCREW, 306, FLOOR_Y - 16, false, 0 },
					{ 19, SCREW, 324, FLOOR_Y, false, 0 },
					{ 19, SCREW, 324, FLOOR_Y - 16, false, 0 },
					{ 23, BED, 142, FLOOR_Y, false, 0 },
					{ 23, CABINET, 164, FLOOR_Y - 37, false, 0 }
				};

				struct Painted
				{
					int mWidth, mHeight;
					uint32 mColors[15];
					const char* mPixels;	// A letter for each color, a dot for nothing
				};
				const Painted PAINTED[NUM_KINDS - NUM_REAL] =
				{
					{	// shelves
						92, 84, { 0x004800, 0x009000, 0x242424, 0x2448d8, 0x482448, 0x900000, 0x902400, 0x906c90, 0xb44800, 0xb4b4d8, 0xd86c00, 0xd8d8fc, 0xfc9000, 0xfcb46c, 0xfcfcfc },
						".cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc."
						"ccnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnncc"
						"cooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooc"
						"cnnnnnnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnnc"
						"cmmmmmmmmmmmmgnmgmmmmmmmmmmmmgnmgmmmmmmmmmmmmgnmgmmmmmmmmmmmmgnmgmmmmmmmmmmmmgnmgmmmmmmmmmmc"
						"cmmmmmmmmmmmmmoommmmmmmmmmmmmmoommmmmmmmmmmmmmoommmmmmmmmmmmmmoommmmmmmmmmmmmmoommmmmmmmmmmc"
						"ckkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkc"
						"cikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikc"
						"cggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggc"
						"cimonmkkgccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimonmkkgc"
						"cimonmkigccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimonmkigc"
						"cimonmkkgecececececececececececececececececececececececececececececececececececececimonmkkgc"
						"cimonmkigeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeimonmkigc"
						"cimggmkkgccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimggmkkgc"
						"cignmgkigccccccccccccccccccccccccccccccccccccccccccccccccccdddccccccccccccffccjjjccignmgkigc"
						"cimoomkkgecececececcmmmmcecececmmmccllccfffccbbccdddccbbbcdlddcecececececfnfchjjhccimoomkkgc"
						"cimonmkigeeeeeeeeeemmommceeeeemommcjolcfnffcabbcdlddcabbacdlddceeeeeeeeeefnfchjjhceimonmkigc"
						"cimonmkkgcmmmccbbbcmmommccjjjcmommcjolcfnffcabbcdlddcabbacmommcccccccdddcmomcmommccimonmkkgc"
						"cimonmkigmommcabbacmommmchjjhcmommcmomcmommcmomcmommcmommceeeeccccccdlddcfffceeeeccimonmkigc"
						"cimonmkkgmommcabbaciiiiichjjhciiiichhhcffffcaaaceeeecaaaacdlddcececedlddcfnfchjjhccimonmkkgc"
						"cimonmkigmommcmommcmmommcmommcmommcjolcfnffcabbcdlddcabbacdlleceeeeemommcfnfchjjeceimonmkigc"
						"cimonmkkgiiiicaaaacmmoimceeeecmooicjolcfnnfcabbcdllecabbacdlddcccccceeeecfnfchjjhccimonmkkgc"
						"cimonmkigmommcabbacmmommchjjhcmommcjolcfnffcabbcdlddcabbacdlleccccccdlddcfnfchjjeccimonmkigc"
						"cimonmkkgmooicabbacmmoimchjjecmooicjolcfnnfcabbcdllecabbacdlddcececedllecfnfchjjhccimonmkkgc"
						"cimonmkigmommcabbacmmommchjjhcmommcjolcfnffcabbcdlddcabbacdlleceeeeedlddcfnfchjjeceimonmkigc"
						"cimonmkkgmommcabbacmmommchjjhcmommcjolcfnffcabbcdlddcabbacdlddccccccdlddcfnfchjjhccimonmkkgc"
						"cimonmkigmommcmommcmommmcmommcmommcmomcmommcmomcmommcmommcmommccccccmommcmomcmommccimonmkigc"
						"cimonmkkgmommcabbacmmommchjjhcmommcjolcfnffcabbcdlddcabbacdlddcececedlddcfnfchjjhccimonmkkgc"
						"cimonmkigmommcabbacmmommchjjhcmommcjolcfnffcabbcdlddcabbacdlddceeeeedlddcfnfchjjhceimonmkigc"
						"cimggmkkgmommcabbacmmommchjjhcmommcjolcfnffcabbcdlddcabbacdlddccccccdlddcfnfchjjhccimggmkkgc"
						"cignmgkignnnnnnnnngnnnnnnnnnnnnnnngnnnnnnnnnnnnnnngnnnnnnnnnnnnnnngnnnnnnnnnnnnnnnnignmgkigc"
						"cimoomkkgooooooooognoooooooooooooognoooooooooooooognoooooooooooooognoooooooooooooooimoomkkgc"
						"cimonmkigmmmmmmmmmgmmmmmmmmmmmmmmmgmmmmmmmmmmmmmmmgmmmmmmmmmmmmmmmgmmmmmmmmmmmmmmmmimonmkigc"
						"cimonmkkgkkkkkkkkkgkkkkkkkkkkkkkkkgkkkkkkkkkkkkkkkgkkkkkkkkkkkkkkkgkkkkkkkkkkkkkkkkimonmkkgc"
						"cimonmkigkikikikikgkikikikikikikikgkikikikikikikikgkikikikikikikikgkikikikikikikikiimonmkigc"
						"cimonmkkgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggimonmkkgc"
						"cimonmkigccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimonmkigc"
						"cimonmkkgccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimonmkkgc"
						"cimonmkigcjjjjccccccccccccclllcccccccccccccllllccfffccfffcccccccccccjjcccccccbbbcccimonmkigc"
						"cimonmkkghjjjhcecececececejoljcecececececejloljcfnffcfnffccddccdddchjjcececeabbacecimonmkkgc"
						"cimonmkighjjjhceeeeeeeeeeejoljceeeeeeeeeeejloljcfnffcfnffcdldcdlddchjjceeeeeabbaceeimonmkigc"
						"cimonmkkgmommmccjjjccllllcmommccjjjjccbbbcmommmcmommcmommcdldcdlddcmomccjjjcmommcccimonmkkgc"
						"cimonmkigeeeeechjjhcjloljchhhhchjjjhcabbachhhhhcffffcffffcmomcmommceeechjjhcaaaacccimonmkigc"
						"cimonmkkghjjjhchjjhcjloljcjoljchjjjhcabbacjloljcfnffcfnffceeeceeeechjjchjjhcabbacecimonmkkgc"
						"cimonmkighjjehcmommcmommmcjoohcmommmcmommcjlohjcfnnfcfnnfcdldcdlddchjjcmommcabbaceeimonmkigc"
						"cimggmkkghjjjhceeeechhhhhcjoljceeeeecaaaacjloljcfnffcfnffcdldcdllechjjceeeecabbacccimggmkkgc"
						"cignmgkighjjehchjjhcjloljcjoohchjjjhcabbacjlohjcfnnfcfnnfcdldcdlddchjjchjjhcabbacccignmgkigc"
						"cimoomkkghjjjhchjjecjlohjcjoljchjjehcabbacjloljcfnffcfnffcdldcdllechjjchjjecabbacecimoomkkgc"
						"cimonmkighjjehchjjhcjloljcjoohchjjjhcabbacjlohjcfnnfcfnnfcdldcdlddchjjchjjhcabbaceeimonmkigc"
						"cimonmkkghjjjhchjjhcjloljcjoljchjjjhcabbacjloljcfnffcfnffcdldcdlddchjjchjjhcabbacccimonmkkgc"
						"cimonmkigmommmcmommcmommmcmommcmommmcmommcmommmcmommcmommcmomcmommcmomcmommcmommcccimonmkigc"
						"cimonmkkghjjjhchjjhcjloljcjoljchjjjhcabbacjloljcfnffcfnffcdldcdlddchjjchjjhcabbacecimonmkkgc"
						"cimonmkighjjjhchjjhcjloljcjoljchjjjhcabbacjloljcfnffcfnffcdldcdlddchjjchjjhcabbaceeimonmkigc"
						"cimonmkkghjjjhchjjhcjloljcjoljchjjjhcabbacjloljcfnffcfnffcdldcdlddchjjchjjhcabbacccimonmkkgc"
						"cimonmkignnnnnnnnngnnnnnnnnnnnnnnngnnnnnnnnnnnnnnngnnnnnnnnnnnnnnngnnnnnnnnnnnnnnnnimonmkigc"
						"cimonmkkgooooooooognoooooooooooooognoooooooooooooognoooooooooooooognoooooooooooooooimonmkkgc"
						"cimonmkigmmmmmmmmmgmmmmmmmmmmmmmmmgmmmmmmmmmmmmmmmgmmmmmmmmmmmmmmmgmmmmmmmmmmmmmmmmimonmkigc"
						"cimonmkkgkkkkkkkkkgkkkkkkkkkkkkkkkgkkkkkkkkkkkkkkkgkkkkkkkkkkkkkkkgkkkkkkkkkkkkkkkkimonmkkgc"
						"cimonmkigkikikikikgkikikikikikikikgkikikikikikikikgkikikikikikikikgkikikikikikikikiimonmkigc"
						"cimonmkkgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggimonmkkgc"
						"cimonmkigccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimonmkigc"
						"cimggmkkgccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccimggmkkgc"
						"cignmgkigcffccmmmccccccccccccccccccccccccccccccccccmmmmccbbbbccdddccllllcccccccddccignmgkigc"
						"cimoomkkgfnfcmommccecececececjjjcececececececllllcmmommcabbbacdlddcjloljcececedldccimoomkkgc"
						"cimonmkigfnfcmommceeeeeeeeeehjjhceeeeeeeeeeejloljcmmommcabbbacdlddcjloljceeeeedldceimonmkigc"
						"cimonmkkgmomcmommccjjjcccccchjjhccbbbbccmmmcjloljcmommmcmommmcmommcmommmccdddcmomccimonmkkgc"
						"cimonmkigfffciiiichjjhccccccmommcabbbacmommcmommmciiiiicaaaaaceeeechhhhhcdlddceeeccimonmkigc"
						"cimonmkkgfnfcmommchjjhcececeeeeecabbbacmommchhhhhcmmommcabbbacdlddcjloljcdlddcdldccimonmkkgc"
						"cimonmkigfnfcmooicmommceeeeehjjhcmommmcmommcjloljcmmoimcabbaacdllecjlohjcmommcdldceimonmkigc"
						"cimonmkkgfnfcmommceeeecccccchjjecaaaaaciiiicjlohjcmmommcabbbacdlddcjloljceeeecdldccimonmkkgc"
						"cimonmkigfnfcmooichjjhcccccchjjhcabbbacmommcjloljcmmoimcabbaacdllecjlohjcdlddcdldccimonmkigc"
						"cimonmkkgfnfcmommchjjecececehjjecabbaacmooicjlohjcmmommcabbbacdlddcjloljcdllecdldccimonmkkgc"
						"cimonmkigfnfcmooichjjhceeeeehjjhcabbbacmommcjloljcmmoimcabbaacdllecjlohjcdlddcdldceimonmkigc"
						"cimonmkkgfnfcmommchjjhcccccchjjhcabbbacmommcjloljcmmommcabbbacdlddcjloljcdlddcdldccimonmkkgc"
						"cimonmkigmomcmommcmommccccccmommcmommmcmommcmommmcmommmcmommmcmommcmommmcmommcmomccimonmkigc"
						"cimonmkkgfnfcmommchjjhcececehjjhcabbbacmommcjloljcmmommcabbbacdlddcjloljcdlddcdldccimonmkkgc"
						"cimonmkigfnfcmommchjjhceeeeehjjhcabbbacmommcjloljcmmommcabbbacdlddcjloljcdlddcdldceimonmkigc"
						"cggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggc"
						"cooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooc"
						"cmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmc"
						"ckkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkc"
						"cikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikc"
						"ccggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggcc"
						".cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc."
					},
					{	// counter
						112, 52, { 0x242424, 0x6c486c, 0x6c6c90, 0x900000, 0x902400, 0x906c90, 0xb44800, 0xb490b4, 0xb4b4d8, 0xd8b4d8, 0xd8d8fc, 0xfc9000, 0xfcb46c, 0xfcd8fc, 0xfcfcfc },
						".............aaaaaaaa.............................................aaaa.........................................."
						"............dddmdddddd................................oooooooooooooooooooooooooooo.............................."
						"............dddmdddddd................................gggggggggggggggggggggggggggg.............................."
						"............dddmdddddddd................................bbkkookkkkiiiiiiccccccbb................................"
						"............dddmdddddddd................................bbkkookkkkiiiiiiiiccccbb................................"
						"............lllllllllldd.............................cccbbkkookkkkiiiiiiccccccbbccc............................."
						"............dddmdddddddd.............................cccbbkkookkkkiiiiiiiiccccbbccc............................."
						"............dddmdddddddd................................bbkkookkkkiiiiiiccccccbb................................"
						"............dddmdddddd..................................bbkkookkkkiiiiiiiiccccbb................................"
						"............dddmdddddd..................................bbkkookkkkiiiiiiccccccbb................................"
						"............dddmdddddd..................................aaaaaaaaaaaaaaaaaaaaaaaa................................"
						".aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
						"akkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkka"
						"aooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooa"
						"aooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooa"
						"akkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkka"
						"aikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikikika"
						"acccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccca"
						"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
						"a..nnnnnnnnnnnnnnnnnnnnnnnnnaannnnnnnnnnnnnnnnnnnnnnnnnaakooooooooooooooooooooooocaannnnnnnnnnnnnnnnnnnnnnnnnaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakiiiiiiiiiiiiiiiiiiiiiiicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhhhhhffffbaaffnjjjjhhhhhhhhhhhhhffffbaakiimeeiimeeiimeeiimeeiiicaaffnjjjjhhhhhhhhhhhhhffffbaaa"
						"a..ffnbbjjjjhhhhhhhhhhbbfffbaaffnbbjjjjhhhhhhhhhhbbfffbaakiieleiieleiieleiieleiiicaaffnbbjjjjhhhhhhhhhhbbfffbaaa"
						"a..ffbjhbjhhhhhhhhhhhbjhbffbaaffbjhbjhhhhhhhhhhhbjhbffbaakiieeeiieeeiieeeiieeeiiicaaffbjhbjhhhhhhhhhhhbjhbffbaaa"
						"a..ffnnnjjjjhhhhhhhhhhnnfffbaaffnnnjjjjhhhhhhhhhhnnfffbaakiiiiiiiiiiiiiiiiiiiiiiicaaffnnnjjjjhhhhhhhhhhnnfffbaaa"
						"a..ffnjjjjhhhhhhhhhhhhhffffbaaffnjjjjhhhhhhhhhhhhhffffbaakiiiiiiiiiiiiiiiiiiiiiiicaaffnjjjjhhhhhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakiaaaaaaaaaaaaaaaaaaaaaicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhhhhhffffbaaffnjjjjhhhhhhhhhhhhhffffbaakiaeeeoogeoeeeeeeeeeeeaicaaffnjjjjhhhhhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhmlehhfffbaaffnjjjjjjhhhhhhhmlehhfffbaakiaeeeeoogeoeeeeeeeeeeaicaaffnjjjjmlehhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhmlehffffbaaffnjjjjhhhhhhhhhmlehffffbaakiaeeeeeoogeoeeeeeeeeeaicaaffnjjjjmlehhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhmlehhfffbaaffnjjjjjjhhhhhhhmlehhfffbaakiaeeeeeeoogeoeeeeeeeeaicaaffnjjjjmlehhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhmlehffffbaaffnjjjjhhhhhhhhhmlehffffbaakiaeeeeeeeoogeoeeeeeeeaicaaffnjjjjmlehhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhmlehhfffbaaffnjjjjjjhhhhhhhmlehhfffbaakiaeeeeeeeeoogeoeeeeeeaicaaffnjjjjmlehhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhmlehffffbaaffnjjjjhhhhhhhhhmlehffffbaakiaeeeeeeeeeoogeoeeeeeaicaaffnjjjjmlehhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhmlehhfffbaaffnjjjjjjhhhhhhhmlehhfffbaakiaeeeeeeeeeeoogeoeeeeaicaaffnjjjjmlehhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhheeehffffbaaffnjjjjhhhhhhhhheeehffffbaakiaeeeeeeeeeeeoogeoeeeaicaaffnjjjjeeehhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakiaeeeeeeeeeeeeoogeoeeaicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhhhhhffffbaaffnjjjjhhhhhhhhhhhhhffffbaakiaeeeeeeeeeeeeeoogeoeaicaaffnjjjjhhhhhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakiaeeeeeeeeeeeeeeoogeoaicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhhhhhffffbaaffnjjjjhhhhhhhhhhhhhffffbaakiaeeeeeeeeeeeeeeeoogeaicaaffnjjjjhhhhhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakiaegegegegegegegegoogaicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnbbjjhhhhhhhhhhhhbbfffbaaffnbbjjhhhhhhhhhhhhbbfffbaakiagggggggggggggggggooaicaaffnbbjjhhhhhhhhhhhhbbfffbaaa"
						"a..ffbjhbjjjhhhhhhhhhbjhbffbaaffbjhbjjjhhhhhhhhhbjhbffbaakiaglglglglglglglglgloaicaaffbjhbjjjhhhhhhhhhbjhbffbaaa"
						"a..ffnnnjjhhhhhhhhhhhhnnfffbaaffnnnjjhhhhhhhhhhhhnnfffbaakialllllllllllllllllllaicaaffnnnjjhhhhhhhhhhhhnnfffbaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakiaoooooooooooooooooooaicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnjjjjhhhhhhhhhhhhhffffbaaffnjjjjhhhhhhhhhhhhhffffbaakiaaaaaaaaaaaaaaaaaaaaaicaaffnjjjjhhhhhhhhhhhhhffffbaaa"
						"a..ffnjjjjjjhhhhhhhhhhhhfffbaaffnjjjjjjhhhhhhhhhhhhfffbaakioooooooooooooooooooooicaaffnjjjjjjhhhhhhhhhhhhfffbaaa"
						"a..ffnfjfjfhfhfhfhfhfhfffffbaaffnfjfjfhfhfhfhfhfhfffffbaakiiiiiiiiiiiiiiiiiiiiiiicaaffnfjfjfhfhfhfhfhfhfffffbaaa"
						"a..bbbbbbbbbbbbbbbbbbbbbbbbbaabbbbbbbbbbbbbbbbbbbbbbbbbaakiiiiiiiiiiiiiiiiiiiiiiicaabbbbbbbbbbbbbbbbbbbbbbbbbaaa"
						"a..faaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaf..a"
						".aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
						"................................................................................................................"
					},
					{	// sofa
						96, 40, { 0x240048, 0x242424, 0x48006c, 0x6c00b4, 0x902400, 0x9048d8, 0xb44800, 0xb490fc, 0xd86c00, 0xfc9000, 0xfcb46c, 0xfcfcfc },
						"................................................................................................"
						".........bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb........"
						".........ahhhhhhhhhhhhhhhhhhhhhhhhhahhhhhhhhhhhhhhhhhhhhhhhhhahhhhhhhhhhhhhhhhhhhhhhhhha........"
						".........ahllllllllllllllllllllllllahllllllllllllllllllllllllahlllllllllllllllllllllllla........"
						".........ahllllllllllllllllllllllllahllllllllllllllllllllllllahlllllllllllllllllllllllla........"
						".........ahhhhhhhhhhhhhhhhhhhhhhhhhahhhhhhhhhhhhhhhhhhhhhhhhhahhhhhhhhhhhhhhhhhhhhhhhhha........"
						".........ahffffffffffffffffffffffffahffffffffffffffffffffffffahffffffffffffffffffffffffa........"
						".........ahffffffffffffffffffffffffahffffffffffffffffffffffffahffffffffffffffffffffffffa........"
						".bbbbbbbbbbb.ffffffffffffffffffffffahffffffffffffffffffffffffahffffffffffffffffffff.bbbbbbbbbbb."
						"blllllllllllbffffffffaaffffffffffffahffffffffffaaffffffffffffahffffffffffaaffffffffblllllllllllb"
						"bhhhhhhhhhhhbfffffffflaffffffffffffahfffffffffflaffffffffffffahfffffffffflaffffffffbhhhhhhhhhhhb"
						"bfffffffffffbdfdfdfdfdfdfdfdfdfdfdfahdfdfdfdfdfdfdfdfdfdfdfdfahdfdfdfdfdfdfdfdfdfdfbfffffffffffb"
						"bdfdfdfdfdfdbdfdfdfdfdfdfdfdfdfdfdfahdfdfdfdfdfdfdfdfdfdfdfdfahdfdfdfdfdfdfdfdfdfdfbdfdfdfdfdfdb"
						"bcccccccccccbddddddddddddddddddddddahddddddddddddddddddddddddahddddddddddddddddddddbcccccccccccb"
						"bcfchhffdhcabddddddddddddddddddddddahddddddddddddddddddddddddahddddddddddddddddddddbcfchhffdhcab"
						"bcfchhfffhcabddddddddddddddddddddddahddddddddddddddddddddddddahddddddddddddddddddddbcfchhfffhcab"
						"bcfchhffdhcabcdcdcdcdcdcdcdcdcdcdcdahcdcdcdcdcdcdcdcdcdcdcdcdahcdcdcdcdcdcdcdcdcdcdbcfchhffdhcab"
						"bcfchhfffhcabcdcdcdcdcdcdcdcdcdcdcdahcdcdcdcdcdcdcdcdcdcdcdcdahcdcdcdcdcdcdcdcdcdcdbcfchhfffhcab"
						"bcflhhhhhdcabcccfcccfcccfcccfcccfccaccfcccfcccfcccfcccfcccfccaccfcccfcccfcccfcccfccbcflhhhhhdcab"
						"bcflhhfffdcabbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbcflhhfffdcab"
						"bcflhhffddcablllllllllllllllllllllllllllllllllllallllllllllllllllllllllllllllllllllbcflhhffddcab"
						"bcflhhfffdcabhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhahhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhbcflhhfffdcab"
						"bcflhhffddcabfffffffffffffffffffffffffffffffffffahfffffffffffffffffffffffffffffffffbcflhhffddcab"
						"bcflhhfffdcabfffffffffffffffffffffffffffffffffffahfffffffffffffffffffffffffffffffffbcflhhfffdcab"
						"bcflhhffddcabfffffffffffffffffffffffffffffffffffahfffffffffffffffffffffffffffffffffbcflhhffddcab"
						"bcflhhfffdcabdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdahdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdbcflhhfffdcab"
						"bcflhhffddcabdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdahdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdfdbcflhhffddcab"
						"bcflhhfffdcabdddddddddddddddddddddddddddddddddddahdddddddddddddddddddddddddddddddddbcflhhfffdcab"
						"bcflhhffddcabcdcfcdcfcdcfcdcfcdcfcdcfcdcfcdcfcdcadcfcdcfcdcfcdcfcdcfcdcfcdcfcdcfcdcbcflhhffddcab"
						"bcflhhfffdcabcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcadcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcbcflhhfffdcab"
						"bcflhhffddcabllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllllbcflhhffddcab"
						"bcflhhfffdcabjjjjjjjeejjjjjjjjjjjjjjeejjjjjjjjjjjjjjeejjjjjjjjjjjjjjeejjjjjjjjjjjjjbcflhhfffdcab"
						"bcflhhffddcabiiiiiiekjeiiiiiiiiiiiiekjeiiiiiiiiiiiiekjeiiiiiiiiiiiiekjeiiiiiiiiiiiibcflhhffddcab"
						"bcflhhfffdcabgigigiglligigigigigigiglligigigigigigiglligigigigigigiglligigigigigigibcflhhfffdcab"
						"bcflhhffddcabeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeebcflhhffddcab"
						".bbbbbbbbbbb.bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb.bbbbbbbbbbb."
						"....gkljie............................................................................gkljie...."
						"....gkljie............................................................................gkljie...."
						"....gkljie............................................................................gkljie...."
						"....bbbbbb............................................................................bbbbbb...."
					},
					{	// shower
						48, 86, { 0x242424, 0x244890, 0x482448, 0x4890d8, 0x6c486c, 0x6c6c90, 0x6cb4fc, 0x906c90, 0x90d8fc, 0xb490b4, 0xb4b4d8, 0xd8b4d8, 0xd8d8fc, 0xfcd8fc, 0xfcfcfc },
						".aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
						"alllllllllllllllllllllllllllllllllllllllllllllla"
						"annnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnna"
						"allllllleelllllllllllleelllllllllllleellllllllla"
						"alllllleljelllllllllleljelllllllllleljelllllllla"
						"ajjjjjjjnnjjjjjjjjjjjjnnjjjjjjjjjjjjnnjjjjjjjjja"
						"ajjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjja"
						"ahjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhja"
						"aeeeeaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaeeeea"
						"ahnjhcggggggbgggggggbfomkeggbgggggggbggggghnjhca"
						"ahnjhcdiidddbgdiidddbfomkeddbgdiidddbgdiidhnjhca"
						"ahnjhcdiddddbgdiddddbfomkeddbgdiddddbgdiddhnjhca"
						"ahnjhcddddddbgddddddbfomkeddbgddddddbgddddhnjhca"
						"ahnjhcddddddbgddddddbfomkeddbgddddddbgddddhnjhca"
						"ahnjhcbdbdbdbgbdbdbdbfomkebdbgbdbdbdbgbdbdhnjhca"
						"ahnjhcddddddbgddddddbfomkeddbgddddddbgddddhnjhca"
						"ahnjhcbbbbbbbbbbbmmmmmmmmmmmmmbbbbbbbbbbbbhnjhca"
						"ahnjhcggggggbggggoooooooooooooggggggbggggghnjhca"
						"ahnjhcdiidddbgdiikkkkkkkkkkkkkdiidddbgdiidhnjhca"
						"ahnjhcdiddddbgdidfffffffffffffdiddddbgdiddhnjhca"
						"ahnjhcddddddaoooooooooooooooooooooadbgddddhnjhca"
						"ahnjhcddddddammmmmmmmmmmmmmmmmmmmmadbgddddhnjhca"
						"ahnjhcbdbdbdafkfkfkfkfkfkfkfkfkfkfadbgbdbdhnjhca"
						"ahnjhcddddddaeeeeeeeeeeeeeeeeeeeeeadbgddddhnjhca"
						"ahnjhcbbbbbbbbmaamaamaamaamaamaambbbbbbbbbhnjhca"
						"ahnjhcggggggbgggggggbgggggggbgggggggbggggghnjhca"
						"ahnjhcdiidddbgdiidddbgdiidddbgdiidddbgdiidhnjhca"
						"ahnjhcdiddddbgdididdbgdiddddbodididdbgdiddhnjhca"
						"ahnjhcddddddbgodddddogddddddbiddddddbgddddhnjhca"
						"ahnjhcddddddbgidddddogddidodbgidodddbgddddhnjhca"
						"ahnjhcbdbdbdbgbdbdbdigbdbdidbgbdodbdbgbdbdhnjhca"
						"ahnjhcddddddbgdidoddbidodddibgddidddbgddddhnjhca"
						"ahnjhcbbbbbbbbbbbibbbbbobbbbbobbbbbbbbbbbbhnjhca"
						"ahnjhcggggggbgogggigbggiggggbiggggggbggggghnjhca"
						"ahnjhcdiidddbgoiidddogdiidodbgdiidddbgdiidhnjhca"
						"ahnjhcdiddddbgiiddddigdiddodbgiiodddbgdiddhnjhca"
						"ahnjhcddddddbgdddoddbgddddidbgddidddbgddddhnjhca"
						"ahnjhcddddddbgdddoddbidodddibodddiddbgddddhnjhca"
						"ahnjhcbdbdbdbgbdbibdbgbibdbdbobdbdbdbgbdbdhnjhca"
						"ahnjhcddaaaadgodddidogddidddbiddddddaaaaddhnjhca"
						"ahnjhcbaccccabibbbbbobbbbbobbbbbobbabbbbabhnjhca"
						"ahnjhcgaclccaggiggggigggggigbgggoggabmbbaghnjhca"
						"ahnjhcdaccccagdiioddbgdoidddbgdiiddabddbadhnjhca"
						"ahnjhcdaccccagdididdbgdodddibodididabbbbadhnjhca"
						"ahnjhcddaaaadgodddddbgdiddddbiddddddaaaaddhnjhca"
						"ahnjhcddddddbgodddidogddidodbgidddddbgddddhnjhca"
						"ahnjhcbdbdbdbgidbdbdigbdbdodbgbdodbdbgbdbdhnjhca"
						"ahnjhcddddddbgdidoddbiddddidbgddidddbgddddhnjhca"
						"ahnjhcbbbbbbbbbbbobbbbbobbbbbobbbbbbbbbbbbhnjhca"
						"ahnjhcggggggbggggiggbggiggggbogggiggbggggghnjhca"
						"ahnjhcdiidddbgoiidddogdiidddbidiidddbgdiidhnjhca"
						"ahnjhcdiddddbgiiddddogdiidodbgiiodddbgdiddhnjhca"
						"ahnjhcddddddbgddddddigddddidbgddodddbgddddhnjhca"
						"ahnjhcddddddbgdidoddbidodddibgddidddbgddddhnjhca"
						"ahnjhcbdbdbdbgbdbibdbgbobdbdbobdbdbdbgbdbdhnjhca"
						"ahnjhcddddddbodddiddbgdiddddbiddddddbgddddhnjhca"
						"ahnjhcbbbbbbbobbbbbobbbbbbobbbbbbbbbbbbbbbhnjhca"
						"ahnjhcggggggbigggggibgggggogbgiggoggbggggghnjhca"
						"ahnjhcdiidddbgdiodddbgdiididbgdiiiddbgdiidhnjhca"
						"ahnjhcdiddddbgdiodddigdodddibodiddidbgdiddhnjhca"
						"ahnjhcddddddbgddidddbgdiddddboddddddbgddddhnjhca"
						"ahnjhcddddddbodddidobgddidddbiddddddbgddddhnjhca"
						"ahnjhcbdbdbdbibdbdbobgbdbdodbgbdbobdbgbdbdhnjhca"
						"ahnjhcddddddbgiddddibgddddidbgdddoddbgddddhnjhca"
						"ahnjhcbbbbbbbbbbobbbbbbobbbbbbbbbibbbbbbbbhnjhca"
						"ahnjhcggggggbgggigggbggogggiboggggigbggggghnjhca"
						"ahnjhcdiidddbodiidddbgdiidddbidiidddbgdiidhnjhca"
						"ahnjhcdiddddbodididobgdiidodbgiiddddbgdiddhnjhca"
						"ahnjhcddddddbidddddibgddddodbgdddoddbgddddhnjhca"
						"ahnjhcddddddbgidodddigddddidbgdddiddbgddddhnjhca"
						"ahnjhcbdbdbdbgbdodbdbgbobdbdbobdbdbdbgbdbdhnjhca"
						"ahnjhcddddddbgddidddbgdiddddboddddidbgddddhnjhca"
						"ahnjhcbbbbbbbobbbbbobbbbbbbbbibbbbbbbbbbbbhnjhca"
						"ahnjhcggggoibigoioiobgggigogbgiggooibggggghnjhca"
						"ahnjhcdiidddbgdiiddibgoiididbgdiioddbgdiidhnjhca"
						"ahnjhcdiddddbgiiodddigdodddibgdioiddbgdiddhnjhca"
						"ahnjhaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaanjhca"
						"annnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnna"
						"alllllllllllllllllllllllllllllllllllllllllllllla"
						"allllllleelllllllllllleelllllllllllleellllllllla"
						"ajjjjjjeljejjjjjjjjjjeljejjjjjjjjjjeljejjjjjjjja"
						"ajjjjjjjnnjjjjjjjjjjjjnnjjjjjjjjjjjjnnjjjjjjjjja"
						"ahjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhjhja"
						"ahhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhhha"
						"aeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeea"
						".aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa."
					},
					{	// bed
						84, 36, { 0x00246c, 0x0048b4, 0x242424, 0x2490d8, 0x6c6c90, 0x6cd8fc, 0x902400, 0xb44800, 0xb4b4d8, 0xd86c00, 0xd8d8fc, 0xfc9000, 0xfcb46c, 0xfcfcfc },
						"..nnnnnn............................................................................"
						"..llllll............................................................................"
						"..hhhhhh............................................................................"
						"..ciniec............................................................................"
						"..ciniec............................................................................"
						"..ciniec............................................................................"
						"..ciniec....................................................................nnnnnn.."
						"..ciniec....................................................................llllll.."
						"..ciniec....................................................................hhhhhh.."
						"..ciniec....................................................................ciniec.."
						"..cinieccccccccccccccccc....................................................ciniec.."
						"..ciniecnnnnnnnnnnnnnnnnc...................................................ciniec.."
						"..ciniecnnkkknnnnnnnnnnnc...................................................ciniec.."
						"..ciniecnnnnnnnnnnnnnnnnc...................................................ciniec.."
						"..cinieckkkkkkkkkkkkkkkkc...ccccccccccccccccccccccccccccccccccccccccccccccccciniec.."
						"..cinieckkkkkkkkkkkkkkkkc..cffffffffffffffffffffffffffffffffffffffffffffffffciniec.."
						"..cinieckikikikikikikikicnnnnnnnnnnnbdnnnnnnbdnnnnnnbdnnnnnnbdnnnnnnbdnnnnnnciniec.."
						"..cinieciiiiiiiiiiiiiiiicnnnffffffffbfffffffbfffffffbfffffffbfffffffbfffffffciniec.."
						"..cinieciiiiiiiiiiiiiiiickkkddddddddbdddddddbdddddddbdddddddbdddddddbdddddddciniec.."
						"..cinieccccccccccccccccc.kkkddddddddbfddddddbfddddddbfddddddbfddddddbfddddddciniec.."
						"..ciniecnnnnnnnnnnnnnkkkkkkkddddddddbdddddddbdddddddbdddddddbdddddddbdddddddciniec.."
						"..ciniecfffffffffffffikikikibdbdbdbdbfbdbdbdbfbdbdbdbfbdbdbdbfbdbdbdbfbdbdbdciniec.."
						"..ciniecdddddddddddddiiiiiiibbbbbbbbbdbbbbbbbdbbbbbbbdbbbbbbbdbbbbbbbdbbbbbbciniec.."
						"..ciniecdddddddddddddeeeeeeeababababbfabababbfabababbfabababbfabababbfabababciniec.."
						"..ciniecbdbdbdbdbdbdbdbdbdbcaaaaaaaabdaaaaaabdaaaaaabdaaaaaabdaaaaaabdaaaaaaciniec.."
						"..ciniecbbbbbbbbbbbbbbbbbbbcbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbciniec.."
						"..ciniecnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnnnnnggnnnnnnnnnnciniec.."
						"..cinieclllllllgmlgllllllllllllgmlgllllllllllllgmlgllllllllllllgmlglllllllllciniec.."
						"..ciniechjhjhjhjnnhjhjhjhjhjhjhjnnhjhjhjhjhjhjhjnnhjhjhjhjhjhjhjnnhjhjhjhjhjciniec.."
						"..ciniecggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggciniec.."
						"..ciniecccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccciniec.."
						"..ciniec....................................................................ciniec.."
						"..ciniec....................................................................ciniec.."
						"..hmhhhh....................................................................hmhhhh.."
						"..hhhhhh....................................................................hhhhhh.."
						"..cccccc....................................................................cccccc.."
					},
					{	// cabinet
						40, 50, { 0x004800, 0x242424, 0x242490, 0x2448d8, 0x48486c, 0x6c0000, 0x6c6c90, 0x900000, 0xb44800, 0xb4b4d8, 0xd8d8fc, 0xfc0000, 0xfc9000, 0xfcb46c, 0xfcfcfc },
						".bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
						"boooooooooooooooooooooooooooooooooooooob"
						"bjjjoookkkkkkkkkkkkkkkkkkkkkkjjjjjjjjggb"
						"bjeeoookkkkkkkkkkkkkkkkkkkkkkkkkjjjeeggb"
						"bekjegggggggggggggggggggggggggggggekjegb"
						"bjooogoooooooooooooooooooooooooooogooggb"
						"bjjjogoooooooooooooooooooooooooooogjjggb"
						"bjjjogoooooooooooonllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogooooooonlllllllllllllooooooogjjggb"
						"bjjjogooooooollllllllllllllooooooogjjggb"
						"bjjjogooooooollllllllllllllooooooogjjggb"
						"bjjjogooooooohhhhhllllhhhhhooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooolllloooooooooooogjjggb"
						"bjjjogoooooooooooohhhhoooooooooooogjjggb"
						"bjjjogoooooooooooooooooooooooooooogjjggb"
						"bjjjogoooooooooooooooooooooooooooogjjggb"
						"bjjjoggggggggggggggggggggggggggggggjjggb"
						"bjeeoookkkkkkkkkkkkkkkkkkkkkkjjjjjjeeggb"
						"bekjeookkkkkkkkkkkkkkkkkkkkkkkkkjjekjegb"
						"bjoooggggggggggggggggggggggggggggggooggb"
						"bjjjogbbbbbbbbbbbbbbbbbbbbbbbbbbbbgjjggb"
						"bjjjogbbbbbbbbbbbbbbbbbbbbjjbbjbbbgjjggb"
						"bjjjogbbbokkbbbokkbbbokkbbbokkbbbbgjjggb"
						"bjjjogbbbkkkbbbkkkbbbkkkjjbkjkbbbbgjjggb"
						"bjjjogbbbkkkbbbkkkbbbkkkbbbkkkbbbbgjjggb"
						"bjjjogbbhnlhfbajaaabdkjjcbjommibbbgjjggb"
						"bjjjogbbhnlhfbajaaabdkgdcbmommibbbgjjggb"
						"bjjjogbbhnlhfbajaaabjjgdjbmommibbbgjjggb"
						"bjjjogbbhnlhfbajaaabdkgdcbmommibbbgjjggb"
						"bjjjogbbhooofbaooojjdojocbmoooibbbgjjggb"
						"bjjjogbbhooofbaoooabdooocbmoooibbbgjjggb"
						"bjjjogbbhnlhfbajjjabjkgdcbmommibbbgjjggb"
						"bjjjogbbhnlhfbajaaabdkgdcbmommibbbgjjggb"
						"bjjjogbbhnlhfbajaaabdkgdcbmommibbbgjjggb"
						"bjjjogbbhnlhfbajaaabdkgdcbmommibbbgjjggb"
						"bjjjogbbbbbbbbbbbbbbbbbbbbbbbbbbbbgjjggb"
						"bjeeogoooooooooooooooooooooooooooogeeggb"
						"bekjeookkkkkkkkkkkkkkkkkkkkkkjjjjjekjegb"
						"bjoooookkkkkkkkkkkkkkkkkkkkkkkkkjjjooggb"
						"bjjjoookkkkkkkkkkkkkkkkkkkkkkjjjjjjjjggb"
						"bjjjoookkkkkkkkkkkkkkkkkkkkkkkkkjjjjjggb"
						"bggggggggggggggggggggggggggggggggggggggb"
						".bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb."
					}
				};

				Bitmap gReal[MONITOR];

				void put(Bitmap& target, const Bitmap& source, int x, int y)
				{
					for (int k = std::max(0, -y); k < source.getHeight() && y + k < target.getHeight(); ++k)
					{
						for (int i = std::max(0, -x); i < source.getWidth() && x + i < target.getWidth(); ++i)
						{
							const uint32 pixel = source.getPixel(i, k);
							if ((pixel >> 24) >= 0x80)
								target.setPixel(x + i, y + k, pixel);
						}
					}
				}
			}

			void unpack()
			{
				if (!gReal[POSTER].empty())
					return;
				const uint32 COLORS = 0x0a909c;		// The Flying Battery's
				Vec2i origin;
				const RomSprite robotnik = { { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x76, 0 } }, 0x069e80, { { 0x06847c, 0x8466, 0, 0, 0, 0x200 } } };
				romsprites::draw(robotnik, false, gReal[POSTER], &origin);
				const RomSprite bombs = { { { ArtLoad::Type::NEMESIS, 0x14dbc0, 0x5ca0 } }, COLORS, { { 0x03c78e, 0x232b, 0, 0, 0, 0x100 } } };
				const uint8 FRAMES[3] = { 0, 1, 2 };
				romsprites::drawFrames(bombs, FRAMES, 3, [&](int k, Bitmap& bitmap, const Vec2i&)  { gReal[BOX + k] = bitmap; });
				const RomSprite drum = { { { ArtLoad::Type::NEMESIS, 0x14dbc0, 0x5ca0 } }, COLORS, { { 0x03c328, 0x231b, 0, 0, 0, 0x100 } } };
				romsprites::draw(drum, false, gReal[DRUM], &origin);
				const RomSprite screw = { { { ArtLoad::Type::NEMESIS, 0x14c926, 0x6f20 } }, COLORS, { { 0x03bd8e, 0x23d2, 0, 0, 0, 0x100 } } };
				romsprites::draw(screw, false, gReal[SCREW], &origin);
				const RomSprite magnet = { { { ArtLoad::Type::NEMESIS, 0x14c926, 0x6f20 } }, COLORS, { { 0x03b4de, 0x2443, 0, 0, 0, 0x100 } } };
				romsprites::draw(magnet, false, gReal[MAGNET], &origin);
			}

			void release()
			{
				for (Bitmap& bitmap : gReal)
					bitmap.clear();
			}

			void paint(Bitmap& target, int x, int y, int room)
			{
				for (const Thing& thing : THINGS)
				{
					if (thing.mRoom != room)
						continue;
					if (thing.mKind == MONITOR)
					{
						gear::SpriteFrame frame;
						if (gear::drawMonitor(thing.mFrame, frame))
							put(target, frame.mBitmap, x + thing.mX, y + thing.mY - frame.mBitmap.getHeight());
						continue;
					}
					if (thing.mKind < NUM_REAL)
					{
						const Bitmap& source = gReal[thing.mKind];
						put(target, source, x + thing.mX, y + thing.mY - (thing.mHangs ? 0 : source.getHeight()));
						continue;
					}
					const Painted& painted = PAINTED[thing.mKind - NUM_REAL];
					const char* pixel = painted.mPixels;
					for (int k = 0; k < painted.mHeight; ++k)
					{
						for (int i = 0; i < painted.mWidth; ++i, ++pixel)
						{
							const int toX = x + thing.mX + i;
							const int toY = y + thing.mY - painted.mHeight + k;
							if (*pixel != '.' && toX >= 0 && toY >= 0 && toX < target.getWidth() && toY < target.getHeight())
								target.setPixel(toX, toY, gear::rgb(painted.mColors[*pixel - 'a']));
						}
					}
				}
			}
		}
	}
}

#endif
