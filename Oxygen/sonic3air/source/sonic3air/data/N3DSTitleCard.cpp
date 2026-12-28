/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: another name on a zone's title card (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSTitleCard.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace titlecard
	{
		namespace
		{
			std::string gName;
			uint8 gZone = 0;
			uint64 gNameKey = 0;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// The name with the letters of the zones' own title cards
			bool drawLetters(const std::string& name, Bitmap& bitmap)
			{
				using namespace romsprites;
				struct Letter
				{
					char mCharacter;
					uint8 mZone;		// Whose name it is in
					int16 mX;
					uint8 mWidth;
				};
				static const Letter LETTERS[] =
				{
					{ 'A', 0, -32, 16 }, { 'B', 4, 16, 16 }, { 'C', 5, 48, 16 }, { 'D', 0, 112, 16 }, { 'E', 0, 16, 16 }, { 'F', 4, -72, 16 }, { 'G', 0, 0, 16 }, { 'H', 1, -16, 16 },
					{ 'I', 0, 48, 8 }, { 'K', 10, -56, 16 }, { 'L', 0, 32, 8 }, { 'M', 2, -72, 24 }, { 'N', 0, -16, 16 }, { 'O', 1, 48, 24 }, { 'P', 5, 112, 16 }, { 'R', 1, 32, 16 },
					{ 'S', 0, 56, 16 }, { 'T', 3, 112, 16 }, { 'U', 6, -8, 16 }, { 'V', 3, 8, 16 }, { 'W', 2, -72, 24 }, { 'Y', 1, 0, 16 }, { 'Z', 0xff, -36, 16 }
				};
				const int HEIGHT = 24;
				const int BOX_TOP = 8;		// The dark box behind the letters doesn't go all the way up
				Bitmap names[12];
				Vec2i origins[12];
				const auto getSource = [&](uint8 zone) -> int
				{
					const int index = (zone == 0xff) ? 11 : zone;
					if (names[index].empty())
					{
						// "ZONE" is one of them, too
						const uint32 art = emu().readMemory32(0x02da16 + ((zone == 0xff) ? 0 : zone) * 4);
						RomSprite sprite { { { ArtLoad::Type::KOSINSKI_MODULED, 0x0d6f28, 0xa000 }, { ArtLoad::Type::KOSINSKI_MODULED, art, 0xa9a0 } }, 0x0a8a3c, { { 0x02ee10, 0x0000, (uint8)((zone == 0xff) ? 3 : (4 + zone)), 0, 0, 0 } } };
						if (!romsprites::draw(sprite, false, names[index], &origins[index]))
							return -1;
					}
					return index;
				};
				int width = 0;
				std::vector<std::pair<const Letter*, int>> places;
				for (const char character : name)
				{
					const Letter* found = nullptr;
					for (const Letter& letter : LETTERS)
						found = (letter.mCharacter == character) ? &letter : found;
					if (nullptr != found)
						places.emplace_back(found, width);
					width += (nullptr != found) ? found->mWidth : 8;
				}
				if (places.empty())
					return false;
				bitmap.create(width, HEIGHT, 0);
				for (const auto& [letter, left] : places)
				{
					const int index = getSource(letter->mZone);
					if (index < 0)
						return false;
					const Bitmap& source = names[index];
					const int sourceX = origins[index].x + letter->mX;
					const int sourceY = origins[index].y;
					for (int y = 0; y < HEIGHT; ++y)
					{
						for (int x = 0; x < letter->mWidth; ++x)
						{
							const int fromY = sourceY + ((letter->mCharacter == 'W') ? (HEIGHT - 1 - y) : y);		// A "W" is an "M" upside down
							if (sourceX + x < 0 || sourceX + x >= source.getWidth() || fromY < 0 || fromY >= source.getHeight())
								continue;
							uint32 color = source.getPixel(sourceX + x, fromY);
							if (letter->mCharacter == 'W' && (color & 0xff) < 0x60)			// Its box stays where it is
								color = (y >= BOX_TOP) ? source.getPixel(sourceX, sourceY + BOX_TOP) : 0;
							bitmap.setPixel(left + x, y, color);
						}
					}
				}
				return true;
			}

			void prepare()
			{
				gNameKey = 0;
				Bitmap bitmap;
				if (!drawLetters(gName, bitmap))
					return;
				const int width = bitmap.getWidth();
				gNameKey = rmx::getMurmur2_64(String("n3ds_titlecard_name"));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gNameKey);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap().swap(bitmap);
				sprite.mOffset = Vec2i(128 - width, 0);		// It ends where the zones' names do
				++item.mChangeCounter;
			}

			void drawIt()
			{
				if (gNameKey == 0)
					return;
				for (uint32 address = 0xffffb0de; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emu().readMemory32(address + 0x0c) != 0x02ee10 || emu().readMemory32(address) != 0x02d95c)		// mapping_offset; TitleCard.TextElement.Update
						continue;
					const uint8 frame = emu().readMemory8(address + 0x22);
					if (frame == 4 + gZone)
						emu().writeMemory8(address + 0x22, 0);		// An empty one
					else if (frame == 0)
						RenderParts::instance().getSpriteManager().drawCustomSprite(gNameKey, Vec2i((int16)emu().readMemory16(address + 0x10) - 128, (int16)emu().readMemory16(address + 0x14) - 128), 0, 0xc0, 0xf000, Color::WHITE);	// In front of everything, and without the tint of the fading
				}
			}
		}

		bool drawWord(const std::string& word, Bitmap& outBitmap)
		{
			return drawLetters(word, outBitmap);
		}

		void setName(const std::string& name, uint8 zone)
		{
			gName = name;
			gZone = zone;
			prepare();
		}

		void clear()	{ gNameKey = 0; }
		void draw()		{ drawIt(); }
	}
}

#endif
