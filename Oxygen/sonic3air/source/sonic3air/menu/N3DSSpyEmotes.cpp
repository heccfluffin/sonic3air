/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the little faces the Flickies in Eggspionage show each other
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyEmotes.h"

#include "oxygen/drawing/Drawer.h"
#include "oxygen/drawing/DrawerTexture.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		namespace emotes
		{
			namespace
			{
				const uint32 LAUGH_COLORS[] = { 0x002448, 0x004890, 0x0090d8, 0x240024, 0x480000, 0x48d8fc, 0x6c2400, 0xb46c00, 0xd89000, 0xd8fcfc, 0xfc6c90, 0xfcd800, 0xfcfc90, 0xfcfcfc };
				const uint32 CRY_COLORS[] = { 0x240024, 0x480000, 0x482400, 0x48486c, 0x48d8fc, 0x6c2400, 0x9090b4, 0xb46c00, 0xb4b4d8, 0xd89000, 0xd8d8fc, 0xd8fcfc, 0xfcd800, 0xfcfc90, 0xfcfcfc };
				const uint32 SHOCK_COLORS[] = { 0x000000, 0x240024, 0x480000, 0x482400, 0x48486c, 0x6c2400, 0x9090b4, 0xb46c00, 0xb4b4d8, 0xd89000, 0xd8d8fc, 0xfcd800, 0xfcfc90, 0xfcfcfc };
				const uint32 ANGRY_COLORS[] = { 0x000000, 0x240024, 0x480000, 0x900000, 0x906c90, 0x9090b4, 0xb4b4d8, 0xd80000, 0xd8d8fc, 0xfc4824, 0xfcb490, 0xfcfcfc };
				const uint32 LOVE_COLORS[] = { 0x240024, 0x480000, 0x6c2400, 0xb46c00, 0xd80000, 0xd89000, 0xfc4824, 0xfcb490, 0xfcd800, 0xfcfc90, 0xfcfcfc };
				const uint32 POPCORN_COLORS[] = { 0x240024, 0x906c48, 0xb49048, 0xb4b4d8, 0xd80000, 0xd8b46c, 0xfcd890, 0xfcfcd8 };
				const uint32 SKULL_COLORS[] = { 0x000000, 0x240024, 0x242448, 0xb4b4d8, 0xd8d8fc, 0xfc2424, 0xfcfcfc };
				const uint32 EYES_COLORS[] = { 0x000000, 0x002490, 0x240024, 0xd8d8fc, 0xfcfcfc };

				struct Face
				{
					const uint32* mColors;
					const char* mPixels;		// A letter for each color, a dot for nothing
				};
				const Face FACES[] =
				{
					{ LAUGH_COLORS,
						"........dddddd........"
						"......ddlllllldd......"
						"....ddmmmmmllllldd...."
						"...dmmmmmmmllllliid..."
						"..dlmmmmmmmlllllliid.."
						"..dmmmmmmmmlllllliid.."
						".dmmmmmdmmllllldliiid."
						".dmmmmdddllllldddiiid."
						"dddddddmddlllddldddddd"
						"djjfcdllldllldlidjjfcd"
						"djjfcddddddddddddjjfcd"
						"djffcdeeeeeeeeeedjffcd"
						"dffccdnnnnnnnnnndffccd"
						"dfccbdnnnnnnnnnndfccbd"
						"dccbadeeeeeeeeeedccbad"
						".dddddeeeeeeeeeeddddd."
						"..diiideekkkkkedhhgd.."
						"..diiiiddkkkkkdhhggd.."
						"...dhiiiiddddhhhggd..."
						"....ddhhhhhhhhggdd...."
						"......ddhhhgggdd......"
						"........dddddd........" },
					{ CRY_COLORS,
						"........aaaaaa........"
						"......aammmmmmaa......"
						"....aannnnnmmmmmaa...."
						"...annncnnnmmmcmjja..."
						"..amnccnnnnmmmmccjja.."
						"..ancaaaannmmaaaacja.."
						".annaookiammaookiajja."
						".anaookkiamaookkiajja."
						"ammakkaaiamakkaaiajjha"
						"ammakkaagamakkaagajjha"
						"ammmaiaadammaiaadajhha"
						"ammmmaaaammmmaaaajjhha"
						"ammmmleemmmmjjleejhhha"
						"ammmmleemaaaajleejhhfa"
						".ammmleeabbbbaleehhha."
						".ajjjleabbbbbbaeehhfa."
						"..ajjleabbbbbbaeehfa.."
						"..ajjleabbbbbbaeeffa.."
						"...ahleeabbbbaleefa..."
						"....aleehaaaahleea...."
						"......aahhhfffaa......"
						"........aaaaaa........" },
					{ SHOCK_COLORS,
						"........bbbbbb........"
						"......bbllllllbb......"
						"....dddmmmmlllllddd..."
						"...ddmmmmmmllllljjdd.."
						"..blbbbbmmmlllbbbbjb.."
						"..bbnnkkbmmllbnnkibb.."
						".bmbnnkkibllbnnkkkbjb."
						".bbnnkkkigbbknnkkiibb."
						"blbkkkaiigbbkkkakigbhb"
						"blbkkkaiiebbkkkaiigbhb"
						"bllbiiiigbllbiiiigbhhb"
						"bllbgiggbllllbiggebhhb"
						"blllbbbbllbbjjbbbbhhhb"
						"bllllllllbccbjjjjjhhfb"
						".bllllllbccccbjjjhhhb."
						".bjjjjjbccccccbjhhhfb."
						"..bjjjjbccccccbhhhfb.."
						"..bjjjjbccccccbhhffb.."
						"...bhjjjbccccbhhffb..."
						"....bbhhhbccbhffbb...."
						"......bbhhbbffbb......"
						"........bbbbbb........" },
					{ ANGRY_COLORS,
						".bbb....bbbbbb....bbb."
						"bllib.bbjjjjjjbb.bllib"
						"iliigbkkkkkjjjjjbiliig"
						"iiigfbkkkkkjjjjjbiiigf"
						"bggfbkkkkkkjjjjjjbggfb"
						".bbbkkkkkkkjjjjjjhbbb."
						".bkkbbbkkkjjjjjjbbbhb."
						".bkkkkbbkjjjjjjbbhhhb."
						"bjjkkkbbbbjjjbbbhhhhdb"
						"bjjjkklllbbjblllhhhhdb"
						"bjjjjjlaajjjjaalhhhddb"
						"bjjjjjlaajjjjaalhhhddb"
						"bjjjjjjjjjjjhhhhhhdddb"
						"bjjjjjjjjjjhhhhhhhddcb"
						".bjjjjjjjhhhhhhhhdddb."
						".bhhhhbllelelelbdddcb."
						"..bhhhbllelelelbddcb.."
						"..bhhhbllelelelbdccb.."
						"...bdhhhhhhdddddccb..."
						"....bbddddddddccbb...."
						"......bbdddcccbb......"
						"........bbbbbb........" },
					{ LOVE_COLORS,
						"........aaaaaa........"
						"......aaiiiiiiaa......"
						"....aajjjjjiiiiiaa...."
						"...aaaaaajjiiaaaaaa..."
						"..ahhggeeajiahhggeea.."
						".ahhhggeeeaahhhggeeea."
						".ahhhggeeeaahhhggeeea."
						".agggggeeeaagggggeeea."
						"aiaggggeeaiiaggggeeada"
						"aiiagggeaiiiiagggeafda"
						"aiiiaggaiiiiiiaggafdda"
						"aiiiiaaiiiiiiifaaffdda"
						"aiiiiaaaaaaaaaaaafddda"
						"aiiiabbkkkkkkkkbbaddca"
						".aiiiabbbbbbbbbbaddda."
						".affffabbbbbbbbadddca."
						"..afffabbbbbbbbaddca.."
						"..affffaabbbbaaddcca.."
						"...adffffaaaadddcca..."
						"....aaddddddddccaa...."
						"......aadddcccaa......"
						"........aaaaaa........" },
					{ POPCORN_COLORS,
						"........aahhgga......."
						".......aaghggfca......"
						"....aaahagggffcaaa...."
						"...agaghgafffcaagga..."
						"..ahhaaagaacbaaahgga.."
						".aghgaggahhaaaggagfca."
						".aggahhaghggahhggafca."
						"..aaghgagggaghggfcaa.."
						"..aaaaaaaaaaaaaaaaaa.."
						".adddddddddddddddddda."
						".addeeedddeedddeeedda."
						"..adeeedddeedddeeeda.."
						"..adeeedaaeedaaeeeda.."
						"..adeeedaaeedaaeeeda.."
						"..addeedaaeedaaeedda.."
						"...adeedddeedddeeda..."
						"...adeedddeedddeeda..."
						"...adeeedaaaaaeeeda..."
						"...addeeddeeddeedda..."
						"....adeeddeeddeeda...."
						"....adddddddddddda...."
						".....aaaaaaaaaaaa....." },
					{ SKULL_COLORS,
						".......bbbbbbbb......."
						".....bbggeeeeeebb....."
						"....bggggeeeeeeddb...."
						"...bgggggeeeeeedddb..."
						"..bggggggeeeeeeddddb.."
						"..bggggggeeeeeeddddb.."
						".bgggggggeeeeeedddddb."
						".bggggaageeeeeaaddddb."
						".beeeaaaaeeeeaaaadddb."
						".beeaaafaaeeaaafaaddb."
						".beeaaafaaeeaaafaaddb."
						".beeeaaaaeeeeaaaadddb."
						"..beeeaaeeeeeeaadddb.."
						"..beeeeeeeaaeeeddddb.."
						"...beeeeeeaaeeedddb..."
						"....beeeeeeeeeeddb...."
						".....beeeeeeeeedb....."
						".....beeceeceecdb....."
						".....beeceeceecdb....."
						".....beeceeceecdb....."
						"......bbcbbcbbcb......"
						"......................" },
					{ EYES_COLORS,
						"......................"
						"......................"
						"....cccc......cccc...."
						"...ceeedc....ceeedc..."
						"..ceeeeddc..ceeeeddc.."
						"..ceeeeddc..ceeeeddc.."
						".ceeeeedddcceeeeedddc."
						".ceeeeedddcceeeeedddc."
						"ceeeeeebbdceeeeeebbddc"
						"ceeeeebbbbceeeeebbbbdc"
						"ceeeebbebbceeeebbebbdc"
						"ceeeebbaabceeeebbaabdc"
						"ceeeebbaabceeeebbaabdc"
						"ceeeebbaabceeeebbaabdc"
						".ceeeebaabcceeeebaabc."
						".ceeeeebbdcceeeeebbdc."
						"..ceeeeddc..ceeeeddc.."
						"..ceeeeddc..ceeeeddc.."
						"...ceeedc....ceeedc..."
						"....cccc......cccc...."
						"......................"
						"......................" },
				};
				static_assert(sizeof(FACES) / sizeof(FACES[0]) == NUM_EMOTES, "One for each");

				// Next to each other, and as large as on the screen
				std::unique_ptr<DrawerTexture> gTexture;
			}

			uint32 getPixel(int emote, int x, int y)
			{
				if (emote < 0 || emote >= NUM_EMOTES || x < 0 || y < 0 || x >= SIZE || y >= SIZE)
					return (uint32)-1;
				const char c = FACES[emote].mPixels[y * SIZE + x];
				if (c == '.')
					return (uint32)-1;
				return FACES[emote].mColors[(c >= 'a' && c <= 'z') ? (c - 'a') : (c >= 'A' && c <= 'Z') ? (c - 'A' + 26) : (c >= '0' && c <= '9') ? (c - '0' + 52) : (c == '+') ? 62 : 63];
			}

			void draw(Drawer& drawer, int emote, float centerX, float centerY, float scale, float alpha)
			{
				if (emote < 0 || emote >= NUM_EMOTES)
					return;
				if (nullptr == gTexture)
				{
					gTexture.reset(new DrawerTexture());
					Bitmap& bitmap = gTexture->accessBitmap();
					bitmap.create(NUM_EMOTES * SIZE, SIZE, 0);
					for (int k = 0; k < NUM_EMOTES * SIZE * SIZE; ++k)
					{
						const uint32 color = getPixel(k / (SIZE * SIZE), k % SIZE, k / SIZE % SIZE);
						if (color != (uint32)-1)
							bitmap.setPixel(k / (SIZE * SIZE) * SIZE + k % SIZE, k / SIZE % SIZE, 0xff000000 | ((color & 0xff) << 16) | (color & 0xff00) | (color >> 16));
					}
					gTexture->bitmapUpdated();
				}
				const float size = (float)SIZE * scale;
				const Recti rect(roundToInt(centerX - size * 0.5f), roundToInt(centerY - size * 0.5f), std::max(roundToInt(size), 1), std::max(roundToInt(size), 1));
				drawer.drawRect(rect, *gTexture, Recti(emote * SIZE, 0, SIZE, SIZE), Color(1.0f, 1.0f, 1.0f, alpha));
			}

			void forget()
			{
				gTexture.reset();
			}
		}
	}
}

#endif
