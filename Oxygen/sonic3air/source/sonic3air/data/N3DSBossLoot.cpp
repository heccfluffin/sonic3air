/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the bosses had with them, drawn from the player's ROM. Somebody has taken it from them
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBossLoot.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"


namespace n3ds
{
	namespace bossloot
	{
		namespace
		{
			using romsprites::ArtLoad;
			using romsprites::RomSprite;
			using Type = ArtLoad::Type;

			struct Source
			{
				ArtLoad mLoads[2];
				uint32 mPalette;				// Of the boss
				uint32 mZonePalette;			// The line after that one, if it's needed
				uint32 mMapping;
				uint16 mAttributes;
				uint8 mFirst;					// What it's used for, in a row
				uint8 mNumber;
				uint8 mFrames[6];
			};
			const Source SOURCES[] =
			{
				{ { { Type::KOSINSKI_MODULED, 0x365260, 0x3000 } }, 0x069e80, 0, 0x361fd6, 0xa180, FIRE0, 6, { 21, 22, 23, 15, 16, 17 } },
				{ { { Type::KOSINSKI_MODULED, 0x365260, 0x3000 } }, 0x069e80, 0, 0x361fd6, 0xa180, CANNON, 1, { 1 } },
				{ { { Type::KOSINSKI_MODULED, 0x181d44, 0x71e0 } }, 0x07fd08, 0, 0x187888, 0x238f, BURST0, 6, { 6, 7, 8, 9, 10, 11 } },
				{ { { Type::KOSINSKI_MODULED, 0x391394, 0x6d60 } }, 0x06bf0a, 0x0a8dfc, 0x22ee10, 0x436b, WATER, 1, { 1 } },
				{ { { Type::NEMESIS, 0x36929e, 0x6400 } }, 0x06bf0a, 0, 0x3634d4, 0xa320, SPLASH0, 2, { 21, 22 } },
				{ { { Type::KOSINSKI_MODULED, 0x36b340, 0x67e0 } }, 0x06d97c, 0, 0x362608, 0x233f, DRILL0, 3, { 15, 16, 17 } },
				{ { { Type::KOSINSKI_MODULED, 0x36d572, 0x8bc0 } }, 0x06d97c, 0x0a8f5c, 0x3637d6, 0xc45e, ROCK, 1, { 0 } },
				{ { { Type::NEMESIS, 0x394ab6, 0x6a20 } }, 0x0a8fbc, 0x0a8fdc, 0x2322ce, 0x4364, BUMPER0, 2, { 0, 1 } },
				{ { { Type::NEMESIS, 0x36ea04, 0x8600 } }, 0x06ee48, 0, 0x3609aa, 0x2430, BOLT0, 3, { 6, 7, 4 } },
				{ { { Type::KOSINSKI_MODULED, 0x1652b4, 0xa5c0 } }, 0x06fac0, 0, 0x06faf8, 0xa52e, SPIKE_BALL, 1, { 7 } },
				{ { { Type::NEMESIS, 0x39382e, 0x6be0 } }, 0x0a8f5c, 0x0a8f7c, 0x233572, 0x235f, BIG_SPIKE_BALL, 1, { 3 } },
				{ { { Type::NEMESIS, 0x0dc2e0, 0x8000 } }, 0x070f94, 0, 0x070fb4, 0xa400, LINK, 2, { 2, 1 } },
				{ { { Type::KOSINSKI_MODULED, 0x18322a, 0x5b60 } }, 0x07effc, 0x0a997c, 0x0832e2, 0x42db, MISSILE, 4, { 10, 38, 39, 41 } },
				{ { { Type::KOSINSKI_MODULED, 0x1607d8, 0x93a0 } }, 0x07effc, 0, 0x067116, 0x049d, CLAW, 2, { 2, 7 } },
				{ { { Type::KOSINSKI_MODULED, 0x1680ca, 0x75a0 } }, 0x075f28, 0, 0x186168, 0xa3ad, AXE, 1, { 0 } },
				{ { { Type::KOSINSKI_MODULED, 0x16908c, 0x93e0 } }, 0x075f28, 0x0a945c, 0x186b18, 0x449f, LOG, 1, { 0 } },
				{ { { Type::KOSINSKI_MODULED, 0x16a104, 0x7d80 } }, 0x0769d4, 0, 0x185f1c, 0x23ec, DISH, 1, { 5 } },
				{ { { Type::KOSINSKI_MODULED, 0x376542, 0x84a0 } }, 0x0741fe, 0, 0x360896, 0x2425, BLACK_BALL, 1, { 5 } },
				{ { { Type::NEMESIS, 0x150dac, 0x7420 } }, 0x0a967c, 0x0a969c, 0x042cb2, 0x03a1, FIREBALL, 1, { 0 } },
				{ { { Type::KOSINSKI_MODULED, 0x17edb4, 0x8d00 } }, 0x07d850, 0, 0x186e7c, 0x2468, RED_BALL0, 2, { 0, 1 } },
				{ { { Type::KOSINSKI_MODULED, 0x1805a0, 0x8000 } }, 0x07effc, 0, 0x184fba, 0xa400, EYE, 2, { 2, 21 } },
				{ { { Type::NEMESIS, 0x372f1e, 0x54c0 } }, 0x0723b0, 0, 0x362cb4, 0xa2a6, SNOW, 1, { 7 } },
				{ { { Type::NEMESIS, 0x371b0e, 0x76c0 } }, 0x0a915c, 0x0a917c, 0x363c44, 0xc3b6, CRYSTAL, 2, { 2, 18 } },
				{ { { Type::NEMESIS, 0x14dbc0, 0x5ca0 } }, 0x0a909c, 0x0a90bc, 0x03c78e, 0xa32b, BOMB, 2, { 2, 3 } },
				{ { { Type::KOSINSKI_MODULED, 0x1715f2, 0x7980 } }, 0x07a1ee, 0, 0x187382, 0x23cc, SPINY_BALL, 1, { 4 } },
				{ { { Type::CHARACTER_FRAME, 0x019ce6, 15, 0x18c704 } }, 0, 0, 0x019ac6, 0x0000, SHIELD_FIRE0, 1, { 15 } },
				{ { { Type::CHARACTER_FRAME, 0x019ce6, 17, 0x18c704 } }, 0, 0, 0x019ac6, 0x0000, SHIELD_FIRE1, 1, { 17 } },
				{ { { Type::CHARACTER_FRAME, 0x019ce6, 19, 0x18c704 } }, 0, 0, 0x019ac6, 0x0000, SHIELD_FIRE2, 1, { 19 } },
				{ { { Type::CHARACTER_FRAME, 0x019ce6, 21, 0x18c704 } }, 0, 0, 0x019ac6, 0x0000, SHIELD_FIRE3, 1, { 21 } },
				{ { { Type::CHARACTER_FRAME, 0x019efa, 9, 0x18e8a4 } }, 0, 0, 0x019dc8, 0x0000, SHIELD_BOLT0, 1, { 9 } },
				{ { { Type::CHARACTER_FRAME, 0x019efa, 10, 0x18e8a4 } }, 0, 0, 0x019dc8, 0x0000, SHIELD_BOLT1, 1, { 10 } },
				{ { { Type::CHARACTER_FRAME, 0x019efa, 11, 0x18e8a4 } }, 0, 0, 0x019dc8, 0x0000, SHIELD_BOLT2, 1, { 11 } },
				{ { { Type::CHARACTER_FRAME, 0x01a076, 9, 0x18f984 } }, 0, 0, 0x019f82, 0x0000, SHIELD_BUBBLE0, 1, { 9 } },
				{ { { Type::CHARACTER_FRAME, 0x01a076, 10, 0x18f984 } }, 0, 0, 0x019f82, 0x0000, SHIELD_BUBBLE1, 1, { 10 } },
				{ { { Type::CHARACTER_FRAME, 0x01a076, 12, 0x18f984 } }, 0, 0, 0x019f82, 0x0000, SHIELD_BUBBLE2, 1, { 12 } }
			};

			struct Picture
			{
				uint64 mKey = 0;
				Vec2i mSize;
			};
			Picture gPictures[END - FIRST];

			void prepare(const Source& source)
			{
				RomSprite sprite;
				sprite.mLoads[0] = source.mLoads[0];
				sprite.mLoads[1] = source.mLoads[1];
				sprite.mPaletteLine1 = source.mPalette;
				sprite.mPaletteLine2 = source.mZonePalette;
				sprite.mParts[0].mMapping = source.mMapping;
				sprite.mParts[0].mAttributes = source.mAttributes;
				sprite.mParts[0].mPriority = 0x100;
				romsprites::drawFrames(sprite, source.mFrames, source.mNumber, [&](int k, Bitmap& bitmap, const Vec2i& origin)
				{
					const int loot = source.mFirst + k;
					Recti rect(0, 0, bitmap.getWidth(), bitmap.getHeight());
					if (loot == AXE)
					{
						// Only that, not who's holding it
						rect = Recti(origin.x - 54, origin.y + 17, 80, 47);
						rect.x = std::max(rect.x, 0);
						rect.y = std::max(rect.y, 0);
						rect.width = std::min(rect.width, bitmap.getWidth() - rect.x);
						rect.height = std::min(rect.height, bitmap.getHeight() - rect.y);
						for (int y = 0; y < std::min(origin.y + 28, bitmap.getHeight()); ++y)
						{
							for (int x = std::max(origin.x - 31, 0); x < bitmap.getWidth(); ++x)
								bitmap.setPixel(x, y, 0);
						}
						// And not with its hands still on it, either: behind the blade there's only the handle, as it looks between them
						const int clean = origin.x - 10;
						for (int x = std::max(origin.x - 29, 0); x < std::min(origin.x + 20, bitmap.getWidth()); ++x)
						{
							for (int y = std::max(origin.y + 17, 0); y < bitmap.getHeight(); ++y)
							{
								const uint32 color = bitmap.getPixel(x, y);
								const int red = (int)(color & 0xff);
								const int blue = (int)((color >> 16) & 0xff);
								const bool isBlade = (x < origin.x - 23) && (red > blue + 24 || y < origin.y + 20 || y > origin.y + 37);
								const bool isHandle = (y >= origin.y + 27 && y <= origin.y + 32);
								if (isHandle && x != clean)
									bitmap.setPixel(x, y, (x < origin.x - 23 && isBlade) ? color : bitmap.getPixel(clean, y));
								else if (!isBlade && x != clean)
									bitmap.setPixel(x, y, 0);
							}
						}
					}
					const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_bossloot_%d", loot));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
					ComponentSprite& target = *static_cast<ComponentSprite*>(item.mSprite);
					Bitmap& pixels = target.accessBitmap();
					pixels.create(rect.width, rect.height, 0);
					for (int y = 0; y < rect.height; ++y)
					{
						for (int x = 0; x < rect.width; ++x)
							pixels.setPixel(x, y, bitmap.getPixel(rect.x + x, rect.y + y));
					}
					target.mOffset = Vec2i(-rect.width / 2, -rect.height / 2);
					++item.mChangeCounter;
					gPictures[loot - FIRST].mKey = key;
					gPictures[loot - FIRST].mSize = Vec2i(rect.width, rect.height);
				});
			}
		}


		uint64 getPicture(uint8 loot)
		{
			if (loot < FIRST || loot >= END)
				return 0;
			Picture& picture = gPictures[loot - FIRST];
			if (picture.mKey == 0 || !SpriteCollection::instance().hasSprite(picture.mKey))
			{
				static uint64 failed = 0;
				const uint64 bit = 1ull << (loot - FIRST);
				if ((failed & bit) != 0)
					return 0;
				for (const Source& source : SOURCES)
				{
					if (loot >= source.mFirst && loot < source.mFirst + source.mNumber)
						prepare(source);
				}
				if (picture.mKey == 0)
				{
					failed |= bit;
					RMX_LOG_INFO("Boss loot: nothing to draw number " << (int)(loot - FIRST) << " with");
				}
			}
			return picture.mKey;
		}

		Vec2i getSize(uint8 loot)
		{
			getPicture(loot);
			return (loot >= FIRST && loot < END) ? gPictures[loot - FIRST].mSize : Vec2i();
		}
	}
}

#endif
