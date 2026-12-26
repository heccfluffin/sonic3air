/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts while they're being played (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSMadeAct.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/RawDataCollection.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace madezone
	{
		namespace
		{
			madeact::Act gAct;
			int gFrames = 0;
			int gGateX = 0;
			int gGateFrames = 0;		// Since the character went through
			bool gIsPosing = false;
			uint64 gSignKeys[8] = {};	// The faces: Sonic, Tails, Knuckles, Robotnik, three of it turning; and the stick
			uint64 gNameKey = 0;		// The act's name, for the title card

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void add16(std::vector<uint8>& data, int value)
			{
				data.push_back((uint8)(value >> 8));
				data.push_back((uint8)value);
			}

			const char* getInitials(uint8 zone)
			{
				static const char* const INITIALS[12] = { "aiz", "hcz", "mgz", "cnz", "fbz", "icz", "lbz", "mhz", "soz", "lrz", "ssz", "dez" };
				return INITIALS[(zone < 12) ? zone : 0];
			}

			void setSprite(uint64 key, Bitmap& bitmap, Vec2i origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap().swap(bitmap);
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			// The signpost from the end of the game's own first acts
			void prepareSign()
			{
				using namespace romsprites;
				if (gSignKeys[0] != 0 && SpriteCollection::instance().hasSprite(gSignKeys[0]))
					return;
				for (int k = 0; k < 8; ++k)
					gSignKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeact_sign_%d", k));
				static const uint8 FACES[7] = { 0, 1, 2, 3, 4, 5, 6 };
				const uint32 paletteLine1 = 0x0a8a3c;		// Not needed for it
				drawFrames(RomSprite { { { ArtLoad::Type::OBJECT_FRAME, 0x083b6c, 0, 0x0dcc76 } }, paletteLine1, { { 0x083b9e, 0x0000, 0, 0, 0, 0x300 } } }, FACES, 7, [](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					setSprite(gSignKeys[index], bitmap, origin);
				});
				Bitmap bitmap;
				Vec2i origin;
				if (draw(RomSprite { { { ArtLoad::Type::NEMESIS, 0x0dd976, 0xd3c0 } }, paletteLine1, { { 0x083bfc, 0x069e, 0, 0, 0, 0x300 } } }, false, bitmap, &origin))
					setSprite(gSignKeys[7], bitmap, origin);
			}

			// The act's own name, from the letters of the title cards the game has
			void prepareName()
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
				for (const char character : gAct.mName)
				{
					const Letter* found = nullptr;
					for (const Letter& letter : LETTERS)
						found = (letter.mCharacter == character) ? &letter : found;
					if (nullptr != found)
						places.emplace_back(found, width);
					width += (nullptr != found) ? found->mWidth : 8;
				}
				gNameKey = 0;
				if (places.empty())
					return;
				Bitmap bitmap;
				bitmap.create(width, HEIGHT, 0);
				for (const auto& [letter, left] : places)
				{
					const int index = getSource(letter->mZone);
					if (index < 0)
						return;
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
				gNameKey = rmx::getMurmur2_64(String("n3ds_madeact_name"));
				setSprite(gNameKey, bitmap, Vec2i(width - 128, 0));		// It ends where the zones' names do
			}

			void drawName()
			{
				if (gNameKey == 0)
					return;
				for (uint32 address = 0xffffb0de; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emu().readMemory32(address + 0x0c) != 0x02ee10 || emu().readMemory32(address) != 0x02d95c)		// mapping_offset; TitleCard.TextElement.Update
						continue;
					const uint8 frame = emu().readMemory8(address + 0x22);
					if (frame == 4 + gAct.mZone)
						emu().writeMemory8(address + 0x22, 0);		// An empty one
					else if (frame == 0)
						RenderParts::instance().getSpriteManager().drawCustomSprite(gNameKey, Vec2i((int16)emu().readMemory16(address + 0x10) - 128, (int16)emu().readMemory16(address + 0x14) - 128), 0, 0x80, 0xf000, Color::WHITE);	// Without the tint of the fading
				}
			}

			void drawSign(int cameraX, int cameraY)
			{
				const int x = gAct.mGateX - cameraX;
				const int y = gAct.mGateY - 0x1e - cameraY;
				if (x < -60 || x > VideoOut::instance().getScreenWidth() + 60 || y < -60 || y > 300)
					return;
				// Robotnik's face at first; then it turns around like the real one, slower and slower, and it's the character's
				static const uint8 TURNING[12] = { 3, 4, 5, 6, 0, 4, 5, 6, 1, 4, 5, 6 };
				static const uint8 FACES[4] = { 0, 0, 1, 2 };
				const uint8 face = FACES[emu().readMemory8(0xffffff09) & 3];		// global.characters
				int picture = 3;
				if (gGateFrames > 0)
					picture = (gGateFrames < 90) ? TURNING[(gGateFrames / 2) % 12] : (gGateFrames < 126) ? TURNING[(gGateFrames / 3) % 12] : face;
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				spriteManager.drawCustomSprite(gSignKeys[7], Vec2i(x, y + 24), 0, 0, 0x1ff0, Color::WHITE);
				spriteManager.drawCustomSprite(gSignKeys[picture], Vec2i(x, y), 0, 0, 0x1ff1, Color::WHITE);
			}

			// The same as at the end of the game's acts
			void updateWinPose()
			{
				if (gGateFrames == 0 || gAct.mLoopWidth != 0)
					return;
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory8(0xfffff7ca, 0xff);			// player1.control_override
				emulatorInterface.writeMemory16(0xfffff602, 0);				// And nothing pressed
				const uint32 character = 0xffffb000;
				const uint8 flags = emulatorInterface.readMemory8(character + 0x2a);
				if (gIsPosing || gGateFrames < 60 || emulatorInterface.readMemory8(character + 0x05) != 0x02 || (flags & 0x06) != 0)		// Not in the air, and not rolling
					return;
				gIsPosing = true;
				emulatorInterface.writeMemory32(character + 0x18, 0);		// velocity
				emulatorInterface.writeMemory16(character + 0x1c, 0);		// groundspeed
				emulatorInterface.writeMemory8(character + 0x20, 0x13);		// char.state.WIN_POSE
				emulatorInterface.writeMemory8(character + 0x2a, (uint8)(flags & ~0x20));
				emulatorInterface.writeMemory8(character + 0x2e, 0x81);
				emulatorInterface.writeMemory8(character + 0x3d, 0);
			}

			void addPieces()
			{
				// The zone's own pieces have just been unpacked to the start of the RAM: the new ones take the place of some that aren't needed
				for (size_t k = 0; k < gAct.mPieceNumbers.size(); ++k)
				{
					const uint32 address = 0xffff0000 + (uint32)gAct.mPieceNumbers[k] * 128;
					for (uint32 i = 0; i < 128; ++i)
						emu().writeMemory8(address + i, gAct.mPieces[k * 128 + i]);
				}
			}
		}

		void setUp()
		{
			std::vector<uint8> objects;
			for (const madeact::Object& object : gAct.mObjects)
			{
				add16(objects, object.mX);
				add16(objects, object.mY | (object.mFlipped ? 0x2000 : 0));
				objects.push_back(object.mType);
				objects.push_back(object.mSubtype);
			}
			add16(objects, 0xffff);
			std::vector<uint8> rings;
			add16(rings, 0);
			add16(rings, 0);
			for (const madeact::Ring& ring : gAct.mRings)
			{
				add16(rings, ring.mX);
				add16(rings, ring.mY);
			}
			add16(rings, 0xffff);
			add16(rings, 0xffff);

			const std::string prefix = getInitials(gAct.mZone) + std::to_string((int)gAct.mAct + 1);
			RawDataCollection& rawDataCollection = RawDataCollection::instance();
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_layout"), gAct.mLayout, &addPieces);
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_objects"), objects);
			rawDataCollection.setOverride(rmx::getMurmur2_64(prefix + "_rings"), rings);
			gFrames = 0;
			gGateFrames = 0;
			gIsPosing = false;
			gGateX = gAct.mGateX;
			gNameKey = 0;
			RMX_LOG_INFO("Act Machine: \"" << gAct.mName << "\" from " << gAct.mSeed << " for " << prefix << ", " << gAct.mColumns << " columns, " << gAct.mRooms.size() << " rooms, "
						 << gAct.mPieceNumbers.size() << " new pieces, " << gAct.mObjects.size() << " objects, " << gAct.mRings.size() << " rings, gate at " << gAct.mGateX);
		}

		bool install(int theme, uint32 seed)
		{
			remove();
			gAct = madeact::build(theme, seed, emu().getRom(), emu().getRomSize());
			if (!gAct.isValid())
			{
				RMX_LOG_INFO("Act Machine: couldn't build an act");
				return false;
			}
			setUp();
			prepareSign();
			prepareName();
			return true;
		}

		bool installPrison(int prison, uint32 seed, int theme)
		{
			remove();
			for (uint32 k = 0; k < 8 && !gAct.isValid(); ++k)
				gAct = madeact::buildPrison((madeact::Prison)prison, (theme >= 0 && k < 4) ? theme : (int)((seed + k) % (uint32)madeact::getNumThemes()), seed + k, emu().getRom(), emu().getRomSize());
			if (!gAct.isValid())
				return false;
			setUp();
			return true;
		}

		bool holdInPrison()
		{
			if (gAct.mLoopWidth == 0)
				return false;
			const int x = emu().readMemory16(0xffffb010);
			int move = 0;
			if (x < gAct.mLoopFrom)
				move = gAct.mLoopWidth;
			else if (x >= gAct.mLoopFrom + gAct.mLoopWidth)
				move = -gAct.mLoopWidth;
			if (move == 0)
				return false;
			if (gAct.mLoopWidth < 2048)
			{
				// Out of the cell? Back into it, from above
				emu().writeMemory16(0xffffb010, (uint16)(gAct.mLoopFrom + gAct.mLoopWidth / 2));
				emu().writeMemory16(0xffffb018, 0);
				return true;
			}
			for (uint32 character : { 0xffffb000u, 0xffffb04au })
				emu().writeMemory16(character + 0x10, (uint16)(emu().readMemory16(character + 0x10) + move));
			emu().writeMemory16(0xffffee80, (uint16)(emu().readMemory16(0xffffee80) + move));
			emu().writeMemory16(0xffffee78, (uint16)(emu().readMemory16(0xffffee78) + move));
			return true;
		}

		int getGround(int x)
		{
			return (x >= 0 && x < (int)gAct.mGround.size()) ? gAct.mGround[(size_t)x] : gAct.mStartY;
		}

		void moveGate(int x)
		{
			gGateX = x;
			gAct.mGateY = (x >= 0 && x < (int)gAct.mGround.size()) ? gAct.mGround[(size_t)x] : gAct.mStartY;
		}

		void remove()
		{
			if (!gAct.isValid())
				return;
			RawDataCollection::instance().clearOverrides();
			gAct = madeact::Act();
		}

		bool isInstalled()				{ return gAct.isValid(); }
		uint16 getZoneAct()				{ return (uint16)((gAct.mZone << 8) | gAct.mAct); }
		const std::string& getName()	{ return gAct.mName; }

		void onLoading(uint16 zoneAndAct)
		{
			if (!gAct.isValid() || zoneAndAct != getZoneAct())
				return;
			gGateFrames = 0;
			gIsPosing = false;
			EmulatorInterface& emulatorInterface = emu();
			if (emulatorInterface.readMemory8(0xfffffe2a) != 0)		// checkpoint.number
				return;

			// From the start: as if there was a star post, as the act's own starting position is part of the ROM
			const int halfWidth = VideoOut::instance().getScreenWidth() / 2;
			emulatorInterface.writeMemory8(0xfffffe2a, 1);
			emulatorInterface.writeMemory8(0xfffffe2b, 1);						// checkpoint.number.backup
			emulatorInterface.writeMemory16(0xfffffe2c, zoneAndAct);			// checkpoint.zone_act
			emulatorInterface.writeMemory16(0xffffff9a, zoneAndAct);			// checkpoint.zone_act.apparent
			emulatorInterface.writeMemory16(0xfffffe2e, (uint16)gAct.mStartX);	// checkpoint.x, .y
			emulatorInterface.writeMemory16(0xfffffe30, (uint16)(gAct.mStartY - 20));
			emulatorInterface.writeMemory16(0xfffffe32, 0);						// checkpoint.rings
			emulatorInterface.writeMemory32(0xfffffe34, 0);						// checkpoint.time
			emulatorInterface.writeMemory16(0xfffffe38, 0x0680);				// checkpoint.sprite_attr
			emulatorInterface.writeMemory16(0xfffffe3a, 0x0c0d);				// checkpoint.layer_flags
			emulatorInterface.writeMemory16(0xfffffe3c, (uint16)std::max(gAct.mStartX - halfWidth, 1));		// checkpoint.camera.x, .y
			emulatorInterface.writeMemory16(0xfffffe3e, (uint16)(gAct.mStartY - 116));
			emulatorInterface.writeMemory16(0xfffffe40, 0x1000);				// checkpoint.water.height: nowhere
			emulatorInterface.writeMemory8(0xfffffe42, 0);
			emulatorInterface.writeMemory8(0xfffffe43, 0);						// checkpoint.lives_granted
			emulatorInterface.writeMemory16(0xfffffe44, (uint16)(gAct.mBottom - 240));		// checkpoint.move_area.bottom
			emulatorInterface.writeMemory8(0xfffffe46, 0);						// checkpoint.camera_routine
			emulatorInterface.writeMemory8(0xfffffe48, 0);						// global.stage_type
		}

		void update()
		{
			if (!gAct.isValid())
				return;
			++gFrames;
			if (gGateFrames > 0)
				++gGateFrames;
			updateWinPose();
			EmulatorInterface& emulatorInterface = emu();
			const uint16 right = (uint16)(gAct.getWidth() - VideoOut::instance().getScreenWidth());
			emulatorInterface.writeMemory16(0xffffee0c, 0);			// move_area.left, target and current
			emulatorInterface.writeMemory16(0xffffee14, 0);
			emulatorInterface.writeMemory16(0xffffee0e, right);		// move_area.right
			emulatorInterface.writeMemory16(0xffffee16, right);
			const uint16 bottom = (uint16)(gAct.mBottom - 240);
			emulatorInterface.writeMemory16(0xffffee12, bottom);	// move_area.bottom
			emulatorInterface.writeMemory16(0xffffee1a, bottom);
			if (gAct.mZone == 2)
				emulatorInterface.writeMemory16(0xffffeed6, 0x14);	// The floor that breaks away in Marble Garden, for the same reason as the next one
			if (gAct.mZone == 7)
				emulatorInterface.writeMemory8(0xffffeed2, 0xff);	// Mushroom Hill's own events, like the boss: they're at places that are something else here
		}

		bool isAtGate(int x)	{ return gAct.isValid() && x >= gAct.mGateX; }
		void onGate()			{ gGateFrames = 1; }

		void draw()
		{
			if (!gAct.isValid())
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			if (gAct.mLoopWidth == 0)
			{
				drawName();
				drawSign(cameraX, cameraY);
			}
			const int x = gGateX - cameraX;
			const int y = gAct.mGateY - 40 - cameraY;
			if (x < -160 || x > VideoOut::instance().getScreenWidth() + 160 || y < -120 || y > 340)
				return;
			static uint64 keys[8] = {};
			if (keys[0] == 0)
			{
				for (int k = 0; k < 8; ++k)
					keys[k] = rmx::getMurmur2_64(String(0, "ring_0%d", k));
			}
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			// Rings circling around it, some behind it
			for (int k = 0; k < 12; ++k)
			{
				const float angle = (float)gFrames * 0.045f + (float)k * 0.5236f;
				const float spread = 34.0f + (float)std::min(gGateFrames, 60) * 1.5f;
				const float alpha = saturate((float)(120 - gGateFrames) / 40.0f);
				if (alpha > 0.0f)
					spriteManager.drawCustomSprite(keys[(gFrames / 4 + k) & 7], Vec2i(x + roundToInt(std::cos(angle) * spread), y + roundToInt(std::sin(angle * 2.0f) * 14.0f + (float)(k % 3 - 1) * 22.0f)),
												   0, 0, (std::sin(angle) > 0.0f) ? 0xa000 : 0x2000, Color(1.0f, 1.0f, 1.0f, alpha));
			}
		}
	}
}

#endif
