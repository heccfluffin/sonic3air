/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik's item raids (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/Application.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/CodeExec.h"
#include "oxygen/simulation/EmulatorInterface.h"
#include "oxygen/simulation/Simulation.h"

#include <3ds.h>


namespace n3ds
{
	namespace robotnikraid
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			// The Egg Mobile with his head (like in the 3DS menu), and the items (competition_item.lemon: art at 0x396f02 in VRAM 0x78c0,
			// mappings at 0x036aa6)
			constexpr RomSprite robotnikSprite(uint8 headFrame)
			{
				return { { { ArtLoad::Type::PATTERN_LOADING_CUE, 0x6b, 0 } }, 0x069e80, { { 0x06820c, 0x052e, 10, 0, 0, 0x280 }, { 0x06820c, 0x052e, headFrame, 0, -28, 0x280 } } };
			}
			constexpr RomSprite itemSprite(uint8 frame)
			{
				return { { { ArtLoad::Type::NEMESIS, 0x396f02, 0x78c0 } }, 0x069e80, { { 0x036aa6, 0x03c6, frame, 0, 0, 0x280 } } };
			}

			enum SpriteId { ROBOTNIK_TALK1 = 0, ROBOTNIK_TALK2, ROBOTNIK_HURT, SHOES_FAST, SHOES_SLOW, BANANA, SPRING, SPRING_UP, BOMB_FIRST, NUM_SPRITES = BOMB_FIRST + 8 };
			const RomSprite SPRITES[NUM_SPRITES] =
			{
				robotnikSprite(0), robotnikSprite(1), robotnikSprite(2),
				itemSprite(0), itemSprite(1), itemSprite(6), itemSprite(7), itemSprite(8),
				itemSprite(17), itemSprite(18), itemSprite(19), itemSprite(20), itemSprite(21), itemSprite(22), itemSprite(23), itemSprite(24)
			};

			enum class Item : uint8 { BOMB, BANANA, SPRING, SLOW_SHOES, FAST_SHOES };

			struct Thrown
			{
				bool mActive = false;
				Item mItem = Item::BOMB;
				float mX = 0.0f;
				float mY = 0.0f;
				float mVelocityX = 0.0f;
				float mVelocityY = 0.0f;
				bool mOnGround = false;
				int mAge = 0;
				int mUsed = 0;			// Frames since it was used up (a spring stays for a moment)
			};

			enum class State { AWAY, FLY_IN, HOVER, LEAVE };

			const int MAX_THROWN = 6;
			const int HOVER_Y = 52;					// Below the top of the screen
			const int HOLD_FRAMES = 40;				// An item shows under the Egg Mobile before it's thrown
			const int THROW_EVERY = 95;
			const int GROUND_FRAMES = 6 * 60;		// How long items stay
			const int BOMB_FRAMES = 200;			// Until a bomb goes off by itself
			const float GRAVITY = 0.16f;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_HIT = 0x6e;				// A boss being hit
			const uint8 SFX_SPRING = 0x7b;			// Competition mode's spring
			const uint8 SFX_SLIP = 0x36;			// Skidding
			const uint8 SFX_SHOES = 0x33;

			State gState = State::AWAY;
			int gTimer = 6 * 60;
			int gThrowsLeft = 0;
			float gScreenX = 0.0f;					// He keeps up with the screen
			float gScreenY = 0.0f;
			int gSide = 1;
			bool gFacingRight = false;
			int gAge = 0;
			int gHurt = 0;
			Item gNextItem = Item::BOMB;
			Thrown gThrown[MAX_THROWN];
			int gSlipping = 0;						// The character on a banana peel
			uint64 gKeys[NUM_SPRITES][2] = {};		// As in the ROM, and mirrored
			int gSpritesReady = 0;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (range == 0) ? 0 : ((state >> 4) % range);
			}

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			// His sprites and the items' get unpacked one by one while he's away: all of them at once would make the game stutter
			bool prepareNextSprite()
			{
				if (gSpritesReady > 0 && gKeys[0][0] != 0 && !SpriteCollection::instance().hasSprite(gKeys[0][0]))
					gSpritesReady = 0;		// The sprites were cleared, e.g. as other mods got loaded
				if (gSpritesReady >= NUM_SPRITES * 2)
					return false;

				const int k = gSpritesReady / 2;
				const int flip = gSpritesReady % 2;
				++gSpritesReady;
				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_robotnikraid_%02d_%d", k, flip));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Vec2i origin;
				if (!romsprites::draw(SPRITES[k], flip != 0, sprite.accessBitmap(), &origin))
				{
					RMX_LOG_INFO("Robotnik's raid: sprite " << k << " could not be drawn from the ROM");
					gKeys[k][flip] = 0;
					return true;
				}
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
				gKeys[k][flip] = key;
				return true;
			}

			// The level's 16 x 16 block at a position (see N3DSEggRobos): the upper bits say how solid it is
			// Returned if it's solid right there, else 0
			uint16 getSolidBlock(int x, int y, uint32 formsPointer)
			{
				EmulatorInterface& emulatorInterface = emu();
				if (x < 0 || y < 0)
					return 0;
				const int widthInChunks = emulatorInterface.readMemory16(0xffff8000);
				const int heightInChunks = emulatorInterface.readMemory16(0xffff8004);
				if ((x >> 7) >= widthInChunks || (y >> 7) >= std::max(heightInChunks, 1))
					return 0;
				const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((y >> 7) & 0x1f) * 4);
				const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (x >> 7));
				const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
				const uint16 block = emulatorInterface.readMemory16(chunkData + ((y >> 4) & 7) * 16 + ((x >> 4) & 7) * 2);
				if ((block & 0xf000) == 0)
					return 0;

				// Slopes: how high the ground is at this column of the block
				const uint8 form = emulatorInterface.readMemory8(emulatorInterface.readMemory32(formsPointer) + (block & 0x03ff) * 2);
				if (form == 0)
					return 0;
				const int column = (block & 0x0400) ? (15 - (x & 15)) : (x & 15);
				int height = (int8)emulatorInterface.readMemory8(0x096100 + form * 0x10 + column);
				if (block & 0x0800)
					height = -height;
				const int line = y & 15;
				const bool solid = (height > 0) ? (line >= 16 - height) : (height < 0) ? (line < -height) : false;
				return solid ? block : 0;
			}

			bool isSolidAt(int x, int y, uint32 formsPointer = 0xfffff796)
			{
				return getSolidBlock(x, y, formsPointer) != 0;
			}

			bool findWay(int fromX, int fromY, int toX, int toY)
			{
				// In steps of 16 pixels from the character on, through everything that isn't solid
				const int STEP = 16;
				const int WIDTH = 64;
				const int HEIGHT = 48;
				const int goalX = roundToInt((float)(toX - fromX) / (float)STEP);
				const int goalY = roundToInt((float)(toY - fromY) / (float)STEP);
				const int startX = (WIDTH - goalX) / 2;
				const int startY = (HEIGHT - goalY) / 2;
				if (std::abs(goalX) > WIDTH - 8 || std::abs(goalY) > HEIGHT - 8)
					return false;
				static uint8 visited[WIDTH * HEIGHT];
				static uint16 queue[WIDTH * HEIGHT];
				memset(visited, 0, sizeof(visited));
				const int goal = (startX + goalX) + (startY + goalY) * WIDTH;
				int first = 0;
				int last = 0;
				queue[last++] = (uint16)(startX + startY * WIDTH);
				visited[queue[0]] = 1;
				const uint16 fullySolid = (uint16)(1 << (emu().readMemory8(0xffffb047) & 0x0f));		// Its sides and bottom as well, for the layer the character is on
				static const int WAYS[4][2] = { { 1, 0 }, { -1, 0 }, { 0, -1 }, { 0, 1 } };
				while (first < last)
				{
					const int place = queue[first++];
					if (place == goal)
						return true;
					const int column = place % WIDTH;
					const int row = place / WIDTH;
					for (const int* way : WAYS)
					{
						const int nextColumn = column + way[0];
						const int nextRow = row + way[1];
						if (nextColumn < 0 || nextColumn >= WIDTH || nextRow < 0 || nextRow >= HEIGHT || visited[nextColumn + nextRow * WIDTH])
							continue;
						const int x = fromX + (column - startX) * STEP;
						const int y = fromY + (row - startY) * STEP;
						bool open = true;
						for (int part = STEP / 2; part <= STEP && open; part += STEP / 2)
						{
							const uint16 block = getSolidBlock(x + way[0] * part, y + way[1] * part, 0xfffff796);
							open = (block == 0) || ((block & fullySolid) == 0 && way[1] <= 0);		// A ledge can be jumped through from below
						}
						if (!open)
							continue;
						visited[nextColumn + nextRow * WIDTH] = 1;
						queue[last++] = (uint16)(nextColumn + nextRow * WIDTH);
					}
				}
				return false;
			}

			bool isCovered(int x, int top, int bottom)
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8* vram = emulatorInterface.getVRam();
				const int heightInChunks = std::max<int>(emulatorInterface.readMemory16(0xffff8004), 1);
				int tiles = 0;
				int covered = 0;
				for (int py = top; py < bottom; py += 8)
				{
					for (int px = x - 8; px <= x + 8; px += 8)
					{
						++tiles;
						if (px < 0 || py < 0 || (px >> 7) >= emulatorInterface.readMemory16(0xffff8000) || (py >> 7) >= heightInChunks)
							continue;
						const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((py >> 7) & 0x1f) * 4);
						const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (px >> 7));
						const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
						const uint16 block = emulatorInterface.readMemory16(chunkData + ((py >> 4) & 7) * 16 + ((px >> 4) & 7) * 2);
						const int column = ((px >> 3) & 1) ^ ((block & 0x0400) ? 1 : 0);
						const int line = ((py >> 3) & 1) ^ ((block & 0x0800) ? 1 : 0);
						const uint16 tile = emulatorInterface.readMemory16(0xffff9000 + (block & 0x03ff) * 8 + line * 4 + column * 2);
						if ((tile & 0x8000) == 0)		// Behind the characters
							continue;
						const uint8* pattern = &vram[(tile & 0x07ff) * 0x20];
						int pixels = 0;
						for (int k = 0; k < 0x20; ++k)
							pixels += ((pattern[k] & 0xf0) != 0) + ((pattern[k] & 0x0f) != 0);
						if (pixels >= 40)
							++covered;
					}
				}
				return covered * 3 > tiles;
			}

			bool isAnythingSolidAt(int x, int y)
			{
				EmulatorInterface& emulatorInterface = emu();
				if (x < 0 || y < 0)
					return true;
				const int heightInChunks = emulatorInterface.readMemory16(0xffff8004);
				if ((x >> 7) >= emulatorInterface.readMemory16(0xffff8000) || (y >> 7) >= std::max(heightInChunks, 1))
					return true;		// Nothing there to go to
				const uint32 row = emulatorInterface.readMemory16(0xffff8008 + ((y >> 7) & 0x1f) * 4);
				const uint8 chunk = emulatorInterface.readMemory8(0xffff0000 + row + (x >> 7));
				const uint32 chunkData = 0xffff0000 + emulatorInterface.readMemory16(0x00f02a + chunk * 2);
				const uint16 block = emulatorInterface.readMemory16(chunkData + ((y >> 4) & 7) * 16 + ((x >> 4) & 7) * 2);
				return (block & 0xf000) != 0 && emulatorInterface.readMemory8(emulatorInterface.readMemory32(0xfffff796) + (block & 0x03ff) * 2) != 0;
			}

			// Runs one of the game's script functions now, between frames; the game's registers are put back afterwards
			void hurtNow(bool fromRight)
			{
				EmulatorInterface& emulatorInterface = emu();
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emulatorInterface.getRegister(k);
				emulatorInterface.getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				emulatorInterface.getRegister(EmulatorInterface::Register::A2) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction("Character.GettingHurt", false);
				for (size_t k = 0; k < 16; ++k)
					emulatorInterface.getRegister(k) = registers[k];
				if (emulatorInterface.readMemory8(0xffffb005) == 0x04)		// base_state.HURT: thrown away from what hit
				{
					const int speed = std::abs((int)(int16)emulatorInterface.readMemory16(0xffffb018));
					emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(fromRight ? -speed : speed));
				}
			}

			// The game's own explosion object, without a freed critter
			void explodeAt(int x, int y)
			{
				EmulatorInterface& emulatorInterface = emu();
				for (uint32 address = 0xffffb0de + 0x4a; address < 0xffffb0de + 0x4a * 0x5a; address += 0x4a)
				{
					if (emulatorInterface.readMemory32(address) != 0)
						continue;
					for (uint32 k = 0; k < 0x4a; ++k)
						emulatorInterface.writeMemory8(address + k, 0);
					emulatorInterface.writeMemory32(address, 0x01e5e0);		// SmallExplosion.BaseUpdate
					emulatorInterface.writeMemory16(address + 0x10, (uint16)x);
					emulatorInterface.writeMemory16(address + 0x14, (uint16)y);
					emulatorInterface.writeMemory8(address + 0x05, 0x02);	// base_state: straight to the explosion
					return;
				}
			}

			bool isCharacterFree()
			{
				// In the normal state and not held by an object (like a tube or a cannon), nor in a loop
				return emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop();
			}

			bool isUnbeatable()
			{
				return emu().readMemory8(0xffffb034) != 0 || (emu().readMemory8(0xffffb02b) & 0x02) != 0 || emu().readMemory8(0xfffffe19) != 0;		// Blinking, invincible, super
			}

			// As the items do it in Competition mode (competition_item.lemon)
			void giveShoes(bool fast)
			{
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory8(0xffffb02b, emulatorInterface.readMemory8(0xffffb02b) | 0x04);	// char.bonus.SPEED_UP; the game puts the speed back
				emulatorInterface.writeMemory8(0xffffb036, 0x4b);				// For 10 seconds
				emulatorInterface.writeMemory16(0xfffff760, fast ? 0x0c00 : 0x0300);
				emulatorInterface.writeMemory16(0xfffff762, fast ? 0x0018 : 0x0008);
				emulatorInterface.writeMemory16(0xfffff764, fast ? 0x0080 : 0x0020);
			}

			void bounceUp()
			{
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory16(0xffffb01a, 0xf600);			// char.velocity.y
				const uint8 flags = (emulatorInterface.readMemory8(0xffffb02a) | 0x02) & ~0x38;		// In the air; not rolling-jumping, pushing or on an object
				emulatorInterface.writeMemory8(0xffffb02a, flags);
				emulatorInterface.writeMemory8(0xffffb040, 0);					// Not jumping, so letting go of the button doesn't cut it short
				const bool left = (flags & 0x01) != 0;
				emulatorInterface.writeMemory16(0xffffb01c, left ? 0xffff : 0x0001);
				emulatorInterface.writeMemory8(0xffffb027, left ? 0xff : 0x01);	// Spinning in the air
				emulatorInterface.writeMemory8(0xffffb020, 0);
				emulatorInterface.writeMemory8(0xffffb030, 0);
				emulatorInterface.writeMemory8(0xffffb031, 0x04);
				playSound(SFX_SPRING);
			}

			bool slip()
			{
				EmulatorInterface& emulatorInterface = emu();
				const int speed = (int16)emulatorInterface.readMemory16(0xffffb01c);		// char.groundspeed
				if ((emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0 || speed == 0 || gSlipping > 0)	// Only running over it on the ground, as in Competition mode
					return false;
				const int faster = clamp((std::abs(speed) < 0x200 ? speed + ((speed < 0) ? -0x200 : 0x200) : speed) * 2, -0xc00, 0xc00);
				emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)faster);
				gSlipping = 60;
				playSound(SFX_SLIP);
				return true;
			}

			void updateSlipping()
			{
				if (gSlipping <= 0)
					return;
				--gSlipping;
				EmulatorInterface& emulatorInterface = emu();
				if (!isCharacterFree() || (emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0)
				{
					gSlipping = 0;		// In the air, he gets a hold of himself
					return;
				}
				int speed = (int16)emulatorInterface.readMemory16(0xffffb01c);
				speed = (speed > 0) ? std::max(speed - 0x20, 0) : std::min(speed + 0x20, 0);
				emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)speed);
				emulatorInterface.writeMemory16(0xffffb032, 0x05);			// char.hlock_countdown: no steering
				emulatorInterface.writeMemory8(0xffffb020, 0x1b);			// Flailing
			}

			void logItem(Item item)
			{
				static const char* const NAMES[5] = { "bomb", "banana", "spring", "slow shoes", "speed shoes" };
				RMX_LOG_INFO("Robotnik's raid: the character got the " << NAMES[(int)item]);
			}

			void explode(Thrown& thrown)
			{
				explodeAt(roundToInt(thrown.mX), roundToInt(thrown.mY));
				thrown.mActive = false;
			}

			Item pickItem()
			{
				const uint32 roll = random(100);
				return (roll < 38) ? Item::BOMB : (roll < 66) ? Item::BANANA : (roll < 80) ? Item::SPRING : (roll < 94) ? Item::SLOW_SHOES : Item::FAST_SHOES;
			}

			void throwItem(int characterX, int characterY, float x, float y)
			{
				for (Thrown& thrown : gThrown)
				{
					if (thrown.mActive)
						continue;
					thrown = Thrown();
					thrown.mActive = true;
					thrown.mItem = gNextItem;
					thrown.mX = x;
					thrown.mY = y;
					// Where the character will be about when it comes down
					const int lead = (int16)emu().readMemory16(0xffffb018) * 30 / 256;
					const float fall = std::sqrt(2.0f * (float)std::max(characterY - (int)y, 24) / GRAVITY);
					thrown.mVelocityX = clamp(((float)(characterX + lead) - x) / fall, -5.0f, 5.0f);
					thrown.mVelocityY = -1.0f;
					playSound(SFX_THROW);
					return;
				}
			}

			void updateThrown(Thrown& thrown, int characterX, int characterY)
			{
				++thrown.mAge;
				if (thrown.mUsed > 0)
				{
					if (++thrown.mUsed > 20)
						thrown.mActive = false;
					return;
				}

				if (!thrown.mOnGround)
				{
					thrown.mVelocityY = std::min(thrown.mVelocityY + GRAVITY, 7.0f);
					thrown.mX += thrown.mVelocityX;
					thrown.mY += thrown.mVelocityY;
					const int x = roundToInt(thrown.mX);
					if (thrown.mVelocityY > 0.0f && isSolidAt(x, roundToInt(thrown.mY) + 8) && !isSolidAt(x, roundToInt(thrown.mY) - 8))
					{
						for (int k = 0; k < 16 && isSolidAt(x, roundToInt(thrown.mY) + 7); ++k)
							thrown.mY -= 1.0f;		// On top of the ground
						if (thrown.mItem == Item::BOMB && thrown.mVelocityY > 2.0f)
						{
							thrown.mVelocityY *= -0.4f;		// Bouncing a little
						}
						else
						{
							thrown.mOnGround = true;
							thrown.mVelocityY = 0.0f;
							thrown.mVelocityX = (thrown.mItem == Item::BOMB) ? ((characterX < x) ? -1.6f : 1.6f) : 0.0f;		// Bombs roll at the character
						}
					}
				}
				else if (thrown.mItem == Item::BOMB)
				{
					thrown.mX += thrown.mVelocityX;
					const int x = roundToInt(thrown.mX);
					if (isSolidAt(x, roundToInt(thrown.mY) - 8))
						thrown.mVelocityX = -thrown.mVelocityX;		// A wall
					for (int k = 0; k < 6 && isSolidAt(x, roundToInt(thrown.mY) + 7); ++k)
						thrown.mY -= 1.0f;
					for (int k = 0; k < 6 && !isSolidAt(x, roundToInt(thrown.mY) + 8); ++k)
						thrown.mY += 1.0f;
					if (!isSolidAt(x, roundToInt(thrown.mY) + 8))
						thrown.mOnGround = false;		// Off a ledge
				}

				if (thrown.mItem == Item::BOMB ? (thrown.mAge > BOMB_FRAMES) : (thrown.mAge > GROUND_FRAMES))
				{
					if (thrown.mItem == Item::BOMB)
						explode(thrown);
					thrown.mActive = false;
					return;
				}

				// The touch: about the item's size plus the character's
				const int dx = roundToInt(thrown.mX) - characterX;
				const int dy = roundToInt(thrown.mY) - characterY;
				if (thrown.mAge < 10 || std::abs(dx) > 15 || std::abs(dy) > 24 || !isCharacterFree())
					return;
				switch (thrown.mItem)
				{
					case Item::BOMB:
						explode(thrown);
						logItem(Item::BOMB);
						if (!isUnbeatable())
							hurtNow(dx > 0);
						break;

					case Item::BANANA:
						if (slip())
						{
							thrown.mActive = false;
							logItem(Item::BANANA);
						}
						break;

					case Item::SPRING:
						if (thrown.mOnGround)
						{
							bounceUp();
							logItem(Item::SPRING);
							thrown.mUsed = 1;
						}
						break;

					case Item::SLOW_SHOES:
					case Item::FAST_SHOES:
						giveShoes(thrown.mItem == Item::FAST_SHOES);
						playSound(SFX_SHOES);
						logItem(thrown.mItem);
						thrown.mActive = false;
						break;
				}
			}

			int getItemSprite(Item item, int age)
			{
				switch (item)
				{
					case Item::BANANA:		return BANANA;
					case Item::SPRING:		return SPRING;
					case Item::SLOW_SHOES:	return SHOES_SLOW;
					case Item::FAST_SHOES:	return SHOES_FAST;
					default:				return BOMB_FIRST + (age / 5) % 8;
				}
			}

			void drawAt(int spriteId, int x, int y, bool mirrored, uint16 renderQueue, float alpha = 1.0f)
			{
				const uint64 key = gKeys[spriteId][mirrored ? 1 : 0];
				if (key != 0)
					RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(x, y), 0, 0, renderQueue, Color(1.0f, 1.0f, 1.0f, alpha));
			}

			inline int getHoverBob()  { return roundToInt(std::sin((float)gAge * 0.06f) * 4.0f); }
		}

		void clear()
		{
			gState = State::AWAY;
			gTimer = (5 + (int)random(4)) * 60;
			gHurt = 0;
			gSlipping = 0;
			for (Thrown& thrown : gThrown)
				thrown.mActive = false;
		}

		void update(bool bossFight)
		{
			EmulatorInterface& emulatorInterface = emu();
			const int characterX = emulatorInterface.readMemory16(0xffffb010);
			const int characterY = emulatorInterface.readMemory16(0xffffb014);
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int cameraY = emulatorInterface.readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			++gAge;
			updateSlipping();

			for (Thrown& thrown : gThrown)
			{
				if (thrown.mActive)
					updateThrown(thrown, characterX, characterY);
			}

			if (bossFight && gState != State::AWAY)
				gState = State::LEAVE;		// He has a machine of his own to look after
			if (gHurt > 0)
				--gHurt;

			const float characterScreenX = (float)(characterX - cameraX);
			switch (gState)
			{
				case State::AWAY:
				{
					if ((gAge % 4) == 0)
						prepareNextSprite();
					if (bossFight || !isCharacterFree() || --gTimer > 0)
						break;
					while (prepareNextSprite()) {}
					gSide = (random(2) == 0) ? 1 : -1;
					gScreenX = (gSide > 0) ? (float)(screenWidth + 48) : -48.0f;
					gScreenY = 20.0f;
					gThrowsLeft = 4 + (int)random(3);
					gTimer = THROW_EVERY;
					gNextItem = pickItem();
					gState = State::FLY_IN;
					break;
				}

				case State::FLY_IN:
				case State::HOVER:
				{
					// Ahead of the character or behind, changing sides now and then
					const float targetX = clamp(characterScreenX + (float)gSide * 90.0f, 40.0f, (float)screenWidth - 40.0f);
					gScreenX += clamp((targetX - gScreenX) * 0.05f, -3.5f, 3.5f);
					gScreenY += clamp(((float)HOVER_Y - gScreenY) * 0.05f, -2.0f, 2.0f);
					gState = (std::fabs(targetX - gScreenX) < 24.0f) ? State::HOVER : gState;
					if (gState == State::HOVER && --gTimer <= 0)
					{
						throwItem(characterX, characterY, gScreenX + (float)cameraX, gScreenY + (float)(cameraY + 24 + getHoverBob()));
						gNextItem = pickItem();
						gTimer = THROW_EVERY;
						if (random(3) == 0)
							gSide = -gSide;
						if (--gThrowsLeft <= 0)
							gState = State::LEAVE;
					}

					// Jumped into: that's it for this time
					const int dx = roundToInt(gScreenX) + cameraX - characterX;
					const int dy = roundToInt(gScreenY) + getHoverBob() + cameraY - characterY;
					if (std::abs(dx) < 34 && std::abs(dy) < 30 && isCharacterFree() && ((emulatorInterface.readMemory8(0xffffb02a) & 0x04) != 0 || emulatorInterface.readMemory8(0xffffb02f) == 1 || isUnbeatable()))
					{
						gHurt = 60;
						gState = State::LEAVE;
						playSound(SFX_HIT);
						// The character bounces off
						const int velocityY = (int16)emulatorInterface.readMemory16(0xffffb01a);
						emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)((dy > 0) ? -std::max(std::abs(velocityY), 0x400) : 0x200));
						emulatorInterface.writeMemory16(0xffffb018, (uint16)(-(int16)emulatorInterface.readMemory16(0xffffb018)));
						// Off he goes, and drops something nice in his hurry
						gNextItem = Item::FAST_SHOES;
						throwItem(characterX, characterY, gScreenX + (float)cameraX, gScreenY + (float)(cameraY + 24));
						RMX_LOG_INFO("Robotnik's raid: hit him");
					}
					break;
				}

				case State::LEAVE:
				{
					gScreenX += (gSide > 0) ? 4.0f : -4.0f;
					gScreenY -= 1.2f;
					if (gScreenX < -60.0f || gScreenX > (float)screenWidth + 60.0f || gScreenY < -60.0f)
					{
						gState = State::AWAY;
						gTimer = (6 + (int)random(5)) * 60;
					}
					break;
				}
			}
			gFacingRight = (gState == State::LEAVE) ? (gSide > 0) : (gScreenX < characterScreenX);
		}

		void updateItems()
		{
			const int characterX = emu().readMemory16(0xffffb010);
			const int characterY = emu().readMemory16(0xffffb014);
			if ((++gAge % 4) == 0)
				prepareNextSprite();
			updateSlipping();
			for (Thrown& thrown : gThrown)
			{
				if (thrown.mActive)
					updateThrown(thrown, characterX, characterY);
			}
		}

		void throwRandomItem(int x, int y)
		{
			while (prepareNextSprite()) {}		// Usually, they are there already
			gNextItem = pickItem();
			throwItem(emu().readMemory16(0xffffb010), emu().readMemory16(0xffffb014), (float)(emu().readMemory16(0xffffee80) + x), (float)(emu().readMemory16(0xffffee84) + y));
		}

		void draw()
		{
			if (gSpritesReady == 0)
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = emu().readMemory16(0xffffee84);
			for (const Thrown& thrown : gThrown)
			{
				if (!thrown.mActive)
					continue;
				// Blinking before it goes
				const int left = ((thrown.mItem == Item::BOMB) ? BOMB_FRAMES : GROUND_FRAMES) - thrown.mAge;
				if (thrown.mUsed == 0 && left < 60 && (left & 4) != 0)
					continue;
				const int sprite = (thrown.mUsed > 0) ? (int)SPRING_UP : getItemSprite(thrown.mItem, thrown.mAge);
				drawAt(sprite, roundToInt(thrown.mX) - cameraX, roundToInt(thrown.mY) - cameraY, thrown.mVelocityX > 0.0f, 0x9e10);
			}
			if (gState != State::AWAY)
			{
				const int x = roundToInt(gScreenX);
				const int y = roundToInt(gScreenY) + getHoverBob();
				if (gState == State::HOVER && gTimer < HOLD_FRAMES)
					drawAt(getItemSprite(gNextItem, gAge), x, y + 24, false, 0x9e11);
				const bool talking = (gState != State::LEAVE) && ((gAge / 6) & 1) != 0;		// Laughing
				drawAt((gHurt > 0) ? ROBOTNIK_HURT : talking ? ROBOTNIK_TALK2 : ROBOTNIK_TALK1, x, y, gFacingRight, 0x9e12);
			}
		}

		void prepareRobotnik()
		{
			const int NEEDED = (ROBOTNIK_HURT + 1) * 2;
			if (gSpritesReady < NEEDED || !SpriteCollection::instance().hasSprite(gKeys[0][0]))
				prepareNextSprite();
		}

		void drawRobotnik(int face, int x, int y, bool facingRight, float alpha, const Vec2f& scale, const Color& tint)
		{
			const uint64 key = gKeys[ROBOTNIK_TALK1 + face][facingRight ? 1 : 0];
			if (key != 0)
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(x, y), 0, 0, 0x9e12, Color(tint.r, tint.g, tint.b, alpha), 0.0f, scale);
		}

		bool paintRobotnik(int face, bool facingRight, Bitmap& outBitmap, Vec2i& outOrigin)
		{
			return romsprites::draw(SPRITES[ROBOTNIK_TALK1 + face], facingRight, outBitmap, &outOrigin);
		}

		void Visitor::update(float targetAlpha, const Vec2f* target, float height)
		{
			prepareRobotnik();
			const float characterX = (float)emu().readMemory16(0xffffb010);
			const float characterY = (float)emu().readMemory16(0xffffb014);
			const bool facingLeft = (emu().readMemory8(0xffffb02a) & 0x01) != 0;
			float targetX = (nullptr != target) ? target->x : (characterX + (facingLeft ? 72.0f : -72.0f));
			if (nullptr == target)
			{
				// Not out of the picture at the start or the end of a level
				const float left = (float)emu().readMemory16(0xffffee80);
				const float right = left + (float)VideoOut::instance().getScreenWidth();
				if (targetX < left + 30.0f && characterX >= left)
					targetX = characterX + 72.0f;
				else if (targetX > right - 30.0f && characterX <= right)
					targetX = characterX - 72.0f;
			}
			const float targetY = (nullptr != target) ? target->y : (characterY - height);
			if (++mAge == 1 || std::fabs(targetX - mX) > 420.0f || std::fabs(targetY - mY) > 320.0f)
			{
				// Out of the screen, on the side they're coming from
				mX = characterX + (facingLeft ? 300.0f : -300.0f);
				mY = targetY;
			}
			mX += clamp((targetX - mX) * 0.04f, -11.0f, 11.0f);
			mY += clamp((targetY - mY) * 0.05f, -9.0f, 9.0f);
			if (std::fabs(characterX - mX) > 8.0f)
				mFacingRight = (characterX > mX);
			mAlpha += clamp(targetAlpha - mAlpha, -0.02f, 0.02f);
		}

		void Visitor::draw() const
		{
			if (mAlpha <= 0.0f)
				return;
			const int x = roundToInt(mX) - emu().readMemory16(0xffffee80);
			const int y = roundToInt(mY + std::sin((float)mAge * 0.06f) * 4.0f) - emu().readMemory16(0xffffee84);
			// He just looks at first. Then it's too funny
			const int laugh = (mAge < mLaughAfter) ? -1 : ((mAge - mLaughAfter) % 270);
			if (laugh >= 0 && laugh < LAUGH_FRAMES)
				drawLaughing(laugh, x, y, mFacingRight, mAlpha);
			else
				drawRobotnik(0, x, y, mFacingRight, mAlpha);
		}

		void Visitor::drawLaughing(int time, int x, int y, bool facingRight, float alpha, float scale)
		{
			// Three "Ho"s, with a hop each: stretched on the way up, squashed when he comes down, and shaking all the while
			Vec2f size(scale, scale);
			const int phase = time % 24;
			if (time < 72 && phase < 12)
			{
				y -= roundToInt(std::sin((float)phase / 12.0f * 3.1416f) * 5.0f * scale);
				size = Vec2f(scale * 0.97f, scale * 1.06f);
			}
			else if (time < 72 && phase < 17)
			{
				size = Vec2f(scale * 1.07f, scale * 0.93f);
			}
			x += ((time * 2 / 5) & 1) ? 1 : -1;
			drawRobotnik((time / 5) & 1, x, y, facingRight, alpha, size);

			// "HA!"
			static uint64 key = 0;
			if (key == 0 || !SpriteCollection::instance().hasSprite(key))
			{
				static const char* const SHAPE[9] =
				{
					"KKKKKKKKKKKKKKKK",
					"KWWKWWKKWWWKKWWK",
					"KWWKWWKWWKWWKWWK",
					"KWWWWWKWWKWWKWWK",
					"KWWWWWKWWWWWKWWK",
					"KWWKWWKWWKWWKKKK",
					"KWWKWWKWWKWWKWWK",
					"KWWKWWKWWKWWKWWK",
					"KKKKKKKKKKKKKKKK"
				};
				key = rmx::getMurmur2_64(String("n3ds_robotnik_ha"));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				bitmap.create(16, 9, 0);
				for (int row = 0; row < 9; ++row)
				{
					for (int column = 0; column < 16; ++column)
						bitmap.setPixel(column, row, (SHAPE[row][column] == 'K') ? 0xff101018 : (row < 4) ? 0xffffffff : 0xff60e8ff);
				}
				sprite.mOffset = Vec2i(-8, -4);
				++item.mChangeCounter;
			}
			for (int k = 0; k < 3; ++k)
			{
				const int age = time - k * 24;
				if (age < 0 || age > 34)
					continue;
				const int side = ((k & 1) != 0) ? -1 : 1;
				const float fade = saturate((float)(34 - age) / 12.0f);
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(x + side * roundToInt((float)(16 + age / 3) * scale), y - roundToInt((float)(40 + age) * scale)), 0, 0, 0x9e13, Color(1.0f, 1.0f, 1.0f, alpha * fade), 0.0f, scale);
			}
		}

		bool isSolid(int x, int y)				{ return isSolidAt(x, y); }
		bool isSolidForAnyone(int x, int y)		{ return isSolidAt(x, y, 0xfffff7b4) || isSolidAt(x, y, 0xfffff7b8); }
		bool isBlockSolid(int x, int y)			{ return isAnythingSolidAt(x, y); }
		bool isReachable(int fromX, int fromY, int toX, int toY)	{ return findWay(fromX, fromY, toX, toY); }
		bool isHiddenByLevel(int x, int top, int bottom)	{ return isCovered(x, top, bottom); }
		void hurtCharacter(bool fromRight)		{ hurtNow(fromRight); }
		void spawnExplosion(int x, int y)		{ explodeAt(x, y); }
		void bounceCharacter()					{ bounceUp(); }
		void giveSpeedShoes(bool fast)			{ giveShoes(fast); }
	}
}

#endif
