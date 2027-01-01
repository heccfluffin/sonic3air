/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the monitors in Eggspionage (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyIcons.h"
#include "sonic3air/menu/N3DSGearActors.h"

#include "oxygen/helper/FileHelper.h"


namespace n3ds
{
	namespace spygame
	{
		namespace icons
		{
			namespace
			{
				using gear::rgb;
				using gear::mix;

				const int ART_SIZE = 14;
				// In the order of "Work"
				const char* const ART[NUM_WORKS] =
				{
					// Pump up the balloon
					"....RRRRR....." "...RWRRRRr...."
					"..RWRRRRRrr..." "..RWRRRRRrr..."
					"..RRRRRRRrr..." "..RRRRRRrrr..."
					"...RRRRrrr...." "....RRrrr....."
					".....rrr......" "......W......."
					".....W........" "......W......."
					".......W......" "......W.......",
					// Feed the Flickies
					".....BBBB....." "....BBBBBB...."
					"...BBWWBBBb..." "...BWKWBBBb..."
					".OOBWKWBBBb.BB" "OOOOBBBBBBbBBb"
					".OOBWWWBBBBBb." "...WWWWWBBBb.."
					"...WWWWWBbb..." "....WWWWbb...."
					".....WWb......" ".....O.O......"
					"....OO.OO....." "..............",
					// Set the course
					"....WWWWWW...." "..WWLLLLLLWW.."
					".WLL..RR..LLW." ".WL...RR...LW."
					"WL...RRRr...LW" "WL...RRRr...LW"
					"WL..RRRRrr..LW" "WL..CCCCBB..LW"
					"WL...CCCB...LW" "WL...CCCB...LW"
					".WL...CB...LW." ".WLL..CB..LLW."
					"..WWLLLLLLWW.." "....WWWWWW....",
					// Answer the phone
					".............." "..RRRRRRRRRR.."
					".RWRRRRRRRRRr." ".RRRr....RRRr."
					".RRr.RRRR.RRr." "....RRRRRr...."
					"...RRWWWWRr..." "..RRWLKKLWRr.."
					"..RRWKLLKWRr.." "..RRWKLLKWRr.."
					"..RRWLKKLWRr.." ".RRRRWWWWRRrr."
					".RRRRRRRRRrrr." "..............",
					// Try the slot machine
					".............." "..YYYYYYYYYY.."
					"..YRRRRRRRRY.." "..YRRRRRRRRY.."
					"..YYYYYYRRRY.." "......YRRRY..."
					".....YRRRY...." ".....YRRY....."
					"....YRRRY....." "....YRRY......"
					"....YRRY......" "....YRRY......"
					"....YYYY......" "..............",
					// Change the light bulbs
					"....YYYYYY...." "...YWWYYYYY..."
					"..YWWYYYYYYy.." "..YWYYYYYYYy.."
					"..YYYOYYOYYy.." "..YYYYOOYYYy.."
					"...YYYOOYYy..." "....YYOOYy...."
					".....YOOy....." ".....GWWG....."
					".....DGGD....." ".....GWWG....."
					".....DGGD....." "......DD......",
					// Water the palm trees
					"...EEE..EEEe.." "..EEEEEEEEEEe."
					".EEe.EEEe..EEe" ".Ee.EEeEEe..Ee"
					".e.EEe..EEe..e" "...Ee.OM.Ee..."
					"...e..OM..e..." "......OOM....."
					".......OM....." ".......OOM...."
					"........OM...." ".......OOM...."
					"..SSSSSOOOSSS." ".SSSSSSSSSSSSS",
					// Cut the ice cream
					"....PPPPPP...." "...PWWPPPPP..."
					"..PWPPPPPPPp.." "..PPPPPPPPPp.."
					"..PPPPPPPPpp.." ".WWPWWPPWWpWW."
					"..OoOoOoOoOo.." "..oOoOoOoOo..."
					"...OoOoOoOo..." "...oOoOoOo...."
					"....OoOoOo...." ".....oOoO....."
					".....OoOo....." "......oO......",
					// Air the cellar
					"....LLLLLL...." "..LL......LL.."
					".L..CCC.....L." ".L..CCCC..B.L."
					"L...BCCC.CCB.L" "L....BCCCCCB.L"
					"L.....WWCCB..L" "L..BCCWW.....L"
					"L.BCCCCCB....L" "L.BCC.CCCB...L"
					".L.B..CCCC..L." ".L.....CCC..L."
					"..LL......LL.." "....LLLLLL....",
					// Do the dishes
					"..........C..." "....WWWW.C.C.."
					"..WWLLLLWWC..." ".WLLWWWWLLW..."
					".WLWWWWWWLW.C." "WLWWLLLLWWLWCC"
					"WLWWLLLLWWLW.C" "WLWWLLLLWWLW.."
					".WLWWWWWWLW..." ".WLLWWWWLLW..."
					"..WWLLLLWWG..." ".C..WWWWGG...."
					"CWC..GGG......" ".C............",
					// Sort the parcels
					".............." ".OOOOORROOOOO."
					".OSSSSRRSSSSO." ".OSSSSRRSSSSO."
					".OOOOORROOOOo." ".oOOOORROOOoo."
					".RRRRRRRRRRRR." ".rrrrrRRrrrrr."
					".oOOOORROOOoo." ".oOOOORROOOoo."
					".oOOOORROOOoo." ".ooooorrooooo."
					".MMMMMMMMMMMM." "..............",
					// Test the water
					".....WWWW....." ".....W..W....."
					".....WRRW....." ".....W..W....."
					".....WRRW....." ".....WRRW....."
					"CC..CWRRWCC..C" "BBCCBWRRWBBCCB"
					"BBBBBWRRWBBBBB" "BBBBWRRRRWBBBB"
					"bBBbWRWRRWbBBb" "bbbbWRRRrWbbbb"
					"bbbbbWrrWbbbbb" "bbbbbbWWbbbbbb",
					// Tighten the bolts
					".........WW..." "........WLG..."
					"........WL...W" "........WLG.WL"
					"........WLLLLG" ".......WLLLLG."
					"......WLLGGG.." ".....WLLG....."
					"....WLLG......" "...WLLG......."
					"..WLLG........" ".WL.LG........"
					".WLLG........." "..GG..........",
					// Oil the engine
					".............." "..........GWW."
					".........GG..." "...GG...GG...."
					"..GWWG.GG....." "....G.GG......"
					"...YYYG......." "..YYYYYy..O..."
					"..YWYYYy..O..." ".YWYYYYYy....."
					".YWYRRYYy.O..." ".YYYRRYYy.O..."
					".YYYYYYYy....." ".yyyyyyyy.....",
					// Open the safe
					".GGGGGGGGGGGG." "GLLLLLLLLLLLLG"
					"GLDDDDDDDDDDLG" "GLDGGGGGGGGDLG"
					"GLDGGWWWGGGDLG" "GLDGWDRDWGGDLG"
					"GLDGWRKRWGYDLG" "GLDGWDRDWGYDLG"
					"GLDGGWWWGGYDLG" "GLDGGGGGGGGDLG"
					"GLDDDDDDDDDDLG" "GLLLLLLLLLLLLG"
					"GGGGGGGGGGGGGG" ".DDD......DDD.",
					// Stir the lava
					".........WG..." "....O....WG..."
					"...OY...WG...." "..O....OWG.O.."
					".....Y.WG....." ".GGGGGGWGGGGG."
					".GOYOOYYOOYOG." "..DRORROORRD.."
					"..DGDDDDDDDD.." "..DGDDDDDDDD.."
					"..DDDDDDDDDK.." "...DDDDDDDK..."
					"..R.YR.RY.R..." ".RYRYYRYYRYR..",
					// Swipe the card
					".............." ".GGGGGGGGGGGG."
					".GDDDDDDDDDDG." ".GDKKKKKKKKDG."
					".GDDDDDDDDDDG." "..CCCCCCCCCC.."
					"..CWWCCCCCCB.." "..CWKWCCNNCB.."
					"..CWWWCCCCCB.." "..CSSCCNNNCB.."
					"..CCCCCCCCCB.." "..CNNNNNNCCB.."
					"..BBBBBBBBBB.." "..............",
					// Connect the wires
					".............." "GG..........GG"
					"GDRRR....BBBDG" "GG..RR..BB..GG"
					".....RRBB....." "......BR......"
					"GG...BBRR...GG" "GDBBBB..RRRRDG"
					"GG..........GG" ".............."
					"GG..YYYYYY..GG" "GDYYYY..YYYYDG"
					"GG..........GG" "..............",
					// Shoot the balloons
					"......KK......" "....WWKKWW...."
					"...W..KK..W..." "..W.RRRRRR.W.."
					".W.RRWRRRRr.W." ".W.RWRRRRRr.W."
					"KKKKRRKKRRKKKK" "KKKKRRKKRRKKKK"
					".W.RRRRRRRr.W." ".W.RRRRRRrr.W."
					"..W.rRRRrr.W.." "...W..rr..W..."
					"....WWKKWW...." "......KK......",
					// Type in the code
					"DDDDDDDDDDDDDD" "DEEEEEEEEEEEED"
					"DEeeEeeEeeEEED" "DDDDDDDDDDDDDD"
					"DWWWDWWWDWWWDD" "DWGGDWGGDWGGDD"
					"DDDDDDDDDDDDDD" "DWWWDYYYDWWWDD"
					"DWGGDYyyDWGGDD" "DDDDDDDDDDDDDD"
					"DWWWDWWWDRRRDD" "DWGGDWGGDRrrDD"
					"DDDDDDDDDDDDDD" "..............",
					// Aim the antenna
					"...........Y.." "..........Y..Y"
					".LL......Y..Y." ".LWL....WW.Y.."
					".LWWL...WW...." ".LLWWL.G......"
					"..LLWWGG......" "..LLLGWWL....."
					"...LLLLWWL...." "....LLLLLLL..."
					"......GG......" ".....GDDG....."
					"....GDDDDG...." "...GGGGGGGG...",
					// Play the tune
					"......KKKKKK.." "......KRRRRK.."
					"......KKKKKK.." "......K....K.."
					"......K....K.." "......K....K.."
					"......K....K.." "...RRRK.BBBK.."
					"..RWRRKBWBBK.." "..RRRRKBBBBK.."
					"...RRr..BBb..." ".............."
					"EEYYBBRREEYYBB" "..............",
					// Balance the scale
					"......YY......" ".....YyyY....."
					".YYYYYYYYYYYY." "..Y...YY...Y.."
					".Y.Y..YY..Y.Y." ".Y.Y..YY..Y.Y."
					"Y.R.Y.YY.Y.B.Y" "YRRRY.YY.YBBBY"
					"YYYYY.YY.YYYYY" ".yyy..YY..yyy."
					"......YY......" ".....YYYY....."
					"....yyyyyy...." "..............",
					// Tilt the marble
					"oooooooooooooo" "oSSSSSSSSSSSSo"
					"oSKKSSSSSSSSSo" "oKKKKSSSSSSSSo"
					"oSKKSSoSSSSSSo" "oSSSSSoSSBBSSo"
					"oSSSSSoSBWBBSo" "oSoooooSBBBbSo"
					"oSSSSSSSSbbSSo" "oSSSSSSSSSSSSo"
					"oSSSEESSSSSSSo" "oSSEeeESSSSSSo"
					"oSSSEESSSSSSSo" "oooooooooooooo",
					// Load the data
					"GGGGGGGGGGGGGG" "GKKKKKKKKKKKKG"
					"GKKKKKEEKKKKKG" "GKKKKKEEKKKKKG"
					"GKKKKKEEKKKKKG" "GKKEEEEEEEEKKG"
					"GKKKEEEEEEKKKG" "GKKKKEEEEKKKKG"
					"GKKKKKEEKKKKKG" "GKKKKKKKKKKKKG"
					"GKEEEEEEEDDDKG" "GGGGGGGGGGGGGG"
					"....DDDDDD...." "..GGGGGGGGGG..",
					// Keep the ship level
					"....yyyyyy...." "..yyBBBBBByy.."
					".yBBBBBBBBBBy." ".yBCCBBBBBBBy."
					"yBBBBBBBBCCBBy" "yWWWBBBBBBBBBy"
					"yBbWWWWBBBBBBy" "ybbbbbWWWWBBBy"
					"ybbbbbbbbWWWWy" "ybbbbbbbbbbbby"
					".ybbNNbbbbbby." ".ybbbbbbNNbby."
					"..yybbbbbbyy.." "....yyyyyy....",
					// Catch a fish
					".........WW..." "........W..W.."
					"...........W.." "......BB...W.."
					".BB..BBBBB.W.." ".BBBBBBBBBBW.."
					"..BBCCCCBWKBR." "..BBCCCCBBBBR."
					".BBBBBBBBBBB.." ".BB..BBBBB...."
					"......bb......" ".LLLLLLLLLLLL."
					"LbbbbbbbbbbbbL" ".LLLLLLLLLLLL.",
					// Dig up the fossil
					"..........rr.." ".........rRr.."
					"...WWWW.rRr..." "..WWWWWWor...."
					".WWWWWWWoSS..." ".WKKWWKKWSS..."
					".WKKWWKKWS...." ".WWWKKWWL....."
					"..WWWWWL......" "..WLWLWL......"
					"SS......SSSSS." "SSSSSSSSSSSoSS"
					"SoSSSSoSSSSSSS" "SSSSSSSSSSoSSS",
					// Install the update
					"GGGGGGGGGGGGGG" "GNNNNNNNNNNNNG"
					"GNNNNYYYYNNNNG" "GNNNYNNNNYNNNG"
					"GNNNYNNNNNNNNG" "GNNNYNNNYYYNNG"
					"GNNNYNNNNYNNNG" "GNNNNYYYYNNNNG"
					"GNNNNNNNNNNNNG" "GNEEEEEEEEEDNG"
					"GNNNNNNNNNNNNG" "GGGGGGGGGGGGGG"
					".....DGGD....." "...DDDDDDDD...",
					// Load the crates
					"YYKKYYKKYYKKYY" "yyKKyyKKyyKKyy"
					"......LG......" "......GL......"
					".....RRRR....." "....RRRRRR...."
					"...GG....GG..." "..GG......GG.."
					"..G.oooooo.G.." "..GGoMooMoGG.."
					"...GooMMooG..." "....ooMMoo...."
					"....oMooMo...." "....oooooo....",
					// Find the jewel
					"....oSSSSo...." "....SSSSSS...."
					".....SSSo....." "...SSSSSSSo..."
					"..SSWSSSSSSo.." "..SWSSSSSSSo.."
					"..RRRRRRRRRr.." "..SSSSSSSSSo.."
					"...SSSSSSSo..." "....oooooo...."
					".............." "....EEWWEE...."
					".....EEEe....." "......Ee......",
					// Connect the pipes
					".......LLLLLL." ".......BBBBBB."
					".......CCCCCC." "LLLLL..BBBBBB."
					"BBBBBb.bbbbbb." "BCCCCB.LLLLLL."
					"BBBBCB........" "bbbBCB....C..."
					"LLLLLLL..CBC.." "BBCCBBb..BBB.."
					"BBCCBBb...B..." "BBCCBBb......."
					"BBCCBBb..C...." "BBCCBBb.CBC...",
					// Scan the specimen
					"WW..........WW" "W............W"
					"...E......E..." "....E....E...."
					"....EEEEEE...." "...EEEEEEEE..."
					"..EEEWWWWEEE.." "..EEWWRRWWEE.."
					"..EEWWRRWWEe.." "..eEEWWWWEEe.."
					"...eEEEEEEe..." "....e.ee.e...."
					"W..e......e..W" "WW..........WW",
					// Turn the mirrors
					"..yyyyyy......" ".yBBBBBBy...Y."
					"yBBBCCBBBy.Y.." "yBBCCBBBBYY..."
					"yBCCBBBYYy...." "yBCBBBYBBy...."
					"yBBBBBBBBy...." "yBBBBBBCBy...."
					".yBBBBCBy....." "..yyyyyy......"
					"....yy........" "....yy........"
					"..yyyyyy......" "..oooooo......"
				};

				uint32 getColor(char letter)
				{
					switch (letter)
					{
						case 'W':  return rgb(0xfcfcfc);
						case 'L':  return rgb(0xd8d8fc);
						case 'G':  return rgb(0x9090b4);
						case 'D':  return rgb(0x484868);
						case 'R':  return rgb(0xfc2424);
						case 'r':  return rgb(0x900000);
						case 'O':  return rgb(0xfc9024);
						case 'o':  return rgb(0xb46c24);
						case 'Y':  return rgb(0xfcfc24);
						case 'y':  return rgb(0xd89000);
						case 'B':  return rgb(0x2490fc);
						case 'b':  return rgb(0x2448d8);
						case 'N':  return rgb(0x000090);
						case 'C':  return rgb(0x90d8fc);
						case 'E':  return rgb(0x24d824);
						case 'e':  return rgb(0x009000);
						case 'P':  return rgb(0xfc90b4);
						case 'p':  return rgb(0xd86c90);
						case 'K':  return rgb(0x000000);
						case 'S':  return rgb(0xfcd8a0);
						case 'M':  return rgb(0x6c3600);
						default:   return rgb(0x242424);
					}
				}

				const Bitmap& getSheet()
				{
					static Bitmap sheet;
					static bool loaded = false;
					if (!loaded)
					{
						loaded = true;
						if (!FileHelper::loadBitmap(sheet, L"data/sprites/objects/monitors.bmp", false) || sheet.getWidth() < 128 || sheet.getHeight() < 64)
							sheet.create(128, 64, 0);
					}
					return sheet;
				}

				void put(Bitmap& target, int x, int y, uint32 color)
				{
					if (x >= 0 && y >= 0 && x < target.getWidth() && y < target.getHeight())
						target.setPixel(x, y, color);
				}

				void fill(Bitmap& target, int x, int y, int width, int height, uint32 color)
				{
					for (int k = y; k < y + height; ++k)
					{
						for (int i = x; i < x + width; ++i)
							put(target, i, k, color);
					}
				}

				void frame(Bitmap& target, int x, int y, int width, int height, uint32 color)
				{
					fill(target, x, y, width, 1, color);
					fill(target, x, y + height - 1, width, 1, color);
					fill(target, x, y, 1, height, color);
					fill(target, x + width - 1, y, 1, height, color);
				}

				// The golden one around the icons, with white corners
				void goldFrame(Bitmap& target, int x, int y, int width, int height)
				{
					frame(target, x, y, width, height, rgb(0xfcb400));
					for (int k = 0; k < 4; ++k)
						put(target, x + ((k & 1) ? width - 1 : 0), y + ((k & 2) ? height - 1 : 0), rgb(0xfcfcfc));
				}
			}


			void paintIcon(Bitmap& target, int x, int y, int station)
			{
				if (station < 0 || station >= NUM_WORKS)
				{
					const Vec2i from = (station == LIGHTNING) ? Vec2i(64, 16) : (station == FIRE) ? Vec2i(80, 16) : Vec2i(64, 48);
					for (int k = 0; k < ICON_SIZE; ++k)
					{
						for (int i = 0; i < ICON_SIZE; ++i)
							put(target, x + i, y + k, getSheet().getPixel(from.x + i, from.y + k) | 0xff000000);
					}
					return;
				}
				goldFrame(target, x, y, ICON_SIZE, ICON_SIZE);
				for (int k = 0; k < ART_SIZE * ART_SIZE; ++k)
					put(target, x + 1 + k % ART_SIZE, y + 1 + k / ART_SIZE, getColor(ART[station][k]));
			}

			void paintMonitor(Bitmap& target, int centerX, int floorY, int station, uint32 tint)
			{
				const Bitmap& sheet = getSheet();
				for (int y = 0; y < 32; ++y)
				{
					for (int x = 0; x < 32; ++x)
					{
						uint32 color = sheet.getPixel(x, y) | 0xff000000;
						if (color == 0xff000000)
							continue;
						if (tint != 0)
						{
							// The same light and shadow in another color
							const int light = (int)(color & 0xff);
							color = (light < 0x90) ? mix(rgb(0x000000), tint, light) : mix(tint, rgb(0xffffff), (light - 0x90) * 3 / 2);
						}
						put(target, centerX - 16 + x, floorY - 32 + y, color);
					}
				}
				paintIcon(target, centerX - 8, floorY - 29, station);
			}

			void paintRing(Bitmap& target, int x, int y, int size)
			{
				const float middle = (float)(size - 1) * 0.5f;
				const float outer = (float)size * 0.5f;
				const float inner = outer - std::max((float)size * 0.22f, 1.8f);
				for (int k = 0; k < size; ++k)
				{
					for (int i = 0; i < size; ++i)
					{
						const float dx = (float)i - middle;
						const float dy = (float)k - middle;
						const float distance = std::sqrt(dx * dx + dy * dy);
						if (distance > outer || distance < inner)
							continue;
						const float light = -(dx + dy) / outer;
						put(target, x + i, y + k, (light > 0.95f) ? rgb(0xfcfcd8) : (light > 0.0f) ? rgb(0xfcfc00) : (light > -0.8f) ? rgb(0xfcb400) : rgb(0xb46c00));
					}
				}
			}

		}
	}
}

#endif
