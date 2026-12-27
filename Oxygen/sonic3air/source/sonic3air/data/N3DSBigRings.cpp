/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: rings that are worth ten (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBigRings.h"

#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace bigrings
	{
		namespace
		{
			// The game's objects, except for the characters
			const uint32 FIRST_OBJECT = 0xffffb094;
			const uint32 END_OF_OBJECTS = 0xffffcfcc;
			const uint32 OBJECT_SIZE = 0x4a;
			const uint32 STATE = 0x05;
			const uint32 MARK = 0x3c;				// Nothing else of a ring is there. It's in the game's memory so that save states have it as well
			const uint16 WORTH_TEN = 0xa10a;

			const uint32 SPILLED = 0x01a64a;
			const uint32 SPILLED_UPSIDE_DOWN = 0x01a662;
			const uint32 ATTRACTED = 0x01a88c;		// By a lightning shield
			const uint32 ATTRACTED_AND_TAKEN = 0x01a920;

			const int FEWEST = 10;					// With less than that, it's as always
			const int MOST_BIG = 10;
			int gRingsBefore = 0;					// The hit
			int gRingsBeforeAge = 100;
			const float SCALE = 1.625f;

			uint64 gRingKeys[8] = { 0 };
			uint64 gLabelKey = 0;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void prepare()
			{
				if (gLabelKey != 0)
					return;
				for (int k = 0; k < 8; ++k)
					gRingKeys[k] = rmx::getMurmur2_64(String(0, "ring_0%d", k));

				static const char* const LABEL[] =
				{
					" ### #### ",
					"#oo##oooo#",
					" #o##o##o#",
					" #o##o##o#",
					" #o##o##o#",
					"#ooo#oooo#",
					" ### #### ",
				};
				const int width = 10, height = 7;
				gLabelKey = rmx::getMurmur2_64(String("n3ds_bigrings_label"));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gLabelKey);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				bitmap.create(width, height, 0);
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						if (LABEL[y][x] != ' ')
							bitmap.getData()[x + y * width] = (LABEL[y][x] == 'o') ? 0xffffffff : 0xff00246c;
					}
				}
				sprite.mOffset = Vec2i(-5, -5);
				++item.mChangeCounter;
			}

			// The small ring that's already on its way to the screen gets replaced
			void drawOver(int x, int y)
			{
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				renderitems::CustomSpriteInfoBase* ring = nullptr;
				for (RenderItem* item : spriteManager.getAddedItems())
				{
					if (item->getType() != RenderItem::Type::PALETTE_SPRITE && item->getType() != RenderItem::Type::COMPONENT_SPRITE)
						continue;
					renderitems::CustomSpriteInfoBase& sprite = static_cast<renderitems::CustomSpriteInfoBase&>(*item);
					if (std::abs(sprite.mPosition.x - x) > 3 || std::abs(sprite.mPosition.y - y) > 3 || std::find(std::begin(gRingKeys), std::end(gRingKeys), sprite.mKey) == std::end(gRingKeys))
						continue;
					ring = &sprite;
					break;
				}
				if (nullptr == ring)
					return;
				const Vec2i position = ring->mPosition;
				const uint16 queue = ring->mRenderQueue;
				const uint8 flags = ring->mPriorityFlag ? 0x40 : 0;
				const Color color = ring->mTintColor;
				const uint64 key = ring->mKey;
				ring->mPosition.y = -0x1000;
				spriteManager.drawCustomSprite(key, position, 0, flags, queue, color, 0.0f, SCALE);
				spriteManager.drawCustomSprite(gLabelKey, position, 0, flags, queue + 1, color);
			}
		}


		void onPostFrame(bool allowed)
		{
			EmulatorInterface& emulatorInterface = emu();
			if (emulatorInterface.readMemory8(0xfffff600) != 0x0c)		// Only in levels
				return;
			prepare();

			uint32 rings[(END_OF_OBJECTS - FIRST_OBJECT) / OBJECT_SIZE + 1];
			size_t numRings = 0;
			const int cameraX = (int16)emulatorInterface.readMemory16(0xffffee80);
			const int cameraY = (int16)emulatorInterface.readMemory16(0xffffee84);
			for (uint32 address = FIRST_OBJECT; address + OBJECT_SIZE <= END_OF_OBJECTS; address += OBJECT_SIZE)
			{
				const uint32 kind = emulatorInterface.readMemory32(address);
				const bool isSpilled = (kind == SPILLED || kind == SPILLED_UPSIDE_DOWN);
				if (!isSpilled && kind != ATTRACTED && kind != ATTRACTED_AND_TAKEN)
					continue;
				const uint8 state = emulatorInterface.readMemory8(address + STATE);
				if (emulatorInterface.readMemory16(address + MARK) != WORTH_TEN)
				{
					if (isSpilled && state == 2)
						rings[numRings++] = address;
				}
				else if (kind == ATTRACTED_AND_TAKEN || (isSpilled && state >= 4))
				{
					// The game counted one of them already
					emulatorInterface.writeMemory16(address + MARK, 0);
					emulatorInterface.writeMemory16(0xfffffe20, (uint16)std::min(emulatorInterface.readMemory16(0xfffffe20) + 9, 999));
					RMX_LOG_INFO("Big rings: got one, " << emulatorInterface.readMemory16(0xfffffe20) << " rings now");
					emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x80);
				}
				else
				{
					drawOver((int16)(emulatorInterface.readMemory16(address + 0x10) - cameraX), (int16)(emulatorInterface.readMemory16(address + 0x14) - cameraY));
				}
			}

			// Right after the hit
			const int ringsNow = emulatorInterface.readMemory16(0xfffffe20);
			if (ringsNow > 0)
			{
				gRingsBefore = ringsNow;
				gRingsBeforeAge = 0;
			}
			else
				++gRingsBeforeAge;
			if (!allowed || numRings < 2 || emulatorInterface.readMemory8(0xfffffeb6) < 0xf8)
				return;
			for (uint32 address = FIRST_OBJECT; address + OBJECT_SIZE <= END_OF_OBJECTS; address += OBJECT_SIZE)
			{
				const uint32 kind = emulatorInterface.readMemory32(address);
				if ((kind == SPILLED || kind == SPILLED_UPSIDE_DOWN) && emulatorInterface.readMemory16(address + MARK) == WORTH_TEN && emulatorInterface.readMemory8(address + STATE) == 2)
					return;			// That has been done already, for this hit
			}
			// The game itself only throws 48 of them, no matter how many there were. As tens, all of them can be there (up to 109), and still with less to do for the 3DS
			const int worth = (ringsNow == 0 && gRingsBeforeAge < 10) ? std::max((int)numRings, gRingsBefore) : (int)numRings;
			if (worth < FEWEST)
				return;
			const size_t numBig = (size_t)std::min(worth / 10, MOST_BIG);
			const size_t numKept = std::min(numBig + (size_t)(worth % 10), numRings);
			for (size_t k = 0; k < numRings; ++k)
			{
				// The first ones fly up the highest, to both sides
				if (k < numBig)
				{
					emulatorInterface.writeMemory16(rings[k] + MARK, WORTH_TEN);
				}
				else if (k >= numKept)
				{
					for (uint32 offset = 0; offset < OBJECT_SIZE; offset += 2)
						emulatorInterface.writeMemory16(rings[k] + offset, 0);
				}
			}
			gRingsBeforeAge = 100;
			RMX_LOG_INFO("Big rings: " << worth << " lost, " << numRings << " rings are " << numBig << " big and " << (numKept - numBig) << " small ones now");
		}
	}
}

#endif
