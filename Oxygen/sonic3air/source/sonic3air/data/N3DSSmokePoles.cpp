/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Toxomisters in any act (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSSmokePoles.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/input/ControlsIn.h"
#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace smokepoles
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			// How they are in Lava Reef: see lrz_toxomister.lemon. Art at 0x16f7e6 in VRAM 0xac40, mappings at 0x09008e
			const uint32 LAVA_REEF_COLORS = 0x0a967c;
			constexpr RomSprite puffSprite(uint8 frame)
			{
				return { { { ArtLoad::Type::KOSINSKI_MODULED, 0x16f7e6, 0xac40 } }, LAVA_REEF_COLORS, { { 0x09008e, 0xa562, frame, 0, 0, 0x280 } } };
			}
			const int NUM_PUFFS = 6;
			enum SpriteId { POLE_LEFT = 0, POLE_RIGHT, FIRST_PUFF, NUM_SPRITES = FIRST_PUFF + NUM_PUFFS };
			const RomSprite SPRITES[NUM_SPRITES] =
			{
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x16f7e6, 0xac40 } }, LAVA_REEF_COLORS, { { 0x09008e, 0xa562, 1, 0, 0, 0x280 }, { 0x09008e, 0xa562, 0, 0, 0x18, 0x280 } } },
				{ { { ArtLoad::Type::KOSINSKI_MODULED, 0x16f7e6, 0xac40 } }, LAVA_REEF_COLORS, { { 0x09008e, 0xa562, 1, 0, 0, 0x280 }, { 0x09008e, 0xa562, 0, 0, 0x18, 0x280 } } },
				puffSprite(2), puffSprite(3), puffSprite(4), puffSprite(5), puffSprite(6), puffSprite(7)
			};

			const int MAX_POLES = 3;
			const int POLE_HEIGHT = 40;				// From the middle of its head down to the ground
			const int POLE_DISTANCE = 190;			// Between two of them
			const int TRY_EVERY = 24;
			const int HANGING_FRAMES = 0x6f;		// The smoke in front of the pole, then it sinks
			const int LYING_FRAMES = 0x7f;
			const int NEXT_SMOKE_FRAMES = 50;
			const int PINCH_FRAMES = 60;			// A ring gone this often
			const int MERCY_FRAMES = 170;			// Without a ring, there's more time to shake it off than in Lava Reef
			const int SHAKES = 5;					// To the left and right this many times, quickly
			const int FREE_FRAMES = 90;				// It can't catch anybody again right away
			const uint8 SFX_SMOKE = 0x97;
			const uint8 SFX_PINCH = 0x33;
			const uint8 SFX_POP = 0x3d;

			enum class Smoke : uint8 { NONE, HANGING, SINKING, LYING };

			struct Pole
			{
				bool mActive = false;
				int mX = 0, mY = 0;					// The middle of its head
				bool mFacingRight = false;
				Smoke mSmoke = Smoke::NONE;
				float mSmokeX = 0.0f, mSmokeY = 0.0f;
				int mTimer = 0;
				int mSmokeAge = 0;
			};

			Pole gPoles[MAX_POLES];
			int gTryTimer = TRY_EVERY;
			int gAnimation = 0;
			bool gCaught = false;
			int gCaughtFrames = 0;
			int gMercy = 0;
			int gShakes = 0;
			int gLastDirection = 0;
			int gFreeTime = 0;
			int gFading = 0;						// The smoke going up after letting go
			float gFadingX = 0.0f, gFadingY = 0.0f;
			uint64 gKeys[NUM_SPRITES] = {};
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

			// One per frame, at the start of the act
			bool prepareNextSprite()
			{
				if (gSpritesReady > 0 && gKeys[0] != 0 && !SpriteCollection::instance().hasSprite(gKeys[0]))
					gSpritesReady = 0;		// The sprites were cleared, e.g. as other mods got loaded
				if (gSpritesReady >= NUM_SPRITES)
					return false;
				const int k = gSpritesReady++;
				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_smokepoles_%02d", k));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Vec2i origin;
				gKeys[k] = 0;
				if (!romsprites::draw(SPRITES[k], k == POLE_RIGHT, sprite.accessBitmap(), &origin))
				{
					RMX_LOG_INFO("Smoke poles: sprite " << k << " could not be drawn from the ROM");
					return true;
				}
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
				gKeys[k] = key;
				return true;
			}

			// Level ground with room for a pole on it; the closest to the height the character is at
			bool findGround(int x, int characterX, int height, int& outY)
			{
				for (int k = 0; k < 24; ++k)
				{
					const int start = height + ((k & 1) ? -1 : 1) * ((k + 1) / 2) * 16;
					if (start < POLE_HEIGHT + 24 || robotnikraid::isSolid(x, start) || !robotnikraid::isSolid(x, start + 16))
						continue;
					int ground = start + 1;
					while (!robotnikraid::isSolid(x, ground))
						++ground;
					bool good = true;
					for (int side = -16; side <= 16 && good; side += 8)
					{
						good = (std::abs(side) > 12 || robotnikraid::isSolid(x + side, ground + 3)) && !robotnikraid::isSolidForAnyone(x + side, ground - 5);
						for (int up = 12; up <= POLE_HEIGHT + 20 && good; up += 8)
							good = !robotnikraid::isSolidForAnyone(x + side, ground - up);
					}
					// Thick ground is often hollow inside: it has to be somewhere the character can get to, and be seen
					if (good && !robotnikraid::isHiddenByLevel(x, ground - POLE_HEIGHT - 12, ground) && robotnikraid::isReachable(characterX, height, x, ground - 24))
					{
						outY = ground;
						return true;
					}
				}
				return false;
			}

			void placePole(int characterX, int characterY, int cameraX, int screenWidth)
			{
				// Just outside of the screen, mostly where the character is heading
				Pole* free = nullptr;
				for (Pole& pole : gPoles)
				{
					if (!pole.mActive)
						free = &pole;
				}
				if (nullptr == free)
					return;
				const int speed = (int16)emu().readMemory16(0xffffb018);
				const bool toTheLeft = (std::abs(speed) >= 0x100) ? (speed < 0) : ((emu().readMemory8(0xffffb02a) & 0x01) != 0);
				const bool left = (random(10) < 8) == toTheLeft;
				const int x = left ? (cameraX - 32 - (int)random(80)) : (cameraX + screenWidth + 32 + (int)random(80));
				for (const Pole& pole : gPoles)
				{
					if (pole.mActive && std::abs(pole.mX - x) < POLE_DISTANCE)
						return;
				}
				int ground = 0;
				if (!findGround(x, characterX, characterY, ground))
					return;
				*free = Pole();
				free->mActive = true;
				free->mX = x;
				free->mY = ground - POLE_HEIGHT;
				free->mFacingRight = (characterX > x);
				free->mTimer = 20;
				RMX_LOG_INFO("Smoke poles: one at " << free->mX << "," << free->mY);
			}

			void letGo(bool popped)
			{
				EmulatorInterface& emulatorInterface = emu();
				gCaught = false;
				gFreeTime = FREE_FRAMES;
				gFading = 1;
				gFadingX = (float)emulatorInterface.readMemory16(0xffffb010);
				gFadingY = (float)emulatorInterface.readMemory16(0xffffb014);
				if (popped)
					playSound(SFX_POP);
			}

			// Slow as in syrup, and a ring gone each second. Shaking it off works as in Lava Reef
			bool updateCaught()
			{
				EmulatorInterface& emulatorInterface = emu();
				const bool blinking = emulatorInterface.readMemory8(0xffffb034) != 0;
				if (emulatorInterface.readMemory8(0xffffb005) != 0x02 || emulatorInterface.readMemory8(0xffffb02e) != 0 || emulatorInterface.readMemory8(0xffffb020) == 0x09 ||
					emulatorInterface.readMemory8(0xfffffe19) != 0 || blinking || fairplay::isInLoop())
				{
					letGo(false);		// Spindashing blows it away as well
					return false;
				}

				const uint16 input = ControlsIn::instance().getGamepad(0).mCurrentInput;
				const int direction = (input & (uint16)ControlsIn::Button::LEFT) ? -1 : (input & (uint16)ControlsIn::Button::RIGHT) ? 1 : 0;
				if (direction != 0 && direction != gLastDirection)
				{
					gLastDirection = direction;
					if (++gShakes >= SHAKES)
					{
						RMX_LOG_INFO("Smoke poles: shaken off");
						letGo(true);
						return false;
					}
				}

				const int velocityX = (int16)emulatorInterface.readMemory16(0xffffb018);
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(velocityX - velocityX / 8));
				const uint32 other = (emulatorInterface.readMemory8(0xffffb02a) & 0x02) ? 0xffffb01a : 0xffffb01c;
				const int velocity = (int16)emulatorInterface.readMemory16(other);
				emulatorInterface.writeMemory16(other, (uint16)(int16)(velocity - velocity / 8));

				const int rings = emulatorInterface.readMemory16(0xfffffe20);
				if (rings > 0)
				{
					gMercy = 0;
				}
				else if (++gMercy >= MERCY_FRAMES)
				{
					RMX_LOG_INFO("Smoke poles: no ring left to pinch");
					letGo(false);
					return true;
				}
				if ((++gCaughtFrames % PINCH_FRAMES) == 0)
				{
					gShakes = std::max(gShakes - 1, 0);		// Not quick enough
					if (rings == 0)
						return false;
					emulatorInterface.writeMemory16(0xfffffe20, (uint16)(rings - 1));
					emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
					playSound(SFX_PINCH);
				}
				return false;
			}

			void updateSmoke(Pole& pole, bool quiet, bool isNear)
			{
				++pole.mSmokeAge;
				switch (pole.mSmoke)
				{
					case Smoke::NONE:
						if (--pole.mTimer <= 0 && !quiet && isNear)
						{
							pole.mSmoke = Smoke::HANGING;
							pole.mSmokeX = (float)(pole.mX + (pole.mFacingRight ? 12 : -12));
							pole.mSmokeY = (float)(pole.mY + 8);
							pole.mSmokeAge = 0;
							pole.mTimer = HANGING_FRAMES;
							playSound(SFX_SMOKE);
						}
						break;

					case Smoke::HANGING:
						if (--pole.mTimer <= 0)
							pole.mSmoke = Smoke::SINKING;
						break;

					case Smoke::SINKING:
						pole.mSmokeY += 0.25f;
						if (pole.mSmokeY >= (float)(pole.mY + POLE_HEIGHT - 12))
						{
							pole.mSmoke = Smoke::LYING;
							pole.mTimer = LYING_FRAMES;
						}
						break;

					case Smoke::LYING:
						if (--pole.mTimer <= 0)
						{
							gFading = 1;
							gFadingX = pole.mSmokeX;
							gFadingY = pole.mSmokeY;
							pole.mSmoke = Smoke::NONE;
							pole.mTimer = NEXT_SMOKE_FRAMES;
						}
						break;
				}
			}

			void drawPuffs(int x, int y, int age, int fading)
			{
				// Seven puffs, each coming up a bit after the other one. The game lets them flicker to look see-through; here they are
				static const int8 PLACES[7][2] = { { -12, 4 }, { 12, 4 }, { -8, -4 }, { 8, -4 }, { 0, -4 }, { -4, 4 }, { 4, 4 } };
				SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
				const float alpha = (fading > 0) ? 0.6f * (1.0f - (float)fading / 40.0f) : 0.6f;
				for (int k = 0; k < 7; ++k)
				{
					const int grown = age - (6 - k) * 8;
					if (grown < 0 && fading == 0)
						continue;
					const int size = (fading > 0) ? clamp(5 - fading / 8, 0, 5) : (grown < 40) ? (grown / 7) : (3 + ((gAnimation / 7 + k * 3) % 5) * ((gAnimation / 7 + k) % 2) / 2);
					const uint64 key = gKeys[FIRST_PUFF + clamp(size, 0, NUM_PUFFS - 1)];
					const int spread = (fading > 0) ? PLACES[k][0] * fading / 20 : 0;
					if (key != 0)
						spriteManager.drawCustomSprite(key, Vec2i(x + PLACES[k][0] + spread, y + PLACES[k][1] - fading), 0, 0, 0x9e20, Color(1.0f, 1.0f, 1.0f, alpha));
				}
			}
		}

		void clear()
		{
			for (Pole& pole : gPoles)
				pole.mActive = false;
			gTryTimer = TRY_EVERY;
			gCaught = false;
			gFreeTime = 0;
			gFading = 0;
		}

		bool isCaught()  { return gCaught; }

		bool update(bool quiet)
		{
			++gAnimation;
			if (prepareNextSprite())
				return false;

			EmulatorInterface& emulatorInterface = emu();
			const int characterX = emulatorInterface.readMemory16(0xffffb010);
			const int characterY = emulatorInterface.readMemory16(0xffffb014);
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			if (gFreeTime > 0)
				--gFreeTime;
			if (gFading > 0 && ++gFading >= 40)
				gFading = 0;

			if (!quiet && --gTryTimer <= 0)
			{
				gTryTimer = TRY_EVERY;
				if (!fairplay::isWaiting())
					placePole(characterX, characterY, cameraX, screenWidth);
			}

			const bool unbeatable = emulatorInterface.readMemory8(0xffffb034) != 0 || (emulatorInterface.readMemory8(0xffffb02b) & 0x02) != 0 || emulatorInterface.readMemory8(0xfffffe19) != 0;		// Blinking, invincible, super
			const uint8 state = emulatorInterface.readMemory8(0xffffb020);
			const bool curledUp = (state == 0x02 || state == 0x09 || (emulatorInterface.readMemory8(0xffffb02a) & 0x04) != 0);
			const bool isFree = emulatorInterface.readMemory8(0xffffb005) == 0x02 && emulatorInterface.readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop() && !fairplay::isWaiting();
			for (Pole& pole : gPoles)
			{
				if (!pole.mActive)
					continue;
				const bool outOfSight = (pole.mX < cameraX - 40 || pole.mX > cameraX + screenWidth + 40 || std::abs(pole.mY - characterY) > 170);
				if (pole.mX < cameraX - 260 || pole.mX > cameraX + screenWidth + 260 || std::abs(pole.mY - characterY) > 320 || quiet)
				{
					if (!outOfSight)
						robotnikraid::spawnExplosion(pole.mX, pole.mY);		// A boss or the end of the act: none stays around that can't be touched
					pole.mActive = false;
					continue;
				}
				if (pole.mSmoke == Smoke::NONE)
					pole.mFacingRight = (characterX > pole.mX);
				updateSmoke(pole, gCaught, !outOfSight);

				if (!isFree)
					continue;
				// Its head hurts, the rest of the pole holds on to who walks into it; rolling breaks it anywhere
				const bool bubble = (emulatorInterface.readMemory8(0xffffb02b) & 0x40) != 0;
				const int distanceX = std::abs(characterX - pole.mX);
				const int below = characterY - pole.mY;
				const bool atHead = (distanceX <= (curledUp ? 17 : 13) && std::abs(below) <= (curledUp ? 26 : 17));
				const bool atPole = (distanceX <= (curledUp ? 17 : 10) && below > 0 && below <= POLE_HEIGHT);
				const bool breaking = curledUp || bubble || (unbeatable && emulatorInterface.readMemory8(0xffffb034) == 0);
				if (atHead || (atPole && breaking))
				{
					if (breaking)
					{
						robotnikraid::spawnExplosion(pole.mX, pole.mY);
						if (emulatorInterface.readMemory8(0xffffb02a) & 0x02)
						{
							const int velocityY = (int16)emulatorInterface.readMemory16(0xffffb01a);
							if (velocityY > 0)
								emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)-velocityY);		// Off its head, like with any other badnik
						}
						pole.mActive = false;
						RMX_LOG_INFO("Smoke poles: one less");
						continue;
					}
					if (!unbeatable)
					{
						robotnikraid::hurtCharacter(pole.mX > characterX);
						return false;
					}
				}
				const bool inSmoke = (pole.mSmoke != Smoke::NONE && pole.mSmokeAge > 40 && std::abs((float)characterX - pole.mSmokeX) <= 20.0f && std::abs((float)characterY - pole.mSmokeY) <= 28.0f);
				if ((inSmoke || atPole) && !gCaught && gFreeTime == 0 && !unbeatable && !breaking)
				{
					RMX_LOG_INFO("Smoke poles: got the character" << (inSmoke ? "" : " at the pole"));
					if (!inSmoke)
						playSound(SFX_SMOKE);
					gCaught = true;
					gCaughtFrames = 0;
					gMercy = 0;
					gShakes = 0;
					gLastDirection = 0;
					pole.mSmoke = Smoke::NONE;
					pole.mTimer = 150;
				}
			}
			return gCaught && updateCaught();
		}

		void draw()
		{
			EmulatorInterface& emulatorInterface = emu();
			const int cameraX = emulatorInterface.readMemory16(0xffffee80);
			const int cameraY = emulatorInterface.readMemory16(0xffffee84);
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			for (const Pole& pole : gPoles)
			{
				if (!pole.mActive)
					continue;
				const uint64 key = gKeys[pole.mFacingRight ? POLE_RIGHT : POLE_LEFT];
				if (key != 0)
					spriteManager.drawCustomSprite(key, Vec2i(pole.mX - cameraX, pole.mY - cameraY), 0, 0, 0x9d00);
				if (pole.mSmoke != Smoke::NONE)
					drawPuffs(roundToInt(pole.mSmokeX) - cameraX, roundToInt(pole.mSmokeY) - cameraY, pole.mSmokeAge, 0);
			}
			if (gCaught)
				drawPuffs(emulatorInterface.readMemory16(0xffffb010) - cameraX, emulatorInterface.readMemory16(0xffffb014) - cameraY, 200, 0);
			if (gFading > 0)
				drawPuffs(roundToInt(gFadingX) - cameraX, roundToInt(gFadingY) - cameraY, 200, gFading);
		}
	}
}

#endif
