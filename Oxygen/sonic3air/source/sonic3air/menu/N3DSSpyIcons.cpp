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
				// In the order of the stations
				const char* const ART[NUM_STATIONS] =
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
					"..R.YR.RY.R..." ".RYRYYRYYRYR.."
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
				if (station < 0 || station >= NUM_STATIONS)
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

			void paintSphere(Bitmap& target, int x, int y, int size, uint32 color)
			{
				const float radius = (float)size * 0.5f;
				for (int k = 0; k < size; ++k)
				{
					for (int i = 0; i < size; ++i)
					{
						const float dx = ((float)i + 0.5f - radius) / radius;
						const float dy = ((float)k + 0.5f - radius) / radius;
						const float square = dx * dx + dy * dy;
						if (square > 1.0f)
							continue;
						const float light = std::sqrt(1.0f - square) * 0.65f - dx * 0.4f - dy * 0.55f;
						uint32 pixel = color;
						if (light > 1.0f)
							pixel = rgb(0xffffff);
						else if (light > 0.86f)
							pixel = mix(color, rgb(0xffffff), 130);
						else if (light < 0.0f)
							pixel = mix(color, rgb(0x000000), 170);
						else if (light < 0.32f)
							pixel = mix(color, rgb(0x000000), 100);
						else if (light < 0.58f)
							pixel = mix(color, rgb(0x000000), 45);
						put(target, x + i, y + k, pixel);
					}
				}
			}

			void paintButton(Bitmap& target, int x, int y)
			{
				const int SIZE = 26;
				goldFrame(target, x, y, SIZE, SIZE);
				frame(target, x + 1, y + 1, SIZE - 2, SIZE - 2, rgb(0xb46c00));
				fill(target, x + 2, y + 2, SIZE - 4, SIZE - 4, rgb(0x2448b4));
				fill(target, x + 2, y + 2, SIZE - 4, 2, rgb(0x6c90fc));
				fill(target, x + 2, y + 2, 2, SIZE - 4, rgb(0x4868d8));
				fill(target, x + 2, y + SIZE - 4, SIZE - 4, 2, rgb(0x002490));
				fill(target, x + SIZE - 4, y + 4, 2, SIZE - 6, rgb(0x002490));
			}

			void paintWindow(Bitmap& target)
			{
				const int W = WINDOW_WIDTH;
				const int H = WINDOW_HEIGHT;
				target.create(W, H, 0);
				// The casing. A bit wider at the bottom, like the small ones
				const int side = 6;
				const int foot = H - 46;
				for (int y = 0; y < H; ++y)
				{
					const int corner = (y < 4) ? (4 - y) : (y >= H - 3) ? (y - H + 4) : 0;
					const int from = ((y < foot) ? side : 0) + corner;
					for (int x = from; x < W - from; ++x)
					{
						const int depth = std::min(x - from, W - 1 - from - x);
						uint32 color = rgb(0xfcfcfc);
						if (depth == 0 || y == 0 || y == H - 1 || (y == foot && depth < side))
							color = rgb(0x6c6c90);
						else if (y >= H - 3)
							color = rgb(0x9090b4);
						else if (depth < 3 || y < 3)
							color = rgb(0xb4b4d8);
						else if (depth < 6 || y < 6)
							color = rgb(0xd8d8fc);
						// Slits at both sides of the foot
						if (y > foot + 6 && y < H - 8 && depth < 9 && ((y - foot) % 7) < 2 && depth > 0)
							color = rgb(0x484868);
						put(target, x, y, color);
					}
				}
				// The screen in it, with a black edge and the golden frame
				fill(target, SCREEN_X - 5, SCREEN_Y - 5, SCREEN_WIDTH + 10, SCREEN_HEIGHT + 10, rgb(0x9090b4));
				fill(target, SCREEN_X - 4, SCREEN_Y - 4, SCREEN_WIDTH + 8, SCREEN_HEIGHT + 8, rgb(0x242424));
				goldFrame(target, SCREEN_X, SCREEN_Y, SCREEN_WIDTH, SCREEN_HEIGHT);
				goldFrame(target, SCREEN_X + 1, SCREEN_Y + 1, SCREEN_WIDTH - 2, SCREEN_HEIGHT - 2);
				for (int y = 2; y < SCREEN_HEIGHT - 2; ++y)
				{
					for (int x = 2; x < SCREEN_WIDTH - 2; ++x)
						put(target, SCREEN_X + x, SCREEN_Y + y, (y & 1) ? rgb(0x181824) : rgb(0x242438));
				}
				// Below it a slot, the colorful little logo and two lights
				const int y = SCREEN_Y + SCREEN_HEIGHT + 9;
				fill(target, W / 2 - 62, y, 40, 2, rgb(0x6c6c90));
				fill(target, W / 2 - 3, y - 1, 3, 3, rgb(0xfcb400));
				fill(target, W / 2, y - 4, 3, 3, rgb(0x2448fc));
				fill(target, W / 2, y - 1, 3, 3, rgb(0xfc2424));
				for (int k = 0; k < 2; ++k)
				{
					fill(target, W - 44 + k * 10, y - 2, 6, 4, rgb(0x484868));
					fill(target, W - 43 + k * 10, y - 1, 4, 2, k ? rgb(0xfc2424) : rgb(0x24d824));
				}
			}
		}
	}
}

#endif
