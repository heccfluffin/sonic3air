/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge's holiday modifiers (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSFestival.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/Game.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSGpuPresenter.h"
#include "oxygen/platform/3ds/N3DSShop.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/parts/SpriteManager.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace festival
	{
		namespace
		{
			using chaos::Holiday;

			// ----- The pictures -----

			// Drawn right here, as no image files can be added to the game's data. One letter is one pixel: K outline, W white, w gray; A and a
			// (light and dark) get another color in each variant; the rest is in "getColor".
			enum SpriteId
			{
				PRESENT_FIRST = 0, PRESENT_LAST = 3, COAL, SANTA_HAT, ROCKET, SPARK_FIRST, SPARK_LAST = SPARK_FIRST + 3, STAR, BIG_ROCKET, DUD, FLAME_FIRST, FLAME_LAST = FLAME_FIRST + 2, HEART, HEART_BROKEN,
				EGG_FIRST, EGG_LAST = EGG_FIRST + 3, EGG_GOLD, EGG_ROTTEN, BALLOON, CHILI_DOG, CAKE, CANDY_FIRST, CANDY_LAST = CANDY_FIRST + 1, PUMPKIN, BAT_UP, BAT_DOWN, SPIKER, SPIKER_STEP, NUM_SPRITES
			};

			const char* const ART_PRESENT[] =
			{
				"....KK....KK....", "...KBBK..KBBK...", "...KBbBKKBbBK...", "....KBBBBBBK....", ".KKKKKKBBKKKKKK.", "KAAAAAKBbKAAAAaK", "KAAAAAKBbKAAAAaK", "KaaaaaKBbKaaaaaK",
				".KKKKKKBbKKKKKK.", ".KAAAAKBbKAAAaK.", ".KAAAAKBbKAAAaK.", ".KAAAAKBbKAAAaK.", ".KAAAAKBbKAAAaK.", ".KAAAAKBbKAAAaK.", ".KaaaaKBbKaaaaK.", ".KKKKKKKKKKKKKK.", nullptr
			};
			const char* const ART_COAL[] =
			{
				".....KKKKK....", "...KKccCCcKK..", "..KcCWCcckckK.", ".KccCCckkkcckK", ".KcckkkcCckkkK", "KckkkcCWCckkkK", "KkcckkcCckkccK", "KkkcckkkkkcCcK", ".KkkkkcckkkckK", "..KKkkkkkkKKK.", "....KKKKKK....", nullptr
			};
			const char* const ART_SANTA_HAT[] =
			{
				"..........KKKK......", "........KKRRRRKK....", ".......KRRRRRRRrK...", "......KRRRRRRRrrrK..", ".....KRRRRRRrrKKrrK.", ".....KRRRRRrrrK.KKKK", "....KRRRRRrrrK.KWWWK", "....KRRRRRrrrK.KWWwK",
				"..KKKKKKKKKKKKK.KKK.", ".KWWWWWWWWWWWWwK....", ".KWWWWWWWWWWWwwK....", "..KKKKKKKKKKKKK.....", nullptr
			};
			const char* const ART_ROCKET[] =
			{
				".....KK.....", "....KRRK....", "...KRRRrK...", "..KRRRRrrK..", "..KKKKKKKK..", "..KWWWWwwK..", "..KYYYYyyK..", "..KWWWWwwK..", "..KBBBBbbK..", "..KWWWWwwK..", "..KYYYYyyK..", "..KWWWWwwK..",
				".KKKKKKKKKK.", "KRRKBBbbKrrK", "KRRKKKKKKrrK", "KKK..KK..KKK", ".....KK.....", ".....KK.....", ".....KK.....", nullptr
			};
			const char* const ART_SPARK[] = { "...A...", "...A...", "..AWA..", "AAWWWAA", "..AWA..", "...A...", "...A...", nullptr };
			// The fireworks (drawn for this port, with the tones and the vertical light of the game's own machines)
			const char* const ART_BIG_ROCKET[] =
			{
				"........32........", ".......2431.......", ".......2431.......", "......134321......", "......134321......", ".....12443221.....",
				".....12443221.....", "....1234332211....", "...EFHHIHHHFFEE...", "...EEFFHFFFEEEE...", "....JLMWMMLLJJ....", "....JLMWMMLLJJ....",
				"....5678776655....", "....5678776655....", "....5678776655....", "....JLMWMMLLJJ....", "....JLMWMMLLJJ....", "...356787766551...",
				"..43567877665521..", ".4335678776655221.", "4332JLMWMMLLJJ2211", "332.JLMWMMLLJJ..11", "...EFHHIHHHFFEE...", "...EEFFHFFFEEEE...",
				".......UTTQ.......",
				nullptr
			};
			const char* const ART_DUD[] =
			{
				"...........HI...........", "...........3H...........", "..........2431..........", "........12443221........", "......123343332211......", ".....12234433322211.....",
				"...EEFFHIIIHHHHFFFEEE...", "...EEEEFHHHFFFFEEEEEE...", "...QQTTUXXXUUUUTTTQQQ...", "...QQTTUXXXUUUUTTTQQQ...", "...QQTTUXXXUUUUTTTQQQ...", "...QQQFHITTTHHHQQQEEE...",
				"...QQFFHTTTHHHTQQFEEQ...", "...QEFFTTTIHHTTQFFEQQ...", "...EEFQTTIIHTTTFFFQQQ...", "...EEQQTIIITTTHFFQQQE...", "...EQQQHIITTTHHFQQQEE...", "..3QQTTUXXXUUUUTTTQQQ1..",
				".43QQTTUXXXUUUUTTTQQQ21.", "432QQTTUXXXUUUUTTTQQQ221", "432EEFFHIIIHHHHFFFEEE211", "332EEEEFHHHFFFFEEEEEE211", "32....QQTTUTTTQQQQ....11", "........QQTTTQQQ........",
				nullptr
			};
			const char* const ART_FLAME_1[] =
			{
				"..HIIH..", "..HWWH..", ".3HWWH3.", ".3HIIH3.", ".3HIIH3.", "..3HH3..",
				"..3HH3..", "...33...", "...33...",
				nullptr
			};
			const char* const ART_FLAME_2[] =
			{
				"..HIIH..", ".HIWWIH.", ".3HWWH3.", ".3HWWH3.", "..HIIH..", "..3IH3..",
				"..3HH3..", "..3HH3..", "...HH...", "...33...", "....3...",
				nullptr
			};
			const char* const ART_FLAME_3[] =
			{
				"..HIIH..", "..HWWH..", ".3HIIH3.", "..3HH3..", "..3HH3..", "...33...",
				nullptr
			};
			const char* const ART_STAR[] =
			{
				"......KK......", ".....KYYK.....", ".....KYYK.....", "KKKKKYYYYKKKKK", "KYYYYYWYYYYYyK", ".KYYYWWYYYYyK.", "..KYYYYYYYyK..", "...KYYYYYyK...", "...KYYYYYyK...", "..KYYYyyYYyK..", "..KYyyKKyyyK..", ".KyyKK..KKyyK.", ".KKK......KKK.", nullptr
			};
			const char* const ART_HEART[] =
			{
				"..KKKK...KKKK..", ".KPPPPK.KPPPPK.", "KPWWPPPKPPPPPpK", "KPWPPPPPPPPPPpK", "KPPPPPPPPPPPppK", "KPPPPPPPPPPPppK", ".KPPPPPPPPPppK.", "..KPPPPPPPppK..", "...KPPPPPppK...", "....KPPPppK....", ".....KPppK.....", "......KpK......", ".......K.......", nullptr
			};
			const char* const ART_HEART_BROKEN[] =
			{
				"..KKKK...KKKK..", ".KVVVVK.KVVVVK.", "KVWWVVK.KVVVVvK", "KVWVVK.KVVVVVvK", "KVVVVVK.KVVVvvK", "KVVVVVVK.KVVvvK", ".KVVVVK.KVVvvK.", "..KVVK.KVVvvK..", "...KVVK.KvvK...", "....KVVKvvK....", ".....KVKvK.....", "......KKK......", nullptr
			};
			const char* const ART_EGG[] =
			{
				"....KKKK....", "...KWWWWK...", "..KWWWWWwK..", ".KAAAAAAAaK.", ".KAAAAAAAaK.", "KWWBWWBWWBwK", "KWBWBBWBBWBK", "KBWWWWBWWWwK", "KAAAAAAAAAaK", "KAAAAAAAAAaK", "KWWBWWWBWWwK", "KWWWWBWWWwwK", ".KAAAAAAAaK.", ".KaAAAAAaaK.", "..KaaaaaaK..", "...KKKKKK...", nullptr
			};
			const char* const ART_EGG_PLAIN[] =
			{
				"....KKKK....", "...KAAAAK...", "..KAWWAAaK..", ".KAWWAAAAaK.", ".KAWAAAAAaK.", "KAAAAAAAAAaK", "KAAAABAAAAaK", "KAAABAAAAAaK", "KAAAABAAAaaK", "KAAAABAAAaaK", "KAAAAAAAAaaK", "KaAAAAAAaaaK", ".KaAAAAaaaK.", ".KaaaaaaaaK.", "..KaaaaaaK..", "...KKKKKK...", nullptr
			};
			const char* const ART_BALLOON[] =
			{
				".....KKKKK.....", "...KKRRRRRKK...", "..KRRRRRRRRrK..", ".KRRWWRRRRRRrK.", ".KRWWRRRRRRRrK.", ".KRWRRRRRRRRrK.", ".KRRRRRRRRRRrK.", ".KRRRRRRRRRrrK.", "..KRRRRRRRrrK..", "..KrRRRRRrrrK..", "...KrRRRrrrK...", "....KKrrrKK....", "......KrK......", ".....KrrrK.....",
				".....KKKKK.....", "......w........", ".......w.......", ".......w.......", "......w........", ".......w.......", nullptr
			};
			const char* const ART_CHILI_DOG[] =
			{
				"....KKKKKKKKKKKK....", "..KKOOOOOOOOOOooKK..", ".KOOOOOOOOOOOOOOooK.", "KKSSKKSSSKKSSSKKSSKK", "KSYYSSYYYSSYYYSSYYSK", "KSSDYYDDDYYDDDYYDSsK", "KsDDDDDDDDDDDDDDDDsK", ".KKKKKKKKKKKKKKKKKK.", ".KOOOOOOOOOOOOOOooK.", "..KoOOOOOOOOOOoooK..", "...KKooooooooooKK...", ".....KKKKKKKKKK.....", nullptr
			};
			const char* const ART_CAKE[] =
			{
				".........y........", "........yYy.......", "........YWY.......", ".........K........", "........KRK.......", "........KWK.......", "........KRK.......", "...KKKKKKWKKKKKK..", "..KWWWWWWWWWWWWwK.", ".KWWWWWWWWWWWWWwwK", ".KWPWWPPWWWPWWPwwK", ".KPPPPPPPPPPPPPppK", ".KPPKKPPPPPPKKPppK", ".KPPKWKPPPPKWKPppK", ".KPPPPPKKKKPPPPppK", ".KWWWWWWWWWWWWWwwK", ".KPPPPPPPPPPPPPppK", ".KpppppppppppppppK", "..KKKKKKKKKKKKKKK.", nullptr
			};
			const char* const ART_CANDY[] =
			{
				"KK...KKKK...KK", "KAK.KAAWWK.KaK", "KAAKAAWWAAKaaK", "KAAKAWWAAWKaaK", "KAAKWWAAWWKaaK", "KAAKWAAWWaKaaK", "KAK.KAWWaK.KaK", "KK...KKKK...KK", nullptr
			};
			const char* const ART_PUMPKIN[] =
			{
				".........KKK........", "........KGGK........", ".....KKKKGgKKKK.....", "...KKNNKNNNNKNNKK...", "..KNNNKNNNNNNKNNnK..", ".KNNNNKNNNNNNKNNNnK.", ".KNNYKNNNNNNNNKYNnK.", "KNNKYYKNNNNNNKYYKNnK", "KNKYYYYKNNNNKYYYYKnK", "KNKKKKKKNNNNKKKKKKnK",
				"KNNNNNNNNKKNNNNNNNnK", "KNNKKNNNNNNNNNNKKNnK", "KNNKYKKNKKKKNKKYKnnK", ".KNNKYYKYYYYKYYKNnK.", ".KNNNKYYYKKYYYKNNnK.", "..KNNNKKKNNKKKNNnK..", "...KKnnnnnnnnnnKK...", ".....KKKKKKKKKK.....", nullptr
			};
			const char* const ART_BAT_UP[] =
			{
				".KK..............KK.", "KVVKK..K....K..KKVVK", "KVVVVK.KK..KK.KVVVVK", ".KVVVVKKVKKVKKVVVVK.", ".KVVVVVVRVVRVVVVVVK.", "..KVVVVVVVVVVVVVVK..", "..KVKKVVWVVWVVKKVK..", "...K..KVVVVVVK..K...", ".......KKVVKK.......", ".........KK.........", nullptr
			};
			const char* const ART_BAT_DOWN[] =
			{
				".......K....K.......", ".......KK..KK.......", "....KKKKVKKVKKKK....", "..KKVVVVRVVRVVVVKK..", ".KVVVVVVVVVVVVVVVVK.", "KVVVVVVVWVVWVVVVVVVK", "KVVKKVVVVVVVVVVKKVVK", "KVK..KVKKVVKKVK..KVK", "KK....K..KK..K....KK", nullptr
			};

			// A little robot under a shell of spikes
			const char* const ART_SPIKER[] =
			{
				"..........KK..........", ".....K...KWWK...K.....", "....KWK..KWwK..KWK....", ".K..KWwK.KWwK.KWwK..K.", "KWK.KWwKKKWwKKKWwK.KWK", "KWwKKRRRRKKKKRRRrKKWwK", ".KWwRRRRRRRRRRRRrrWwK.", "..KRRWWRRRRRRRRRRrrK..", ".KRRWRRRRRRRRRRRRrrrK.",
				".KRRRRRRRRRRRRRRRrrrK.", ".KKKKKKKKKKKKKKKKKKKK.", ".KCCKYYYKCCCCKYYYKCcK.", ".KCCKYKYKCCCCKYKYKCcK.", ".KCCCKKKCCCCCCKKKCccK.", "..KcCCCCCCCCCCCCCccK..", "...KKKKKKKKKKKKKKKK...", "...KkkK.KkkK.KkkK.....", "...KKKK.KKKK.KKKK.....", nullptr
			};
			const char* const ART_SPIKER_STEP[] =
			{
				"..........KK..........", ".....K...KWWK...K.....", "....KWK..KWwK..KWK....", ".K..KWwK.KWwK.KWwK..K.", "KWK.KWwKKKWwKKKWwK.KWK", "KWwKKRRRRKKKKRRRrKKWwK", ".KWwRRRRRRRRRRRRrrWwK.", "..KRRWWRRRRRRRRRRrrK..", ".KRRWRRRRRRRRRRRRrrrK.",
				".KRRRRRRRRRRRRRRRrrrK.", ".KKKKKKKKKKKKKKKKKKKK.", ".KCCKYYYKCCCCKYYYKCcK.", ".KCCKYKYKCCCCKYKYKCcK.", ".KCCCKKKCCCCCCKKKCccK.", "..KcCCCCCCCCCCCCCccK..", "...KKKKKKKKKKKKKKKK...", ".....KkkK.KkkK.KkkK...", ".....KKKK.KKKK.KKKK...", nullptr
			};

			struct SpriteArt
			{
				const char* const* mRows;
				uint32 mLight, mDark;			// For A and a, as 0xRRGGBB
				uint32 mRibbon, mRibbonDark;	// For B and b
			};
			const SpriteArt SPRITES[NUM_SPRITES] =
			{
				{ ART_PRESENT, 0xe83838, 0xa01828, 0xffe060, 0xd09818 }, { ART_PRESENT, 0x38b850, 0x187838, 0xff5050, 0xb01830 }, { ART_PRESENT, 0x4080f8, 0x2048b0, 0xf8f8ff, 0xa8b8e0 }, { ART_PRESENT, 0xb858e8, 0x7028a8, 0x70f0a0, 0x28a060 },
				{ ART_COAL, 0, 0, 0, 0 }, { ART_SANTA_HAT, 0, 0, 0, 0 }, { ART_ROCKET, 0, 0, 0x4080f8, 0x2048b0 },
				{ ART_SPARK, 0xff6060, 0, 0, 0 }, { ART_SPARK, 0xffd040, 0, 0, 0 }, { ART_SPARK, 0x60e8ff, 0, 0, 0 }, { ART_SPARK, 0xe080ff, 0, 0, 0 },
				{ ART_STAR, 0, 0, 0, 0 }, { ART_BIG_ROCKET, 0, 0, 0, 0 }, { ART_DUD, 0, 0, 0, 0 },
				{ ART_FLAME_1, 0, 0, 0, 0 }, { ART_FLAME_2, 0, 0, 0, 0 }, { ART_FLAME_3, 0, 0, 0, 0 }, { ART_HEART, 0, 0, 0, 0 }, { ART_HEART_BROKEN, 0, 0, 0, 0 },
				{ ART_EGG, 0xff80b0, 0xd04880, 0x50c8f0, 0 }, { ART_EGG, 0x60c8ff, 0x2888d0, 0xffa030, 0 }, { ART_EGG, 0xffd850, 0xd89818, 0xe050a0, 0 }, { ART_EGG, 0x88e060, 0x48a030, 0x9050e0, 0 },
				{ ART_EGG_PLAIN, 0xffd840, 0xd08810, 0xffd840, 0 }, { ART_EGG_PLAIN, 0x98a858, 0x586830, 0x303818, 0 },
				{ ART_BALLOON, 0, 0, 0, 0 }, { ART_CHILI_DOG, 0, 0, 0, 0 }, { ART_CAKE, 0, 0, 0, 0 }, { ART_CANDY, 0xff9020, 0xd05808, 0, 0 }, { ART_CANDY, 0x68d850, 0x309028, 0, 0 },
				{ ART_PUMPKIN, 0, 0, 0, 0 }, { ART_BAT_UP, 0, 0, 0, 0 }, { ART_BAT_DOWN, 0, 0, 0, 0 }, { ART_SPIKER, 0, 0, 0, 0 }, { ART_SPIKER_STEP, 0, 0, 0, 0 }
			};

			uint32 getColor(char letter, const SpriteArt& art)
			{
				switch (letter)
				{
					case 'K':  return 0x181020;
					case 'W':  return 0xffffff;
					case 'w':  return 0xb8c0d8;
					case 'A':  return art.mLight;
					case 'a':  return art.mDark;
					case 'B':  return art.mRibbon;
					case 'b':  return art.mRibbonDark;
					case 'R':  return 0xf04040;
					case 'r':  return 0xa81830;
					case 'Y':  return 0xffe048;
					case 'y':  return 0xe09010;
					case 'P':  return 0xff70a8;
					case 'p':  return 0xd03878;
					case 'V':  return 0x684890;
					case 'v':  return 0x402860;
					case 'C':  return 0x7880a0;
					case 'c':  return 0x505870;
					case 'k':  return 0x303440;
					case 'O':  return 0xe8a850;
					case 'o':  return 0xb87028;
					case 'S':  return 0xc84828;
					case 's':  return 0x902818;
					case 'D':  return 0x783018;
					case 'G':  return 0x58a038;
					case 'g':  return 0x306820;
					case 'N':  return 0xff9028;
					case 'n':  return 0xc85810;
					case '1':  return 0x680018;
					case '2':  return 0xa80820;
					case '3':  return 0xe82820;
					case '4':  return 0xff8058;
					case '5':  return 0x202078;
					case '6':  return 0x2850c0;
					case '7':  return 0x4898f8;
					case '8':  return 0xa8dcff;
					case 'E':  return 0x784000;
					case 'F':  return 0xc07808;
					case 'H':  return 0xf8c020;
					case 'I':  return 0xfff0a0;
					case 'J':  return 0x585878;
					case 'L':  return 0x9090b0;
					case 'M':  return 0xd0d0e8;
					case 'Q':  return 0x202030;
					case 'T':  return 0x383850;
					case 'U':  return 0x606080;
					case 'X':  return 0x9898b8;
					default:   return 0;
				}
			}

			uint64 gKeys[NUM_SPRITES] = {};
			Recti gSizes[NUM_SPRITES];

			void prepareSprites()
			{
				// They're tiny, so all of them at once don't take any time worth mentioning
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				for (int k = 0; k < NUM_SPRITES; ++k)
				{
					const SpriteArt& art = SPRITES[k];
					const int width = (int)strlen(art.mRows[0]);
					int height = 0;
					while (nullptr != art.mRows[height])
						++height;
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_festival_%02d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Bitmap& bitmap = sprite.accessBitmap();
					bitmap.create(width, height, 0);
					for (int y = 0; y < height; ++y)
					{
						const char* row = art.mRows[y];
						const int length = std::min((int)strlen(row), width);
						for (int x = 0; x < length; ++x)
						{
							if (row[x] == '.')
								continue;
							const uint32 rgb = getColor(row[x], art);
							bitmap.setPixel(x, y, 0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16));
						}
					}
					sprite.mOffset = Vec2i(-width / 2, -height / 2);
					++item.mChangeCounter;
					gSizes[k] = Recti(0, 0, width, height);
				}
			}

			// ----- State -----

			enum class Kind : uint8 { PRESENT, COAL, ROCKET, DUD, SPARK, STAR, HEART, HEART_BROKEN, EGG, EGG_GOLD, EGG_ROTTEN, CHILI_DOG, CAKE, CANDY, PUMPKIN, BAT, SPIKER };

			struct Thing
			{
				bool mActive = false;
				Kind mKind = Kind::PRESENT;
				int mVariant = 0;
				float mX = 0.0f, mY = 0.0f;
				float mVelocityX = 0.0f, mVelocityY = 0.0f;
				bool mOnGround = false;
				int mAge = 0;
				int mLife = 0;
				float mAngle = 0.0f;
				bool mUsed = false;
			};

			struct World
			{
				int mX = 0, mY = 0;
				int mVelocityX = 0;				// In 1/256 pixels
				int mCameraX = 0, mCameraY = 0;
				int mWidth = 400, mHeight = 224;
				bool mFree = false;				// In the normal state, and not held by anything
				bool mUnbeatable = false;		// Blinking, invincible or super
				bool mAttacking = false;		// Rolling or something like it
				bool mBonusAttack = false;		// Invincible or super
				bool mInAir = false;
				bool mLookingLeft = false;
				int mRings = 0;
			};

			struct Santa
			{
				bool mThere = false;
				bool mLeaving = false;
				float mX = 0.0f, mY = 0.0f;		// On the screen
				int mSide = 1;
				int mTimer = 0;
				int mHurt = 0;
			};

			const int MAX_THINGS = 28;
			const int LAUNCH_AGE = 60;				// That's how long a rocket's fuse burns
			const int DUD_FUSE = 130;				// Same, from when it landed
			const int INTRO_FRAMES = 240;			// The rules are on the screen
			const float GRAVITY = 0.12f;

			const uint8 SFX_RING = 0x33;
			const uint8 SFX_SHIELD = 0x3a;
			const uint8 SFX_POP = 0x3d;
			const uint8 SFX_FIRE = 0x43;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_SPIKES = 0x52;
			const uint8 SFX_TICK = 0x5b;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_BURST = 0xb4;

			Holiday gHoliday = Holiday::NONE;
			int gFrames = 0;
			int gAnimation = 0;
			int gNextGood = 0;
			int gNextBad = 0;
			int gSpawned = 0;
			int gChiliDogs = 0;
			World gWorld;
			Santa gSanta;
			Thing gThings[MAX_THINGS];

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}
			inline int randomBetween(int minimum, int maximum)  { return minimum + (int)random((uint32)(maximum - minimum + 1)); }
			inline float randomFloat(float minimum, float maximum)  { return minimum + (maximum - minimum) * (float)random(1001) / 1000.0f; }

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			void readWorld()
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 bonus = emulatorInterface.readMemory8(0xffffb02b);
				const uint8 animation = emulatorInterface.readMemory8(0xffffb020);
				const uint8 character = emulatorInterface.readMemory8(0xffffb038);
				gWorld.mX = emulatorInterface.readMemory16(0xffffb010);
				gWorld.mY = emulatorInterface.readMemory16(0xffffb014);
				gWorld.mVelocityX = (int16)emulatorInterface.readMemory16(0xffffb018);
				gWorld.mCameraX = emulatorInterface.readMemory16(0xffffee80);
				gWorld.mCameraY = emulatorInterface.readMemory16(0xffffee84);
				gWorld.mWidth = VideoOut::instance().getScreenWidth();
				gWorld.mHeight = VideoOut::instance().getScreenHeight();
				gWorld.mFree = emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xffffb02e) == 0;
				gWorld.mUnbeatable = emulatorInterface.readMemory8(0xffffb034) != 0 || (bonus & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;
				gWorld.mAttacking = animation == 0x02 || animation == 0x03 || emulatorInterface.readMemory8(0xffffb03d) != 0 || (emulatorInterface.readMemory8(0xffffb02f) == 1 && character != 1) ||
									(bonus & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;
				gWorld.mBonusAttack = (bonus & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;
				gWorld.mInAir = (emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0;
				gWorld.mLookingLeft = (emulatorInterface.readMemory8(0xffffb02a) & 0x01) != 0;
				gWorld.mRings = emulatorInterface.readMemory16(0xfffffe20);
			}

			// ----- What there is to get -----

			void giveRings(int count)
			{
				gWorld.mRings = std::min(gWorld.mRings + count, 999);
				emu().writeMemory16(0xfffffe20, (uint16)gWorld.mRings);						// ring_counter
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
				playSound(SFX_RING);
			}

			void giveShield()
			{
				if ((emu().readMemory8(0xffffb02b) & 0x71) != 0 || emu().readMemory8(0xfffffe19) != 0)
				{
					giveRings(10);		// There's one already
					return;
				}
				const int shield = randomBetween(n3ds::shop::SHIELD_FIRE, n3ds::shop::SHIELD_BUBBLE);
				if (Game::instance().giveShield(shield))
					playSound((shield == n3ds::shop::SHIELD_FIRE) ? 0x3e : (shield == n3ds::shop::SHIELD_LIGHTNING) ? 0x41 : 0x3f);
				else
					giveRings(10);
			}

			void giveInvincibility()
			{
				// Like the monitor (ItemEffect.ApplyInvincibility), only the music stays as it is
				if (emu().readMemory8(0xfffffe19) != 0)
				{
					giveRings(10);
					return;
				}
				emu().writeMemory8(0xffffb02b, emu().readMemory8(0xffffb02b) | 0x02);
				emu().writeMemory8(0xffffb035, 100);					// Counts down every 8 frames: 13 seconds
				emu().writeMemory32(0xffffcd7c, 0x0187f0);				// Invincibility.Init: the stars
				emu().writeMemory16(0xffffcd7c + 0x42, 0xb000);
				playSound(SFX_SHIELD);
			}

			void hurt(bool fromRight, const char* what)
			{
				if (!gWorld.mFree || gWorld.mUnbeatable || fairplay::isInLoop())
					return;
				RMX_LOG_INFO("Festival: hurt by " << what);
				robotnikraid::hurtCharacter(fromRight);
				gWorld.mFree = false;		// Only one hit in a frame
			}

			// Off something that was jumped on
			void bounceOff()
			{
				const int velocityY = (int16)emu().readMemory16(0xffffb01a);
				if ((emu().readMemory8(0xffffb02a) & 0x02) != 0 && velocityY > 0)
					emu().writeMemory16(0xffffb01a, (uint16)(int16)-std::max(velocityY, 0x300));
			}

			// ----- What a rocket turns into: only light, nothing of it hurts -----

			struct Glitter
			{
				float mX = 0.0f, mY = 0.0f;
				float mVelocityX = 0.0f, mVelocityY = 0.0f;
				float mWeight = 0.0f;
				int mAge = 0;
				int mLife = 0;					// 0: free
				uint8 mHue = 0;					// Of GLITTER_HUES
				uint8 mSize = 0;				// 0 is the biggest
			};
			const int MAX_GLITTER = 110;
			const int NUM_HUES = 5;
			Glitter gGlitter[MAX_GLITTER];
			int gNextGlitter = 0;

			void addGlitter(float x, float y, float velocityX, float velocityY, int life, int hue, int size, float weight = 0.022f)
			{
				// The oldest one goes if there are too many
				Glitter& glitter = gGlitter[gNextGlitter];
				gNextGlitter = (gNextGlitter + 1) % MAX_GLITTER;
				glitter.mX = x;
				glitter.mY = y;
				glitter.mVelocityX = velocityX;
				glitter.mVelocityY = velocityY;
				glitter.mWeight = weight;
				glitter.mAge = 0;
				glitter.mLife = life;
				glitter.mHue = (uint8)(hue % NUM_HUES);
				glitter.mSize = (uint8)size;
			}

			void updateGlitter()
			{
				for (Glitter& glitter : gGlitter)
				{
					if (glitter.mLife == 0)
						continue;
					if (++glitter.mAge >= glitter.mLife)
					{
						glitter.mLife = 0;
						continue;
					}
					// Out fast, then it hangs in the air and sinks
					glitter.mX += glitter.mVelocityX;
					glitter.mY += glitter.mVelocityY;
					glitter.mVelocityX *= 0.945f;
					glitter.mVelocityY = glitter.mVelocityY * 0.945f + glitter.mWeight;
				}
			}

			// ----- Things -----

			Thing* addThing(Kind kind, float x, float y, float velocityX, float velocityY, int life)
			{
				for (Thing& thing : gThings)
				{
					if (thing.mActive)
						continue;
					thing = Thing();
					thing.mActive = true;
					thing.mKind = kind;
					thing.mVariant = (int)random(4);
					thing.mX = x;
					thing.mY = y;
					thing.mVelocityX = velocityX;
					thing.mVelocityY = velocityY;
					thing.mLife = life;
					return &thing;
				}
				return nullptr;
			}

			// Where the character will be soon, so things come down on the way and not behind
			inline float getPlaceAhead(int spread)
			{
				return (float)(gWorld.mX + clamp(gWorld.mVelocityX * 40 / 256, -170, 170) + randomBetween(-spread, spread));
			}

			bool findGround(int x, int y, int& outY)
			{
				bool open = false;
				for (int k = 0; k < 28; ++k, y += 8)
				{
					const bool solid = robotnikraid::isSolid(x, y);
					if (solid && open)
					{
						while (robotnikraid::isSolid(x, y - 1))
							--y;
						outY = y;
						return true;
					}
					open = open || !solid;
				}
				return false;
			}

			// Falling with gravity; true if it hit the ground just now
			bool fall(Thing& thing, int halfHeight, float gravity, float maximum)
			{
				thing.mVelocityY = std::min(thing.mVelocityY + gravity, maximum);
				thing.mX += thing.mVelocityX;
				thing.mY += thing.mVelocityY;
				const int x = roundToInt(thing.mX);
				if (thing.mVelocityY <= 0.0f || !robotnikraid::isSolid(x, roundToInt(thing.mY) + halfHeight) || robotnikraid::isSolid(x, roundToInt(thing.mY) - halfHeight))
					return false;
				for (int k = 0; k < 16 && robotnikraid::isSolid(x, roundToInt(thing.mY) + halfHeight - 1); ++k)
					thing.mY -= 1.0f;
				return true;
			}

			// Rolling along the ground, turning around at walls, falling off ledges
			void roll(Thing& thing, int radius)
			{
				if (!thing.mOnGround)
				{
					const float velocityY = thing.mVelocityY;
					if (fall(thing, radius, GRAVITY * 1.6f, 6.0f))
					{
						thing.mOnGround = (velocityY < 2.0f);
						thing.mVelocityY = thing.mOnGround ? 0.0f : velocityY * -0.45f;
					}
				}
				else
				{
					thing.mX += thing.mVelocityX;
					const int x = roundToInt(thing.mX);
					if (robotnikraid::isSolid(x + ((thing.mVelocityX > 0.0f) ? radius : -radius), roundToInt(thing.mY) - radius / 2))
					{
						thing.mX -= thing.mVelocityX;
						thing.mVelocityX = -thing.mVelocityX;
					}
					for (int k = 0; k < 6 && robotnikraid::isSolid(x, roundToInt(thing.mY) + radius - 1); ++k)
						thing.mY -= 1.0f;
					for (int k = 0; k < 6 && !robotnikraid::isSolid(x, roundToInt(thing.mY) + radius); ++k)
						thing.mY += 1.0f;
					thing.mOnGround = robotnikraid::isSolid(x, roundToInt(thing.mY) + radius);
				}
				thing.mAngle += thing.mVelocityX / (float)radius;
			}

			void dropCandy(float x, float y, int count)
			{
				for (int k = 0; k < count; ++k)
					addThing(Kind::CANDY, x, y, ((float)k - (float)(count - 1) * 0.5f) * 1.1f, randomFloat(-3.2f, -2.4f), 7 * 60);
			}

			void smashPumpkin(float x, float y)
			{
				// Trick or treat!
				const uint32 roll = random(100);
				if (roll < 30)
				{
					// It jumps out, in the direction the character isn't going, so there's a moment to get away
					if (Thing* spiker = addThing(Kind::SPIKER, x, y - 6.0f, gWorld.mLookingLeft ? 0.9f : -0.9f, -3.6f, 9 * 60))
						spiker->mOnGround = false;
					playSound(SFX_SPIKES);
				}
				else if (roll < 65)
					dropCandy(x, y, 4);
				else if (roll < 80)
					giveShield();
				else if (roll < 92)
				{
					robotnikraid::giveSpeedShoes(true);
					playSound(SFX_RING);
				}
				else
					giveInvincibility();
				RMX_LOG_INFO("Festival: " << ((roll < 30) ? "trick" : "treat") << " (" << roll << ")");
			}

			void burst(Thing& rocket)
			{
				playSound(SFX_BURST);
				rocket.mActive = false;
				const float x = rocket.mX;
				const float y = rocket.mY;
				const int hue = (int)random(NUM_HUES);
				const int other = (hue + 1 + (int)random(NUM_HUES - 1)) % NUM_HUES;
				const auto ring = [&](int count, float speed, int color, int size, int life, float squeeze)
				{
					for (int k = 0; k < count; ++k)
					{
						const float angle = ((float)k + 0.5f) * 6.2831853f / (float)count;
						addGlitter(x, y, std::cos(angle) * speed, std::sin(angle) * speed * squeeze, life + (int)random(12), color, size);
					}
				};
				switch (rocket.mVariant & 3)
				{
					case 0:		// A ball in two colors
						ring(18, 5.2f, hue, 0, 74, 1.0f);
						ring(12, 3.4f, hue, 1, 66, 1.0f);
						ring(7, 1.7f, other, 0, 60, 1.0f);
						break;

					case 1:		// A golden willow
						for (int k = 0; k < 30; ++k)
						{
							const float angle = (float)k * 6.2831853f / 30.0f;
							const float speed = ((k % 3) == 0) ? 5.0f : ((k % 3) == 1) ? 3.9f : 2.6f;
							addGlitter(x, y, std::cos(angle) * speed, std::sin(angle) * speed - 0.9f, 84 + (int)random(24), 1, k & 1, 0.05f);
						}
						break;

					case 2:		// A star with five points
						for (int k = 0; k < 40; ++k)
						{
							// Along its outline: out to a point and back in
							const float along = (float)(k % 8) / 8.0f;
							const float from = ((float)(k / 8) * 2.0f) * 0.6283185f - 1.5707963f;
							const bool inwards = (along < 0.5f);
							const float part = inwards ? along * 2.0f : along * 2.0f - 1.0f;
							const float radius0 = inwards ? 5.4f : 2.3f, radius1 = inwards ? 2.3f : 5.4f;
							const float angle0 = from + (inwards ? 0.0f : 0.6283185f), angle1 = angle0 + 0.6283185f;
							addGlitter(x, y, std::cos(angle0) * radius0 * (1.0f - part) + std::cos(angle1) * radius1 * part,
								std::sin(angle0) * radius0 * (1.0f - part) + std::sin(angle1) * radius1 * part, 76, hue, (k % 4 == 0) ? 0 : 1);
						}
						ring(5, 1.0f, 1, 0, 60, 1.0f);
						break;

					default:	// A planet with a ring, or just a big golden ring
						ring(26, 5.4f, 1, 0, 78, 0.45f);
						ring(14, 2.4f, other, 0, 70, 1.0f);
						break;
				}
				addThing(Kind::STAR, x - 26.0f, y + 4.0f, -0.5f, -1.0f, 8 * 60);
				addThing(Kind::STAR, x, y - 10.0f, 0.0f, -1.4f, 8 * 60);
				addThing(Kind::STAR, x + 26.0f, y + 4.0f, 0.5f, -1.0f, 8 * 60);
			}

			// The striped one doesn't fly anymore: it goes off on the ground, always in the same way, so it can be learned
			void burstDud(Thing& dud)
			{
				playSound(SFX_BURST);
				dud.mActive = false;
				robotnikraid::spawnExplosion(roundToInt(dud.mX), roundToInt(dud.mY));
				static const float SPARKS[6][2] = { { -3.1f, -2.2f }, { -2.0f, -3.4f }, { -0.8f, -4.3f }, { 0.8f, -4.3f }, { 2.0f, -3.4f }, { 3.1f, -2.2f } };
				for (const auto& spark : SPARKS)
					addThing(Kind::SPARK, dud.mX, dud.mY - 6.0f, spark[0], spark[1], 80);
			}

			void openPresent()
			{
				const uint32 roll = random(100);
				if (roll < 50)
					giveRings(10);
				else if (roll < 60)
					giveRings(25);
				else if (roll < 80)
					giveShield();
				else if (roll < 92)
				{
					robotnikraid::giveSpeedShoes(true);
					playSound(SFX_RING);
				}
				else
					giveInvincibility();
				RMX_LOG_INFO("Festival: a present (" << roll << ")");
			}

			void updateThing(Thing& thing)
			{
				if (++thing.mAge > thing.mLife && thing.mKind != Kind::CAKE)
				{
					thing.mActive = false;
					return;
				}

				// How it moves
				int radius = 9;
				switch (thing.mKind)
				{
					case Kind::PRESENT:
					case Kind::COAL:
					case Kind::CAKE:
					case Kind::CANDY:
						radius = (thing.mKind == Kind::CANDY) ? 5 : (thing.mKind == Kind::COAL) ? 6 : (thing.mKind == Kind::CAKE) ? 10 : 8;
						if (!thing.mOnGround && fall(thing, radius, (thing.mKind == Kind::PRESENT) ? 0.05f : GRAVITY, (thing.mKind == Kind::PRESENT) ? 2.2f : 4.0f))
						{
							// A little hop first
							if (thing.mVelocityY > 1.5f)
							{
								thing.mVelocityY *= -0.35f;
								thing.mVelocityX *= 0.5f;
							}
							else
							{
								thing.mOnGround = true;
								if (thing.mKind == Kind::COAL)
									thing.mLife = std::min(thing.mLife, thing.mAge + 150);
								if (thing.mKind == Kind::CAKE)
									thing.mAge = 0;		// Now it ticks
							}
						}
						break;

					case Kind::STAR:
					case Kind::CHILI_DOG:
						radius = (thing.mKind == Kind::STAR) ? 7 : 6;
						if (!thing.mOnGround)
						{
							thing.mX += std::sin((float)thing.mAge * 0.05f) * 0.5f;
							if (fall(thing, radius, 0.03f, 0.9f))
								thing.mOnGround = true;
							thing.mVelocityX *= 0.98f;
						}
						break;

					case Kind::ROCKET:
						if (thing.mAge < LAUNCH_AGE)
						{
							if ((thing.mAge % 5) == 0)
								addGlitter(thing.mX, thing.mY + 13.0f, randomFloat(-1.2f, 1.2f), randomFloat(-1.4f, -0.2f), 16, 1, 2, 0.06f);
							break;
						}
						if (thing.mAge == LAUNCH_AGE)
							playSound(SFX_FIRE);
						thing.mVelocityY = std::max(thing.mVelocityY - 0.35f, -7.0f);
						thing.mY += thing.mVelocityY;
						thing.mAngle = std::sin((float)thing.mAge * 0.35f) * 0.06f;
						if ((thing.mAge & 1) == 0)
							addGlitter(thing.mX + randomFloat(-2.0f, 2.0f), thing.mY + 18.0f, randomFloat(-0.5f, 0.5f), randomFloat(0.4f, 1.4f), 26, (thing.mAge & 2) ? 1 : 0, 1 + (int)random(2));
						// Nobody on it: it bursts in the part of the sky that can be seen. Otherwise it takes them along, far up
						if (thing.mAge > LAUNCH_AGE + 36 || (!thing.mUsed && thing.mAge > LAUNCH_AGE + 8 && thing.mY < (float)gWorld.mCameraY + 66.0f) || (thing.mAge > LAUNCH_AGE + 10 && robotnikraid::isSolid(roundToInt(thing.mX), roundToInt(thing.mY) - 16)))
						{
							burst(thing);
							return;
						}
						break;

					case Kind::DUD:
						radius = 11;
						if (!thing.mOnGround)
						{
							if (fall(thing, 12, GRAVITY, 3.2f))
							{
								thing.mOnGround = true;
								thing.mAge = 10;
								playSound(SFX_THROW);
							}
						}
						else if (thing.mAge > DUD_FUSE)
						{
							burstDud(thing);
							return;
						}
						else
						{
							if ((thing.mAge % ((thing.mAge < DUD_FUSE / 2) ? 30 : 12)) == 0)
								playSound(SFX_TICK);
							if ((thing.mAge % 4) == 0)
								addGlitter(thing.mX, thing.mY - 13.0f, randomFloat(-1.0f, 1.0f), randomFloat(-1.8f, -0.6f), 16, thing.mAge & 1, 2, 0.08f);
						}
						break;

					case Kind::SPARK:
						radius = 4;
						thing.mX += thing.mVelocityX;
						thing.mY += thing.mVelocityY;
						thing.mVelocityY += 0.11f;
						thing.mAngle = std::atan2(-thing.mVelocityX, thing.mVelocityY) + 3.1415927f;		// The tip trails behind
						if (thing.mAge > 12 && robotnikraid::isSolid(roundToInt(thing.mX), roundToInt(thing.mY)))
						{
							thing.mActive = false;
							return;
						}
						break;

					case Kind::HEART:
						thing.mX += std::sin((float)thing.mAge * 0.06f + (float)thing.mVariant) * 0.8f;
						thing.mY += thing.mVelocityY;
						if (thing.mY < (float)(gWorld.mCameraY - 60))
							thing.mActive = false;
						break;

					case Kind::HEART_BROKEN:
					{
						// Slowly after the character
						const float dx = (float)gWorld.mX - thing.mX;
						const float dy = (float)gWorld.mY - thing.mY;
						const float distance = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
						thing.mVelocityX += clamp(dx / distance * 1.7f - thing.mVelocityX, -0.04f, 0.04f);
						thing.mVelocityY += clamp(dy / distance * 1.7f - thing.mVelocityY, -0.04f, 0.04f);
						thing.mX += thing.mVelocityX;
						thing.mY += thing.mVelocityY;
						break;
					}

					case Kind::EGG:
					case Kind::EGG_GOLD:
					case Kind::EGG_ROTTEN:
					{
						radius = 8;
						const bool wasOnGround = thing.mOnGround;
						roll(thing, radius);
						if (!wasOnGround && thing.mOnGround && !thing.mUsed)
						{
							// Off it goes
							thing.mUsed = true;
							const float speed = (thing.mKind == Kind::EGG_GOLD) ? 3.2f : 2.2f;
							thing.mVelocityX = (thing.mX < (float)gWorld.mX) ? -speed : speed;
						}
						break;
					}

					case Kind::PUMPKIN:
						radius = 9;
						roll(thing, radius);
						break;

					case Kind::SPIKER:
						// Walks after the character
						radius = 9;
						if (thing.mOnGround && (thing.mAge % 40) == 0)
							thing.mVelocityX = (thing.mX < (float)gWorld.mX) ? 0.9f : -0.9f;
						roll(thing, radius);
						thing.mAngle = 0.0f;
						break;

					case Kind::BAT:
						thing.mX += thing.mVelocityX;
						thing.mY += std::cos((float)thing.mAge * 0.07f) * 1.7f;
						break;
				}

				// Left far behind
				if (std::abs(thing.mX - (float)gWorld.mX) > 700.0f || thing.mY > (float)(gWorld.mCameraY + gWorld.mHeight + 300))
				{
					thing.mActive = false;
					return;
				}

				const int dx = roundToInt(thing.mX) - gWorld.mX;
				const int dy = roundToInt(thing.mY) - gWorld.mY;

				if (thing.mKind == Kind::CAKE)
				{
					// Two seconds to get away from it
					if (!thing.mOnGround)
						return;
					if (thing.mAge < 120)
					{
						if ((thing.mAge % ((thing.mAge < 60) ? 30 : 15)) == 1)
							playSound(SFX_TICK);
						return;
					}
					robotnikraid::spawnExplosion(roundToInt(thing.mX), roundToInt(thing.mY));
					robotnikraid::spawnExplosion(roundToInt(thing.mX) - 16, roundToInt(thing.mY) - 8);
					robotnikraid::spawnExplosion(roundToInt(thing.mX) + 16, roundToInt(thing.mY) - 8);
					playSound(SFX_BURST);
					thing.mActive = false;
					if (dx * dx + dy * dy < 48 * 48)
						hurt(dx > 0, "a cake");
					return;
				}

				// The touch
				if (!gWorld.mFree || thing.mAge < ((thing.mKind == Kind::SPIKER) ? 45 : 8) || std::abs(dx) > radius + 9 || std::abs(dy) > radius + 17)
					return;
				switch (thing.mKind)
				{
					case Kind::PRESENT:
						openPresent();
						thing.mActive = false;
						break;

					case Kind::STAR:
					case Kind::HEART:
					case Kind::CANDY:
						giveRings(5);
						thing.mActive = false;
						break;

					case Kind::EGG:
						giveRings(10);
						thing.mActive = false;
						break;

					case Kind::EGG_GOLD:
						giveShield();
						giveRings(20);
						thing.mActive = false;
						break;

					case Kind::EGG_ROTTEN:
						robotnikraid::giveSpeedShoes(false);
						playSound(SFX_POP);
						thing.mActive = false;
						break;

					case Kind::CHILI_DOG:
						if ((++gChiliDogs % 5) == 0)
							giveInvincibility();		// That one was hot
						giveRings(10);
						thing.mActive = false;
						break;

					case Kind::ROCKET:
						// Standing next to it (or jumping onto it) is enough: up you go, right to where it bursts
						if (!thing.mUsed && thing.mAge >= LAUNCH_AGE && thing.mAge < LAUNCH_AGE + 30)
						{
							thing.mUsed = true;
							robotnikraid::bounceCharacter();
						}
						break;

					case Kind::DUD:
						// Put out with a jump, before it goes off. Touching it does nothing
						if (gWorld.mAttacking)
						{
							thing.mActive = false;
							bounceOff();
							playSound(SFX_POP);
							robotnikraid::spawnExplosion(roundToInt(thing.mX), roundToInt(thing.mY));
							giveRings(10);
						}
						break;

					case Kind::COAL:
					case Kind::HEART_BROKEN:
					case Kind::PUMPKIN:
					case Kind::BAT:
						if (gWorld.mAttacking)
						{
							thing.mActive = false;
							bounceOff();
							if (thing.mKind == Kind::HEART_BROKEN)
							{
								playSound(SFX_POP);
								addThing(Kind::HEART, thing.mX - 10.0f, thing.mY, 0.0f, -0.9f, 6 * 60);
								addThing(Kind::HEART, thing.mX + 10.0f, thing.mY, 0.0f, -1.2f, 6 * 60);
							}
							else
							{
								robotnikraid::spawnExplosion(roundToInt(thing.mX), roundToInt(thing.mY));
								playSound(SFX_POP);
								if (thing.mKind != Kind::COAL)
									{
									if (thing.mKind == Kind::PUMPKIN)
										smashPumpkin(thing.mX, thing.mY);
									else
										dropCandy(thing.mX, thing.mY, 1);
								}
							}
						}
						else
						{
							hurt(dx > 0, (thing.mKind == Kind::COAL) ? "coal" : (thing.mKind == Kind::HEART_BROKEN) ? "a broken heart" : (thing.mKind == Kind::PUMPKIN) ? "a pumpkin" : "a bat");
						}
						break;

					case Kind::SPARK:
						hurt(dx > 0, "a spark");
						break;

					case Kind::SPIKER:
						// Spikes on top: only rolling into it on the ground works (or being invincible)
						if (gWorld.mUnbeatable && !gWorld.mAttacking)
							break;
						if (gWorld.mAttacking && (!gWorld.mInAir || gWorld.mBonusAttack))
						{
							thing.mActive = false;
							robotnikraid::spawnExplosion(roundToInt(thing.mX), roundToInt(thing.mY));
							playSound(SFX_HIT);
							dropCandy(thing.mX, thing.mY, 5);
							RMX_LOG_INFO("Festival: beat a spiked one");
						}
						else
						{
							hurt(dx > 0, "a spiked badnik");
						}
						break;

					default:
						break;
				}
			}

			// ----- Santa Robotnik -----

			void dropPresent(bool coal, float velocityX, float velocityY)
			{
				addThing(coal ? Kind::COAL : Kind::PRESENT, gSanta.mX + (float)gWorld.mCameraX, gSanta.mY + (float)(gWorld.mCameraY + 22), velocityX, velocityY, 12 * 60);
			}

			void updateSanta(bool paused)
			{
				robotnikraid::prepareRobotnik();
				if (gSanta.mHurt > 0)
					--gSanta.mHurt;
				if (!gSanta.mThere)
				{
					if (paused || !gWorld.mFree || --gSanta.mTimer > 0)
						return;
					gSanta = Santa();
					gSanta.mThere = true;
					gSanta.mSide = (random(2) == 0) ? 1 : -1;
					gSanta.mX = (gSanta.mSide > 0) ? (float)(gWorld.mWidth + 50) : -50.0f;
					gSanta.mY = 30.0f;
					gSanta.mTimer = 70;
					return;
				}
				if (paused)
					gSanta.mLeaving = true;
				if (gSanta.mLeaving)
				{
					gSanta.mX += (float)gSanta.mSide * 4.5f;
					gSanta.mY -= 1.2f;
					if (gSanta.mY < -60.0f || gSanta.mX < -60.0f || gSanta.mX > (float)gWorld.mWidth + 60.0f)
					{
						gSanta.mThere = false;
						gSanta.mTimer = 9 * 60;
					}
					return;
				}

				// To and fro over the act, a bit ahead of the character
				const float centerX = (float)(gWorld.mX - gWorld.mCameraX) + clamp((float)gWorld.mVelocityX * 30.0f / 256.0f, -90.0f, 90.0f);
				const float targetX = clamp(centerX + (float)gSanta.mSide * 95.0f, 36.0f, (float)gWorld.mWidth - 36.0f);
				gSanta.mX += clamp((targetX - gSanta.mX) * 0.05f, -4.0f, 4.0f);
				// Within reach of a jump. But when the character is high up on the screen, he makes room (quicker up than down)
				const float height = clamp((float)(gWorld.mY - gWorld.mCameraY) - 50.0f, 26.0f, 52.0f);
				gSanta.mY += clamp((height + std::sin((float)gAnimation * 0.05f) * 8.0f - gSanta.mY) * 0.08f, -4.0f, 2.0f);
				if (--gSanta.mTimer <= 0)
				{
					// Three presents, and then some coal for the naughty hedgehog
					const bool coal = (++gSpawned % 4) == 3;
					dropPresent(coal, coal ? clamp((getPlaceAhead(10) - gSanta.mX - (float)gWorld.mCameraX) / 50.0f, -2.6f, 2.6f) : randomFloat(-1.6f, 1.6f), -1.0f);
					playSound(SFX_THROW);
					gSanta.mTimer = randomBetween(70, 110);
					if (random(2) == 0)
						gSanta.mSide = -gSanta.mSide;
				}

				// Jumped into: there goes the whole sack
				const int dx = roundToInt(gSanta.mX) + gWorld.mCameraX - gWorld.mX;
				const int dy = roundToInt(gSanta.mY) + gWorld.mCameraY - gWorld.mY;
				if (std::abs(dx) < 34 && std::abs(dy) < 30 && gWorld.mFree && gWorld.mAttacking)
				{
					RMX_LOG_INFO("Festival: hit Santa");
					playSound(SFX_HIT);
					gSanta.mHurt = 90;
					gSanta.mLeaving = true;
					for (int k = 0; k < 5; ++k)
						dropPresent(false, (float)(k - 2) * 1.1f, randomFloat(-3.0f, -1.5f));
					// A bounce from above. From below it goes right through him, so he never stops a jump
					if (dy > 0)
					{
						const int velocityY = (int16)emu().readMemory16(0xffffb01a);
						emu().writeMemory16(0xffffb01a, (uint16)(int16)-std::max(std::abs(velocityY), 0x400));
					}
				}
			}

			// ----- What comes next -----

			void spawnGood()
			{
				const float top = (float)(gWorld.mCameraY - 20);
				switch (gHoliday)
				{
					case Holiday::NEW_YEAR:
					{
						// Lit, and then off it goes
						const int x = roundToInt(getPlaceAhead(90));
						int y = 0;
						if (findGround(x, gWorld.mY - 70, y) && robotnikraid::isReachable(gWorld.mX, gWorld.mY, x, y - 20))
							addThing(Kind::ROCKET, (float)x, (float)(y - 13), 0.0f, 0.0f, 300);
						gNextGood = randomBetween(110, 170);
						break;
					}

					case Holiday::VALENTINE:
						addThing(Kind::HEART, getPlaceAhead(150), (float)(gWorld.mCameraY + gWorld.mHeight + 10), 0.0f, randomFloat(-1.6f, -1.0f), 8 * 60);
						gNextGood = randomBetween(45, 75);
						break;

					case Holiday::EASTER:
					{
						const uint32 kind = random(10);
						addThing((kind == 0) ? Kind::EGG_GOLD : (kind <= 2) ? Kind::EGG_ROTTEN : Kind::EGG, getPlaceAhead(110), top, 0.0f, 0.5f, 9 * 60);
						gNextGood = randomBetween(50, 80);
						break;
					}

					case Holiday::BIRTHDAY:
						addThing(Kind::CHILI_DOG, getPlaceAhead(120), top, 0.0f, 0.5f, 14 * 60);
						gNextGood = randomBetween(80, 120);
						break;

					default:
						gNextGood = 600;
						break;
				}
			}

			void spawnBad()
			{
				const float top = (float)(gWorld.mCameraY - 20);
				const bool toLeft = gWorld.mLookingLeft;		// They come from where the character is going
				const float edge = toLeft ? (float)(gWorld.mCameraX - 24) : (float)(gWorld.mCameraX + gWorld.mWidth + 24);
				switch (gHoliday)
				{
					case Holiday::VALENTINE:
						addThing(Kind::HEART_BROKEN, edge, (float)(gWorld.mCameraY + randomBetween(20, gWorld.mHeight / 2)), 0.0f, 0.0f, 9 * 60);
						gNextBad = randomBetween(300, 420);
						break;

					case Holiday::BIRTHDAY:
						addThing(Kind::CAKE, getPlaceAhead(50), top, 0.0f, 1.0f, 9999);
						gNextBad = randomBetween(240, 330);
						break;

					case Holiday::HALLOWEEN:
						if (random(3) == 0)
						{
							addThing(Kind::BAT, edge, (float)(gWorld.mY - 40), toLeft ? 2.0f : -2.0f, 0.0f, 9 * 60);
						}
						else
						{
							int y = 0;
							if (findGround(roundToInt(edge), gWorld.mY - 90, y) && robotnikraid::isReachable(gWorld.mX, gWorld.mY, roundToInt(edge), y - 20))
								addThing(Kind::PUMPKIN, edge, (float)(y - 12), toLeft ? 1.5f : -1.5f, 0.0f, 11 * 60);
						}
						gNextBad = randomBetween(140, 210);
						break;

					case Holiday::NEW_YEAR:
						addThing(Kind::DUD, getPlaceAhead(60), top, 0.0f, 1.0f, 999);
						gNextBad = randomBetween(320, 460);
						break;

					default:
						gNextBad = 600;
						break;
				}
			}

			// ----- The weather, on the GPU -----

			const Recti FLAKE_RECT(248, 4, 7, 7);
			const Recti DOT_RECT(260, 4, 4, 4);
			const Recti CONFETTI_RECTS[4] = { Recti(268, 4, 4, 6), Recti(276, 4, 4, 6), Recti(284, 4, 4, 6), Recti(292, 4, 4, 6) };
			const Recti SMALL_HEART_RECT(300, 4, 7, 6);
			const Recti LEAF_RECT(312, 4, 7, 5);
			const Recti PETAL_RECT(324, 4, 5, 5);
			const Recti GLOW_RECT(248, 20, 48, 48);
			const Recti WARM_GLOW_RECT(300, 20, 48, 48);
			const Recti SKY_RECT(352, 20, 4, 48);
			const Recti GLITTER_RECT(248, 72, 13, 13);		// The biggest one of the first color. The others: 16 further right for each color, 16 further down for each size
			const int GLITTER_SIZES[3] = { 13, 9, 3 };
			const Recti HUE_GLOW_RECT(248, 124, 24, 24);	// The light of the first color, the others 26 further right each

			void addPart(const Recti& source, float x, float y, float width, float height, float alpha)
			{
				gpu::ImagePart part;
				part.mSourceX = (float)source.x;
				part.mSourceY = (float)source.y;
				part.mSourceWidth = (float)source.width;
				part.mSourceHeight = (float)source.height;
				part.mX = std::floor(x);
				part.mY = std::floor(y);
				part.mWidth = width;
				part.mHeight = height;
				part.mAlpha = std::min(alpha, 1.0f);
				part.mInWorld = true;
				gpu::addImagePart(part);
			}

			inline void addGlow(const Recti& source, float x, float y, float size, float alpha)
			{
				addPart(source, x - size * 0.5f, y - size * 0.5f, size, size, alpha);
			}

			int getSprite(const Thing& thing)
			{
				switch (thing.mKind)
				{
					case Kind::PRESENT:			return PRESENT_FIRST + (thing.mVariant & 3);
					case Kind::COAL:			return COAL;
					case Kind::ROCKET:			return BIG_ROCKET;
					case Kind::DUD:				return DUD;
					case Kind::SPARK:			return FLAME_FIRST + (thing.mAge / 3) % 3;
					case Kind::STAR:			return STAR;
					case Kind::HEART:			return HEART;
					case Kind::HEART_BROKEN:	return HEART_BROKEN;
					case Kind::EGG:				return EGG_FIRST + (thing.mVariant & 3);
					case Kind::EGG_GOLD:		return EGG_GOLD;
					case Kind::EGG_ROTTEN:		return EGG_ROTTEN;
					case Kind::CHILI_DOG:		return CHILI_DOG;
					case Kind::CAKE:			return CAKE;
					case Kind::CANDY:			return CANDY_FIRST + (thing.mVariant & 1);
					case Kind::PUMPKIN:			return PUMPKIN;
					case Kind::SPIKER:			return ((thing.mAge / 9) & 1) ? SPIKER_STEP : SPIKER;
					default:					return ((thing.mAge / 7) & 1) ? BAT_DOWN : BAT_UP;
				}
			}
		}

		// ----- The module's functions -----

		void start(Holiday holiday)
		{
			gHoliday = holiday;
			if (holiday != Holiday::NONE)
				prepareSprites();
			beginTry();
		}

		void drawPresent(int variant, int x, int y)
		{
			prepareSprites();
			RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[PRESENT_FIRST + (variant & 3)], Vec2i(x, y), 0, 0, 0x9e12, Color::WHITE);
		}

		void stop()
		{
			gHoliday = Holiday::NONE;
			for (Thing& thing : gThings)
				thing.mActive = false;
			gSanta = Santa();
		}

		bool isRunning()  { return gHoliday != Holiday::NONE; }

		void beginTry()
		{
			gFrames = 0;
			gNextGood = 10;
			gNextBad = 200;
			gSpawned = 0;
			gChiliDogs = 0;
			clear();
			gSanta.mTimer = 10;
		}

		void clear()
		{
			for (Thing& thing : gThings)
				thing.mActive = false;
			for (Glitter& glitter : gGlitter)
				glitter.mLife = 0;
			gSanta = Santa();
		}

		void update(bool paused)
		{
			if (!isRunning())
				return;
			++gFrames;
			++gAnimation;
			readWorld();
			for (Thing& thing : gThings)
			{
				if (thing.mActive)
					updateThing(thing);
			}
			updateGlitter();
			const bool wait = paused || gFrames < INTRO_FRAMES;
			if (gHoliday == Holiday::CHRISTMAS)
			{
				updateSanta(wait);
				return;
			}
			if (wait || !gWorld.mFree)
				return;
			if (--gNextGood <= 0)
				spawnGood();
			if (--gNextBad <= 0)
				spawnBad();
		}

		void draw()
		{
			if (!isRunning())
				return;
			prepareSprites();
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = emu().readMemory16(0xffffee84);
			for (const Thing& thing : gThings)
			{
				if (!thing.mActive || (thing.mKind != Kind::CAKE && thing.mLife - thing.mAge < 60 && thing.mKind != Kind::SPARK && (thing.mAge & 4) != 0))
					continue;		// Blinking before it goes
				const Vec2i position(roundToInt(thing.mX) - cameraX, roundToInt(thing.mY) - cameraY);
				if (position.x < -40 || position.x > gWorld.mWidth + 40 || position.y < -40 || position.y > gWorld.mHeight + 40)
					continue;
				Vec2i shift;
				if (thing.mKind == Kind::ROCKET && thing.mAge < LAUNCH_AGE && thing.mAge > LAUNCH_AGE / 2)
					shift.x = (thing.mAge & 2) ? 1 : 0;		// About to go
				Color tint = Color::WHITE;
				if (thing.mKind == Kind::CAKE && thing.mOnGround && ((thing.mAge / ((thing.mAge < 60) ? 15 : 7)) & 1) != 0)
					tint = Color(1.0f, 0.45f, 0.4f);
				if (thing.mKind == Kind::DUD && thing.mOnGround && ((thing.mAge / ((thing.mAge < DUD_FUSE / 2) ? 15 : 6)) & 1) != 0)
				{
					tint = Color(1.0f, 0.5f, 0.45f);
					if (thing.mAge > DUD_FUSE - 30)
						shift.x = (thing.mAge & 2) ? 1 : -1;
				}
				if (thing.mKind == Kind::ROCKET && thing.mAge >= LAUNCH_AGE)
				{
					const SpriteId flame = (SpriteId)(FLAME_FIRST + (thing.mAge / 2) % 3);
					spriteManager.drawCustomSprite(gKeys[flame], position + Vec2i(0, 13 + gSizes[flame].height / 2), 0, 0, 0x9e0f);
				}
				spriteManager.drawCustomSprite(gKeys[getSprite(thing)], position + shift, 0, 0, 0x9e10, tint, thing.mAngle);
				if (thing.mKind == Kind::CHILI_DOG && !thing.mOnGround)
					spriteManager.drawCustomSprite(gKeys[BALLOON], position + Vec2i(0, -16), 0, 0, 0x9e0f);
			}
			if (gHoliday == Holiday::CHRISTMAS && gSanta.mThere)
			{
				const bool facingRight = gSanta.mLeaving ? (gSanta.mSide > 0) : (gSanta.mX < (float)(gWorld.mX - gWorld.mCameraX));
				const int x = roundToInt(gSanta.mX);
				const int y = roundToInt(gSanta.mY);
				const bool hurt = (gSanta.mHurt > 0);
				robotnikraid::drawRobotnik(hurt ? 2 : ((gAnimation / 8) & 1), x, y, facingRight);
				// Down to his eyes. He leans forward, but not when he got hit: then he faces the screen, with his head further back
				const int forward = hurt ? -2 : 4;
				spriteManager.drawCustomSprite(gKeys[SANTA_HAT], Vec2i(x + (facingRight ? forward : -forward), y - 39), 0, facingRight ? 0x01 : 0x00, 0x9e13);
			}
		}

		void paintIcon(uint32* pixels, int width, int height, chaos::Modifier modifier)
		{
			const auto paint = [&](SpriteId id, int px, int py)
			{
				const SpriteArt& art = SPRITES[id];
				for (int y = 0; nullptr != art.mRows[y]; ++y)
				{
					for (int x = 0; art.mRows[y][x] != 0; ++x)
					{
						if (art.mRows[y][x] == '.' || px + x < 0 || py + y < 0 || px + x >= width || py + y >= height)
							continue;
						const uint32 rgb = getColor(art.mRows[y][x], art);
						pixels[px + x + (py + y) * width] = 0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16);
					}
				}
			};
			const auto fill = [&](int r, int g, int b, bool dots)
			{
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const bool dot = dots && ((x * 7 + y * 13) % 41) == 0;
						const int light = y * 2;
						pixels[x + y * width] = dot ? 0xffffffff : (0xff000000 | ((uint32)std::min(b + light, 255) << 16) | ((uint32)std::min(g + light, 255) << 8) | (uint32)std::min(r + light, 255));
					}
				}
			};
			switch (modifier)
			{
				case chaos::Modifier::SANTA:
					fill(28, 50, 110, true);
					paint(PRESENT_FIRST, 1, 7);
					paint(SANTA_HAT, 12, 1);
					paint((SpriteId)(PRESENT_FIRST + 2), 16, 14);
					break;

				case chaos::Modifier::FIREWORKS:
					fill(12, 10, 44, false);
					paint(BIG_ROCKET, 7, -1);
					paint(SPARK_FIRST, 1, 2);
					paint((SpriteId)(SPARK_FIRST + 1), 23, 1);
					paint((SpriteId)(SPARK_FIRST + 2), 2, 14);
					paint(SPARK_LAST, 24, 13);
					break;

				case chaos::Modifier::HEARTS:
					fill(90, 20, 60, false);
					paint(HEART_BROKEN, 16, 9);
					paint(HEART, 2, 2);
					break;

				case chaos::Modifier::EGG_HUNT:
					fill(60, 130, 60, false);
					paint((SpriteId)(EGG_FIRST + 1), 0, 5);
					paint(EGG_LAST, 20, 5);
					paint(EGG_FIRST, 10, 7);
					break;

				case chaos::Modifier::BIRTHDAY:
					fill(40, 100, 170, false);
					paint(CAKE, 14, 1);
					paint(CHILI_DOG, 0, 12);
					break;

				case chaos::Modifier::TRICK_OR_TREAT:
					fill(44, 14, 60, false);
					paint(BAT_UP, 12, 0);
					paint(PUMPKIN, 3, 6);
					break;

				default:
					break;
			}
		}

		void paintPixels(uint32* pixels, int width, int height)
		{
			if (width < gpu::IMAGE_WIDTH || height < gpu::IMAGE_HEIGHT)
				return;
			const auto toPixel = [](float r, float g, float b, float a)
			{
				// The colors are multiplied with the alpha
				return ((uint32)roundToInt(saturate(a) * 255.0f) << 24) | ((uint32)roundToInt(saturate(b * a) * 255.0f) << 16) | ((uint32)roundToInt(saturate(g * a) * 255.0f) << 8) | (uint32)roundToInt(saturate(r * a) * 255.0f);
			};
			const auto stamp = [&](const Recti& rect, const char* const* rows, uint32 light, uint32 dark)
			{
				for (int y = 0; y < rect.height; ++y)
				{
					for (int x = 0; x < rect.width; ++x)
					{
						const char letter = rows[y][x];
						if (letter == '.')
							continue;
						const uint32 rgb = (letter == '#') ? light : dark;
						pixels[rect.x + x + (rect.y + y) * width] = 0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16);
					}
				}
			};
			static const char* const FLAKE[7] = { "...#...", ".#.#.#.", "..###..", "#######", "..###..", ".#.#.#.", "...#..." };
			static const char* const DOT[4] = { ".##.", "####", "####", ".##." };
			static const char* const PAPER[6] = { "####", "####", "###-", "##--", "#---", "----" };
			static const char* const SMALL_HEART[6] = { ".##.##.", "#######", "######-", ".####-.", "..##-..", "...-..." };
			static const char* const LEAF[5] = { "...##..", ".#####.", "######-", "-####-.", "..--..." };
			static const char* const PETAL[5] = { ".###.", "#####", "####-", "###--", ".--.." };
			stamp(FLAKE_RECT, FLAKE, 0xffffff, 0xffffff);
			stamp(DOT_RECT, DOT, 0xf0f8ff, 0xf0f8ff);
			static const uint32 PAPER_COLORS[4][2] = { { 0xff5868, 0xb82848 }, { 0xffd848, 0xc89018 }, { 0x58d8ff, 0x2888d0 }, { 0x78e868, 0x389838 } };
			for (int k = 0; k < 4; ++k)
				stamp(CONFETTI_RECTS[k], PAPER, PAPER_COLORS[k][0], PAPER_COLORS[k][1]);
			stamp(SMALL_HEART_RECT, SMALL_HEART, 0xff80b0, 0xd04080);
			stamp(LEAF_RECT, LEAF, 0xf08828, 0xa84010);
			stamp(PETAL_RECT, PETAL, 0xffc0dc, 0xe888b0);

			static const char* const GLITTER[3][14] =
			{
				{ "......a......", "......B......", "......B......", "......A......", "......A......", ".....AWA.....", "aBBAAWWWAABBa", ".....AWA.....", "......A......", "......A......", "......B......", "......B......", "......a......", nullptr },
				{ "....a....", "....B....", "....A....", "...BWB...", "aBAWWWABa", "...BWB...", "....A....", "....B....", "....a....", nullptr },
				{ ".B.", "BWB", ".B.", nullptr },
			};
			static const uint32 GLITTER_HUES[NUM_HUES][3] = { { 0xff7058, 0xf02020, 0x900818 }, { 0xffe860, 0xf8a800, 0xa85000 }, { 0x70e0ff, 0x1890f8, 0x1840b0 }, { 0x98ff78, 0x28c828, 0x107030 }, { 0xff90f8, 0xe038d0, 0x781888 } };
			for (int hue = 0; hue < NUM_HUES; ++hue)
			{
				for (int size = 0; size < 3; ++size)
				{
					for (int y = 0; nullptr != GLITTER[size][y]; ++y)
					{
						for (int x = 0; GLITTER[size][y][x] != 0; ++x)
						{
							const char letter = GLITTER[size][y][x];
							if (letter == '.')
								continue;
							const uint32 rgb = (letter == 'W') ? 0xffffff : GLITTER_HUES[hue][(letter == 'A') ? 0 : (letter == 'B') ? 1 : 2];
							pixels[GLITTER_RECT.x + hue * 16 + x + (GLITTER_RECT.y + size * 16 + y) * width] = 0xff000000 | ((rgb & 0xff) << 16) | (rgb & 0xff00) | (rgb >> 16);
						}
					}
				}
			}

			// Light: with an alpha of 0, it only adds to what's there
			for (int y = 0; y < 48; ++y)
			{
				for (int x = 0; x < 48; ++x)
				{
					const float dx = ((float)x - 23.5f) / 24.0f;
					const float dy = ((float)y - 23.5f) / 24.0f;
					const float glow = saturate(1.0f - std::sqrt(dx * dx + dy * dy));
					pixels[GLOW_RECT.x + x + (GLOW_RECT.y + y) * width] = toPixel(glow * glow * 0.8f, glow * glow * 0.8f, glow * glow * 0.75f, 1.0f) & 0xffffff;
					pixels[WARM_GLOW_RECT.x + x + (WARM_GLOW_RECT.y + y) * width] = toPixel(glow * glow, glow * glow * 0.55f, glow * glow * 0.12f, 1.0f) & 0xffffff;
				}
			}
			for (int hue = 0; hue < NUM_HUES; ++hue)
			{
				const uint32 rgb = GLITTER_HUES[hue][1];
				for (int y = 0; y < HUE_GLOW_RECT.height; ++y)
				{
					for (int x = 0; x < HUE_GLOW_RECT.width; ++x)
					{
						const float dx = ((float)x - 11.5f) / 12.0f;
						const float dy = ((float)y - 11.5f) / 12.0f;
						const float glow = saturate(1.0f - std::sqrt(dx * dx + dy * dy));
						pixels[HUE_GLOW_RECT.x + hue * 26 + x + (HUE_GLOW_RECT.y + y) * width] =
							toPixel(glow * (float)((rgb >> 16) & 0xff) / 255.0f, glow * (float)((rgb >> 8) & 0xff) / 255.0f, glow * (float)(rgb & 0xff) / 255.0f, 1.0f) & 0xffffff;
					}
				}
			}
			// The cold winter air: a bit of blue and white from above
			for (int y = 0; y < SKY_RECT.height; ++y)
			{
				const float strength = 0.34f * (1.0f - (float)y / (float)SKY_RECT.height);
				for (int x = 0; x < SKY_RECT.width; ++x)
					pixels[SKY_RECT.x + x + (SKY_RECT.y + y) * width] = toPixel(0.78f, 0.88f, 1.0f, strength);
			}
		}

		void render(int width, int height, int pictureTop, int frames)
		{
			if (!isRunning())
				return;
			const float fadeIn = saturate((float)frames / 60.0f);
			const float cameraX = (float)gWorld.mCameraX;
			const float cameraY = (float)gWorld.mCameraY;

			// The lights of some things
			for (const Thing& thing : gThings)
			{
				if (!thing.mActive)
					continue;
				const float x = thing.mX - cameraX;
				const float y = thing.mY - cameraY + (float)pictureTop;
				if (thing.mKind == Kind::PUMPKIN || thing.mKind == Kind::BAT || thing.mKind == Kind::CANDY)
					addGlow(WARM_GLOW_RECT, x, y, (thing.mKind == Kind::PUMPKIN) ? 72.0f : 40.0f, 0.75f + 0.2f * std::sin((float)thing.mAge * 0.2f));		// Seen in the dark, too
				else if (thing.mKind == Kind::COAL)
					addGlow(WARM_GLOW_RECT, x, y, 34.0f, 0.55f);
				else if (thing.mKind == Kind::ROCKET)
					addGlow(WARM_GLOW_RECT, x, y + 12.0f, (thing.mAge < LAUNCH_AGE) ? (14.0f + (float)(thing.mAge % 6)) : 44.0f, 1.0f);
				else if (thing.mKind == Kind::DUD)
					addGlow(WARM_GLOW_RECT, x, y - 13.0f, 16.0f + (float)(thing.mAge % 6), 1.0f);
				else if (thing.mKind == Kind::SPARK)
					addGlow(WARM_GLOW_RECT, x, y, 24.0f, 0.9f);
				else if (thing.mKind == Kind::EGG_GOLD)
					addGlow(GLOW_RECT, x, y, 40.0f, 0.6f);
			}

			for (const Glitter& glitter : gGlitter)
			{
				if (glitter.mLife == 0)
					continue;
				const float x = glitter.mX - cameraX;
				const float y = glitter.mY - cameraY + (float)pictureTop;
				if (x < -8.0f || x > (float)(width + 8) || y < (float)pictureTop || y > (float)(height - pictureTop))
					continue;
				// It twinkles while it goes out
				const int left = glitter.mLife - glitter.mAge;
				int size = glitter.mSize;
				if (left < 24)
					size = std::min(size + 1 + (((glitter.mAge / 3) & 1) ? 1 : 0), 2);
				else if (((glitter.mAge + glitter.mHue) / 4) % 3 == 2)
					size = std::min(size + 1, 2);
				const int pixels = GLITTER_SIZES[size];
				addPart(Recti(GLITTER_RECT.x + glitter.mHue * 16, GLITTER_RECT.y + size * 16, pixels, pixels), x - (float)(pixels / 2), y - (float)(pixels / 2), (float)pixels, (float)pixels, saturate((float)left / 14.0f));
				if (size == 0 || left >= 24)
					addGlow(Recti(HUE_GLOW_RECT.x + glitter.mHue * 26, HUE_GLOW_RECT.y, HUE_GLOW_RECT.width, HUE_GLOW_RECT.height), x, y, (glitter.mSize == 0) ? 30.0f : 22.0f, 0.85f);
				if (glitter.mAge < 5 && glitter.mSize == 0)
					addGlow(GLOW_RECT, x, y, 46.0f, 0.5f);		// The flash at the start
			}

			if (gHoliday == Holiday::CHRISTMAS)
				addPart(SKY_RECT, 0.0f, (float)pictureTop, (float)width, (float)height * 0.8f, fadeIn);

			// What's in the air: every piece falls at its own speed and sways; the camera's movement carries them along
			const int count = (gHoliday == Holiday::CHRISTMAS) ? 40 : (gHoliday == Holiday::HALLOWEEN) ? 14 : 22;
			for (int k = 0; k < count; ++k)
			{
				const float depth = 0.45f + (float)((k * 7) % 5) * 0.15f;		// Further away: slower
				const float rangeX = (float)(width + 24);
				const float rangeY = (float)(height - 2 * pictureTop - 7);		// Not over the black bars
				float speed = (gHoliday == Holiday::CHRISTMAS) ? 1.1f : 0.8f;
				if (gHoliday == Holiday::VALENTINE)
					speed = -0.7f;		// Hearts rise
				float x = std::fmod((float)(k * 137) - cameraX * depth + std::sin((float)gAnimation * 0.025f + (float)(k * 2)) * 14.0f, rangeX);
				float y = std::fmod((float)(k * 83) - cameraY * depth + (float)gAnimation * speed * depth, rangeY);
				if (x < 0.0f)
					x += rangeX;
				if (y < 0.0f)
					y += rangeY;
				x -= 12.0f;
				const float strength = fadeIn * saturate(std::min(y, rangeY - y) / 10.0f);
				y += (float)pictureTop;
				switch (gHoliday)
				{
					case Holiday::CHRISTMAS:
						if ((k % 5) == 4)
							addPart(FLAKE_RECT, x, y, 7.0f, 7.0f, strength);
						else
							addPart(DOT_RECT, x, y, 1.0f + std::floor(depth * 3.0f), 1.0f + std::floor(depth * 3.0f), strength * (0.5f + depth * 0.5f));
						break;

					case Holiday::NEW_YEAR:
					case Holiday::BIRTHDAY:
						addPart(CONFETTI_RECTS[k & 3], x, y, 1.0f + std::floor(3.0f * std::fabs(std::sin((float)gAnimation * 0.07f + (float)k))), 6.0f, strength);		// Turning
						break;

					case Holiday::VALENTINE:
						addPart(SMALL_HEART_RECT, x, y, 7.0f, 6.0f, strength * 0.8f);
						break;

					case Holiday::EASTER:
						addPart(PETAL_RECT, x, y, 5.0f, 5.0f, strength);
						break;

					case Holiday::HALLOWEEN:
						addPart(LEAF_RECT, x, y, 7.0f, 5.0f, strength);
						break;

					default:
						break;
				}
			}
		}
	}
}

#endif
