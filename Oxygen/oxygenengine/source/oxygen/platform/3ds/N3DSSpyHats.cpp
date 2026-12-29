/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the wardrobe of "Eggspionage"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/pch.h"
#endif

#if defined(PLATFORM_3DS) || defined(N3DS_HOST_TEST)

#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSSpyHats.h"
	#include "oxygen/platform/3ds/N3DSSpyGame.h"
#else
	#include "N3DSSpyHats.h"
	#include "N3DSSpyGame.h"
#endif

#include <algorithm>
#include <cstring>


namespace n3ds
{
	namespace spygame
	{
		namespace hats
		{
			namespace
			{
				struct PaletteColor { char mLetter; uint32_t mRgb; };
				const PaletteColor COLORS[] = { { 'K', 0x181020 }, { 'W', 0xf8f8f8 }, { 'w', 0xc4c8dc }, { 'g', 0x8c90a4 }, { 'd', 0x484c60 }, { 'R', 0xe82828 }, { 'r', 0x98141c }, { 'O', 0xf88418 }, { 'o', 0xb85408 }, { 'Y', 0xe8b420 }, { 'Z', 0xf8dc70 }, { 'y', 0xb88414 }, { 'n', 0x90640c }, { 'G', 0x38b838 }, { 'e', 0x1c7828 }, { 'L', 0x98e868 }, { 'B', 0x3868e8 }, { 'b', 0x283c98 }, { 'N', 0x14204c }, { 'C', 0x78d8f8 }, { 'P', 0xf890c0 }, { 'p', 0x9848d0 }, { 'v', 0x5c2890 }, { 'T', 0xe8bc80 }, { 't', 0xac7038 }, { 's', 0x683c18 } };

				// Row after row, and '.' is nothing
				const char* const PIC_PARTY =
					"......YY......"
					".....YWWY....."
					"......YY......"
					"......KK......"
					".....KPPK....."
					".....KPWK....."
					"....KPPPPK...."
					"....KCCPPK...."
					"...KPCCPPPK..."
					"...KPPPPYYK..."
					"..KWPPPPYYPK.."
					"..KPPPPPPPPK.."
					".KPPPCCPPPPPK."
					".KPPPCCPPWPPK."
					"KYYYYYYYYYYYYK"
					".KKKKKKKKKKKK.";
				const char* const PIC_FLOWER =
					"......KKKK......"
					".KKK.KRRRRK.KKK."
					"KRRRKKRRRRKKRRRK"
					"KRRRRKRPPRKRRRRK"
					".KRRPRKYYKRPRRK."
					"..KKRRYOOYRRKK.."
					".KKKKRYOOYRKKKK."
					"KRRPRRKYYKRRPRRK"
					"KRRRRKRPPRKRRRRK"
					".KRRKKRRRRKKRRK."
					"..KKKKRRRRKKKK.."
					"...KeKKKKKKeK..."
					"...KGeKGeKeGK..."
					"....KKKKKKKK....";
				const char* const PIC_CONE =
					".......KK......."
					"......KOOK......"
					"......KOOK......"
					".....KOOOOK....."
					".....KWWWWK....."
					"....KWWWWWWK...."
					"....KWWWWWWK...."
					"...KOOOOOOooK..."
					"...KOOOOOOooK..."
					"..KOOOOOOOOooK.."
					"..KWWWWWWWWwwK.."
					".KWWWWWWWWWWwwK."
					".KOOOOOOOOOOooK."
					"KKKKKKKKKKKKKKKK"
					"KOOOOOOOOOOOOooK"
					"KKKKKKKKKKKKKKKK";
				const char* const PIC_GAMER =
					".............KKK............."
					".........KKKKYYYKKKK........."
					"......KKKZZYYnYYnYYYKKK......"
					"...KKKZZZYYYYnYYnYYYYYYKKK..."
					"..KZZNNNNNNNNNNNNNNNNNNNYYK.."
					".KZYNYYYYYYYYYYYYYYYYYYYNYYK."
					"KZYNYYYYYYYYYYYYYYYYYYYYYNYyK"
					"KYNYNNNYNNNYNYYYNYNNNYNNYYNyK"
					"KYNYNYYYNYNYNNYNNYNYYYNYNYNyK"
					"KYNYNYNYNNNYNYNYNYNNYYNNYYNyK"
					"KYNYNYNYNYNYNYYYNYNYYYNYNYNyK"
					"KYNYNNNYNYNYNYYYNYNNNYNYNYNyK"
					"KyYNYYYYYYYYYYYYYYYYYYYYYNYyK"
					".KyYNNNNNNNNNNNNNNNNNNNNNYyK."
					"KKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
					"KbbbbbbbNNNNNNNNNNNNNNNNNNNNK"
					".KNNNNNNNNNNNNNNNNNNNNNNNNNK."
					"..KKKKKKKKKKKKKKKKKKKKKKKKK..";
				const char* const PIC_PROPELLER =
					".KKKKKKK....KKKKKKK."
					"KCCCWWCCKKKKCCWWCCCK"
					".KKKKKKKKKKKKKKKKKK."
					".........KK........."
					".........KK........."
					".....KKKKRRKKKK....."
					"...KKYYRRRRBBGGKK..."
					"..KYYYRRRRRBBBGGGK.."
					".KYYYYRRRRRBBBBGGGK."
					".KYYYYRRRRRBBBBGGGK."
					"KYYYYRRRRRRRBBBBGGeK"
					"KKKKKKKKKKKKKKKKKKKK"
					"KrRRRRRRRRRRRRRRRRrK"
					".KKKKKKKKKKKKKKKKKK.";
				const char* const PIC_PROPELLER2 =
					"......KKKKKKKK......"
					".....KCWCKKCWCK....."
					"......KKKKKKKK......"
					".........KK........."
					".........KK........."
					".....KKKKRRKKKK....."
					"...KKYYRRRRBBGGKK..."
					"..KYYYRRRRRBBBGGGK.."
					".KYYYYRRRRRBBBBGGGK."
					".KYYYYRRRRRBBBBGGGK."
					"KYYYYRRRRRRRBBBBGGeK"
					"KKKKKKKKKKKKKKKKKKKK"
					"KrRRRRRRRRRRRRRRRRrK"
					".KKKKKKKKKKKKKKKKKK.";
				const char* const PIC_CHEF =
					".....KKKKKKKKK......"
					"...KKWWWWWWWWWKK...."
					"..KWWWWWWWWWWWWWKK.."
					".KWWWWWWWWWWWWWWWWK."
					"KWWWWwWWWWWwWWWWWWwK"
					"KWWWWwWWWWWwWWWwWWwK"
					"KWWWWWwWWWWwWWWwWWwK"
					".KWWWWwWWWWwWWwWWwK."
					"..KKWWwWWWWwWWwWKK.."
					"...KWWwWWWWwWWwWK..."
					"...KWWWWWWWWWWWwK..."
					"...KKKKKKKKKKKKKK..."
					"...KwwwwwwwwwwwgK..."
					"...KwwwwwwwwwwwgK..."
					"...KKKKKKKKKKKKKK...";
				const char* const PIC_STRAW =
					".........KKKKKKKK........."
					".......KKYYYYYYYYKK......."
					"......KYZYYyYYyYYyYK......"
					"......KZYYyYYyYYyYyK......"
					".....KYYyYYyYYyYYyYyK....."
					".....KRRRRRRRRRRRRRrK....."
					".....KRRRRRRRRRRRRRrK....."
					"..KKKKyyyyyyyyyyyyyyKKKK.."
					"KKYYyYYyYYyYYyYYyYYyYYyYKK"
					"KyYyYYyYYyYYyYYyYYyYYyYYnK"
					".KKKKKKKKKKKKKKKKKKKKKKKK.";
				const char* const PIC_EGGSHELL =
					".......KKKKKK......."
					".....KKWWWWWWKK....."
					"....KWWWWWWWWWwK...."
					"...KWWWWWCCWWWWwK..."
					"..KWWWWWWCCWWWWwwK.."
					"..KWCCWWWWWWWWWwwK.."
					".KWWCCWWWWWWWCCWwwK."
					".KWWWWWWWWWWWCCWwwK."
					".KWWWWWCCWWWWWWWwwK."
					"KWWWWWWCCWWWWWWWwwwK"
					"KWWKWWWWWKWWWWKWwwwK"
					"KWK.KWWWK.KWWK.KwKwK"
					".K...KKK...KK...K.K.";
				const char* const PIC_DETECTIVE =
					".........KKKK........."
					".......KKtTTtKK......."
					".....KKTTtTTtTTKK....."
					"....KtTTtTTTTtTTtK...."
					"...KTTtTTTttTTTtTTK..."
					"...KTtTTTtTTtTTTtTK..."
					"..KTTTTttTTTTttTTTTK.."
					"..KssssssssssssssssK.."
					"KKKtTtTtKKKKKKtTtTtKKK"
					"KtTtTtKK......KKtTtTtK"
					".KKKKK..........KKKKK.";
				const char* const PIC_HEADPHONES =
					"......KKKKKKKKKK......"
					"....KKddddddddddKK...."
					"...KddKKKKKKKKKKddK..."
					"..KddK..........KddK.."
					"..KdK............KdK.."
					".KddK............KddK."
					"KKKKK............KKKKK"
					"KRRdK............KdRRK"
					"KRPdK............KdRRK"
					"KRPdK............KdRRK"
					"KRRdK............KdRrK"
					"KRRdK............KdrrK"
					".KKKK............KKKK.";
				const char* const PIC_CAPTAIN =
					"......KKKKKKKKKK......"
					"...KKKWWWWWWWWWWKKK..."
					".KKWWWWWWWWWWWWWWWWKK."
					"KWWWWWWWWYYWWWWWWWWwwK"
					"KWWWWWWWYOOYWWWWWWwwwK"
					".KWWWWWWWYYWWWWWWwwwK."
					"..KKNNNNYYYYNNNNNNKK.."
					"...KNNNNNYYNNNNNNNK..."
					"...KYYYYYYYYYYYYYYK..."
					"...KKKKKKKKKKKKKKKK..."
					"....KdbbbbbNNNNNNK...."
					".....KKKKKKKKKKKK.....";
				const char* const PIC_NEST =
					".........KKKK........."
					"........KCCCCK........"
					".......KCKWCCCK......."
					"......OOKKCCCCCK......"
					".......KCCCCCCCKKK...."
					".......KWWCCCBBBBK...."
					"........KWWWCCCCK....."
					".KK.KKKKKKKKKKKKKKKKK."
					"KstKTtsTtTsTTtsTTstTK."
					".KTtTsTTtsTtTTsTtTTtsK"
					"KtsTTtTsTTtTsTTtsTtTK."
					".KTtsTtTTsTtTTtTsTKK.."
					"..KKTTsTtTTtsTtTKKK..."
					"...KKKKKKKKKKKKK......";
				const char* const PIC_TOPHAT =
					"....KKKKKKKKKKKK...."
					"...KggddddddddddK..."
					"...KKKKKKKKKKKKKK..."
					"...KgdddddddddddK..."
					"...KgdddddddddddK..."
					"...KgdddddddddddK..."
					"...KgdddddddddddK..."
					"...KgdddddddddddK..."
					"...KRRRRRRRRRRrrK..."
					"...KRRRRRRRRRRrrK..."
					"KKKKddddddddddddKKKK"
					"KgggdddddddddddddddK"
					".KKKKKKKKKKKKKKKKKK.";
				const char* const PIC_COWBOY =
					".......KKKK.KKKK........"
					"......KttttKttttK......."
					".....KtTtttttttttK......"
					".....KtTttttttttsK......"
					"....KtTttttttttttsK....."
					"....KtttttttttttssK....."
					".KK.KssssssYYssssssK.KK."
					"KttKKssssssYYssssssKKttK"
					"KtTttKKKKKKKKKKKKKKttttK"
					".KtTTttttttttttttttttsK."
					"..KKtttttttttttttttsKK.."
					"....KKKKKKKKKKKKKKKK....";
				const char* const PIC_MUSHROOM =
					".......KKKKKKKK......."
					".....KKRRRRRRRRKK....."
					"...KKRRWWWRRRRRRRKK..."
					"..KRRRWWWWWRRRRWWRRK.."
					".KRRRRWWWWWRRRWWWWRRK."
					".KRRRRRWWWRRRRWWWWRrK."
					"KRWWRRRRRRRRRRRWWRRRrK"
					"KWWWWRRRRRWWWRRRRRRRrK"
					"KWWWWRRRRWWWWWRRRRWWrK"
					"KrWWRRRRRWWWWWRRRWWrrK"
					".KrrrrrrrrrrrrrrrrrrK."
					"..KKKKKKKKKKKKKKKKKK..";
				const char* const PIC_SANTA =
					"........KKKKKK........"
					".....KKKRRRRRRKK......"
					"....KRRRRRRRRRRRK....."
					"...KRRRRRRRRRRRRRK...."
					"...KRRRRRRRRRRRRRrK..."
					"..KRRRRRRRRRRRKKRRrK.."
					"..KRRRRRRRRRRRK.KRrK.."
					".KKKKKKKKKKKKKKKKKKKK."
					"KWWWWWWWWWWWWWWWWKWWWK"
					"KWWwWWWwWWWwWWWwWKWWwK"
					"KwWWWwWWWwWWWwWWwKKKK."
					".KKKKKKKKKKKKKKKK.....";
				const char* const PIC_PIRATE =
					"........KKKKKKKK........"
					"......KKddddddddKK......"
					"....KKdddKWWWWKdddKK...."
					"...KddddKWWWWWWKddddK..."
					"..KdddddKWKWWKWKdddddK.."
					".KddddddKWWWWWWKddddddK."
					"KddddddddKWKKWKddddddddK"
					"KdKKddddddKWWKddddddKKdK"
					"KYYYKKKddddKKddddKKKYYYK"
					".KKYYYYKKKKKKKKKKYYYYKK."
					"...KKKYYYYYYYYYYYYKKK..."
					"......KKKKKKKKKKKK......";
				const char* const PIC_WIZARD =
					"............KKKKK....."
					"..........KKppppK....."
					".........KpppKKK......"
					"........KppppK........"
					".......KppYppK........"
					".......KpYYYpvK......."
					"......KpppYpppvK......"
					"......KppppppppvK....."
					".....KpppppppYpvK....."
					".....KpYppppYYYpvK...."
					"....KpYYYppppYpppvK..."
					"....KppYpppppppppvK..."
					"...KyyyyyyYYYYyyyyyK.."
					"KKKKyyyyyyYKKYyyyyyKKK"
					"KpppppppppppppppppvvvK"
					".KKKKKKKKKKKKKKKKKKKK.";
				const char* const PIC_HALO =
					".....KKKKKKKKKK....."
					"...KKYYYYYYYYYYKK..."
					".KKYYZZKKKKKKyyYYKK."
					"KYYZKKK......KKKyyYK"
					"KYYyKKK......KKKyyyK"
					".KKYyyyKKKKKKyyyyKK."
					"...KKyyyyyyyyyyKK..."
					".....KKKKKKKKKK.....";
				const char* const PIC_CROWN =
					"KK......KK......KK"
					"KRK....KCCK....KRK"
					".KK....KCCK....KK."
					"KYK...KYKKYK...KYK"
					"KYYK..KYYYYK..KYyK"
					"KYYYKKYYYYYYKKYYyK"
					"KZYYYYYYYYYYYYYYyK"
					"KZYYYYYRRRRYYYYyyK"
					"KZYCCYYRPRRYYCCyyK"
					"KZYCCYYRRRRYYCCyyK"
					"KYYYYYYYYYYYYYYyyK"
					"KKKKKKKKKKKKKKKKKK";
				const char* const PIC_GOGGLES =
					"...KKKKKK....KKKKKK..."
					"..KggggggK..KggggggK.."
					".KgCCCCCCgKKgCCCCCCgK."
					"KKgCWWCCBgggCWWCCBBgKK"
					"KdgCWCCCBgKKgWCCCBBgdK"
					"KdgCCCCBBgKKgCCCBBBgdK"
					"KKgCCCBBBgKKgCCBBBBgKK"
					".KKgBBBBgK..KgBBBBgKK."
					"...KggggK....KggggK..."
					"....KKKK......KKKK....";
				const char* const PIC_GARLIC =
					".........KK........."
					"........KLGK........"
					"........KLeK........"
					".......KKGeKK......."
					"......KWWTWWWK......"
					"....KKWWTWWTWWKK...."
					"...KWWWTWWWWTWWwK..."
					"..KWWWTWWWWWWTWWwK.."
					".KWWWTWWWWWWWWTWWwK."
					".KWWWTWWWWWWWWTWwwK."
					".KWWWTWWWWWWWWTWwwK."
					"..KWWWTWWWWWWTWwwK.."
					"...KKwwTwwwwTwwKK..."
					".....KKKKKKKKKK.....";
				const char* const PIC_SPARK =
					".......oo......."
					".......OO......."
					".o.....OO.....o."
					"..OO...OO...OO.."
					"...OO..OO..OO..."
					"....OO.OO.OO...."
					".....OOOOOO....."
					"..OOOOTTTTOOOOo."
					"oOOOOOTTTTOOOO.."
					".....OOOOOO....."
					"....OO.OO.OO...."
					"...OO..OO..OO..."
					"..OO...OO...OO.."
					".o.....OO.....o."
					".......OO......."
					".......oo.......";
				const char* const PIC_SPARK2 =
					"................"
					".......oo......."
					"..o....OO....o.."
					"...O...OO...O..."
					"...OO..OO..OO..."
					"....OO.OO.OO...."
					".....OOOOOO....."
					"...OOOTTTTOOO..."
					".oOOOOTTTTOOOOo."
					".....OOOOOO....."
					"....OO.OO.OO...."
					"...OO..OO..OO..."
					"...O...OO...O..."
					"..o....OO....o.."
					".......oo......."
					"................";

				const char* const PICTURES[2][NUM_HATS] =
				{
					{ "", PIC_PARTY, PIC_FLOWER, PIC_CONE, PIC_GAMER, PIC_PROPELLER, PIC_CHEF, PIC_STRAW, PIC_EGGSHELL, PIC_DETECTIVE, PIC_HEADPHONES, PIC_CAPTAIN, PIC_NEST, PIC_TOPHAT, PIC_COWBOY, PIC_MUSHROOM, PIC_SANTA, PIC_PIRATE, PIC_WIZARD, PIC_HALO, PIC_CROWN, PIC_GOGGLES, PIC_GARLIC, PIC_SPARK },
					{ "", PIC_PARTY, PIC_FLOWER, PIC_CONE, PIC_GAMER, PIC_PROPELLER2, PIC_CHEF, PIC_STRAW, PIC_EGGSHELL, PIC_DETECTIVE, PIC_HEADPHONES, PIC_CAPTAIN, PIC_NEST, PIC_TOPHAT, PIC_COWBOY, PIC_MUSHROOM, PIC_SANTA, PIC_PIRATE, PIC_WIZARD, PIC_HALO, PIC_CROWN, PIC_GOGGLES, PIC_GARLIC, PIC_SPARK2 }
				};

				const Info INFOS[NUM_HATS] =
				{
					{ "No hat", "Just as you are", 1, 0, 0, 0, false, false },
					{ "Party hat", "Somebody has to have a birthday", 2, 14, 16, 5, false, false },
					{ "Flower", "Smells better than the engine room", 3, 16, 14, 4, false, false },
					{ "Traffic cone", "\"Borrowed\" from Launch Base", 4, 16, 16, 5, false, false },
					{ "GAMER cap", "For gamers only. You know who you are", 5, 29, 18, 7, false, false },
					{ "Propeller cap", "Tails approves. It doesn't fly, though", 6, 20, 14, 5, false, true },
					{ "Chef's hat", "The dining hall needs you", 7, 20, 15, 5, false, false },
					{ "Straw hat", "Angel Island is lovely this time of year", 8, 26, 11, 6, false, false },
					{ "Eggshell", "Not quite hatched yet", 9, 20, 13, 8, false, false },
					{ "Detective cap", "Elementary, my dear Tails", 10, 22, 11, 7, false, false },
					{ "Headphones", "\"What? Who got captured?\"", 11, 22, 13, 15, false, false },
					{ "Captain's cap", "Now everybody has to listen to you. Not", 12, 22, 12, 6, false, false },
					{ "Nest", "Somebody moved in", 13, 22, 14, 6, true, false },
					{ "Top hat", "For very fancy sabotage", 14, 20, 13, 4, false, false },
					{ "Cowboy hat", "This ship ain't big enough for two spies", 15, 24, 12, 6, false, false },
					{ "Mushroom", "Please don't bounce on it", 16, 22, 12, 6, false, false },
					{ "Santa hat", "Ho ho ho! Free for everybody in December", 17, 22, 12, 6, true, false },
					{ "Pirate hat", "The Tornado has been boarded", 18, 24, 12, 6, false, false },
					{ "Wizard's hat", "\"I put on my robe and...\"", 20, 22, 16, 5, true, false },
					{ "Halo", "\"Me? The spy? Never!\"", 22, 20, 8, -4, false, false },
					{ "Crown", "King of the ship", 25, 18, 12, 4, false, false },
					{ "Pilot's goggles", "A certain doctor misses them", 30, 22, 10, 12, false, false },
					{ "Garlic", "A gift from a great admirer of himself", 0, 20, 14, 4, false, false },
					{ "Little spark", "It just likes to be around", 0, 16, 16, -3, false, true },
				};
			}


			const Info& getInfo(int hat)
			{
				return INFOS[(hat >= 0 && hat < NUM_HATS) ? hat : 0];
			}

			void paint(int hat, int frame, uint32_t* outPixels)
			{
				const Info& info = getInfo(hat);
				if (info.mWidth == 0)
					return;
				const char* const picture = PICTURES[frame & 1][hat];
				for (int k = 0; k < info.mWidth * info.mHeight; ++k)
				{
					outPixels[k] = 0;
					for (const PaletteColor& color : COLORS)
					{
						if (color.mLetter == picture[k])
							outPixels[k] = 0xff000000 | ((color.mRgb & 0xff) << 16) | (color.mRgb & 0xff00) | (color.mRgb >> 16);
					}
				}
			}

			bool isUnlocked(int hat, const Record& record, int month)
			{
				if (hat < 0 || hat >= NUM_HATS)
					return false;
				switch (hat)
				{
					case GARLIC:	return record.mVisits >= 3;
					case SPARK:		return record.mCrewWins > 0 && record.mSpyWins > 0 && record.mOtherWins > 0;
					case SANTA:		if (month == 12)  return true;  break;
					default:		break;
				}
				return getLevel(record.mXp) >= INFOS[hat].mLevel;
			}

			std::string getHint(int hat)
			{
				if (hat == GARLIC)
					return "It smells like somebody you'll meet";
				if (hat == SPARK)
					return "Win with everybody: the crew, the spies, and neither";
				return "Level " + std::to_string(getInfo(hat).mLevel);
			}

			uint8_t getForCpu(uint32_t seed, int seat)
			{
				uint32_t value = seed ^ ((uint32_t)(seat + 1) * 0x9e3779b9);
				value ^= value >> 15;
				value *= 0x85ebca6b;
				value ^= value >> 13;
				return ((value & 0xff) < 80) ? (uint8_t)(1 + (value >> 8) % (GOGGLES)) : (uint8_t)NONE;		// Nearly every third one, but not the secret ones
			}

			// Each level takes a little longer than the one before
			static uint32_t getStep(int level)
			{
				return std::min<uint32_t>(50 + (uint32_t)(level - 1) * 15, 350);
			}

			uint32_t getXpFor(int level)
			{
				uint32_t sum = 0;
				for (int k = 1; k < level; ++k)
					sum += getStep(k);
				return sum;
			}

			int getLevel(uint32_t xp)
			{
				int level = 1;
				while (level < MAX_LEVEL && xp >= getStep(level))
				{
					xp -= getStep(level);
					++level;
				}
				return level;
			}
		}
	}
}

#endif
