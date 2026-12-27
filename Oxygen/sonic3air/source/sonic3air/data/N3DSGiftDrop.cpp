/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: gifts from friends nearby (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSGiftDrop.h"
#include "sonic3air/data/N3DSBossFight.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSFestival.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSGearSounds.h"
#include "sonic3air/data/N3DSPartner.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/Game.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSShop.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace giftdrop
	{
		namespace
		{
			using ArtLoad = romsprites::ArtLoad;
			using RomSprite = romsprites::RomSprite;

			// The Tornado with Tails, from the flight to Angel Island (intro_sonic.lemon), and its propeller
			constexpr RomSprite planeSprite(uint8 propellerFrame)
			{
				return { { { ArtLoad::Type::KOSINSKI_MODULED, 0x382624, 0xa520 } }, 0x069e80, { { 0x364470, 0x0529, propellerFrame, 56, 4, 0x200 }, { 0x364470, 0x0529, 0, 0, 0, 0x280 } } };
			}
			const int NUM_PLANES = 4;
			const RomSprite PLANES[NUM_PLANES] = { planeSprite(1), planeSprite(2), planeSprite(3), planeSprite(4) };

			// R and r light and dark red, W and w white and gray, K the outline
			const char* const PARACHUTE[] =
			{
				".........KKKKKK.........",
				"......KKKRRWWRRKKK......",
				"....KKRRRRWWWWRRRRKK....",
				"...KRRRRRRWWWWRRRRRrK...",
				"..KRRRRRRWWWWWWRRRRRrK..",
				".KWRRRRRRWWWWWWRRRRRrwK.",
				".KWWRRRRRWWWWWWRRRRrwwK.",
				"KWWWWRRRRWWWWWWRRRrwwwwK",
				"KWWWKKKRRWWWWWWRRKKKwwwK",
				"KKKK...KKKWWWWKKK...KKKK",
				".K.....K..KKKK..K.....K.",
				"..K.....K......K.....K..",
				"...K....K......K....K...",
				"....K....K....K....K....",
				".....K...K....K...K.....",
				"......K...K..K...K......",
				".......K..K..K..K.......",
				"........K.K..K.K........",
			};
			const int PARACHUTE_WIDTH = 24;
			const int PARACHUTE_HEIGHT = 18;

			struct Gift
			{
				uint8 mKind = 0;
				std::string mFrom;
			};
			enum class State { AWAY, PLANE, FALLING };

			const size_t MAX_GIFTS = 6;
			const float PLANE_Y = 36.0f;
			const int RINGS = 10;
			const int PARTNER_FRAMES = 3 * 60 * 60;
			const uint8 SFX_RING = 0x33;
			const uint8 SFX_THROW = 0x51;

			std::vector<Gift> gGifts;			// The first one is the one on its way
			State gState = State::AWAY;
			int gWait = 0;						// Frames until the plane may come
			int gAge = 0;
			bool gDropped = false;				// The gift is on its way down
			bool gDropDone = false;				// One per flight
			float gPlaneX = 0.0f;				// On the screen
			float gGiftX = 0.0f;				// In the level
			float gGiftY = 0.0f;
			float gVelocityX = 0.0f;
			float gVelocityY = 0.0f;
			int gGiftAge = 0;
			bool gAllowed = false;
			bool gVisible = false;				// The game is in a state to draw in
			uint64 gPlaneKeys[NUM_PLANES] = {};
			uint64 gParachuteKey = 0;
			int gPrepared = 0;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			// One sprite each time, so the game doesn't stutter; true when all of them are there
			bool prepareSprites()
			{
				if (gPrepared > 0 && !SpriteCollection::instance().hasSprite(gParachuteKey))
					gPrepared = 0;			// The sprites were cleared, e.g. as other mods got loaded
				if (gPrepared > NUM_PLANES)
					return true;

				const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_giftdrop_%d", gPrepared));
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				Bitmap& bitmap = sprite.accessBitmap();
				if (gPrepared == 0)
				{
					bitmap.create(PARACHUTE_WIDTH, PARACHUTE_HEIGHT, 0);
					for (int y = 0; y < PARACHUTE_HEIGHT; ++y)
					{
						for (int x = 0; x < PARACHUTE_WIDTH; ++x)
						{
							const char letter = PARACHUTE[y][x];
							const uint32 color = (letter == 'K') ? 0xff201018 : (letter == 'R') ? 0xff4048f0 : (letter == 'r') ? 0xff3020b0 : (letter == 'W') ? 0xffffffff : (letter == 'w') ? 0xffd8c0b8 : 0;
							if (color != 0)
								bitmap.setPixel(x, y, color);
						}
					}
					sprite.mOffset = Vec2i(-PARACHUTE_WIDTH / 2, -PARACHUTE_HEIGHT);
					gParachuteKey = key;
				}
				else
				{
					Vec2i origin;
					if (romsprites::draw(PLANES[gPrepared - 1], false, bitmap, &origin))
					{
						sprite.mOffset = Vec2i(-origin.x, -origin.y);
						gPlaneKeys[gPrepared - 1] = key;
					}
					else
					{
						RMX_LOG_INFO("Gifts: the plane could not be drawn from the ROM");
						gPlaneKeys[gPrepared - 1] = 0;
					}
				}
				++item.mChangeCounter;
				++gPrepared;
				return false;
			}

			bool isCharacterFree()
			{
				return emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0;
			}

			void giveRings()
			{
				// Like for the bonus box
				const uint16 rings = emu().readMemory16(0xfffffe20);			// ring_counter
				const uint16 totalRings = emu().readMemory16(0xfffffec8);		// player.total_rings
				emu().writeMemory16(0xfffffe20, (uint16)std::min(rings + RINGS, 999));
				emu().writeMemory16(0xfffffec8, (uint16)std::min(totalRings + RINGS, 999));
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x81);		// hud.dirty.rings
				playSound(SFX_RING);
			}

			void give()
			{
				const Gift gift = gGifts.front();
				gGifts.erase(gGifts.begin());
				if (gift.mKind == SURPRISE)
				{
					robotnikraid::spawnExplosion(emu().readMemory16(0xffffb010), emu().readMemory16(0xffffb014) - 16);
					if (!fairplay::isInLoop() && !isBossFight())
						robotnikraid::bounceCharacter();
					gearsounds::play(gearsounds::Sound::PRANK);
					RMX_LOG_INFO("Gifts: a surprise from " << gift.mFrom);
					gear::showNotice(gift.mFrom, "got you! That was no gift.");
					return;
				}
				if (gift.mKind == friends::GIFT_PARTNER)
				{
					const uint8 character = partner::pickCharacter();
					partner::start(character, PARTNER_FRAMES);
					gear::showNotice(gift.mFrom, "sent you " + partner::getName(character) + ", to help you out!");
					return;
				}
				bool shield = false;
				if (gift.mKind == friends::GIFT_SHIELD && (emu().readMemory8(0xffffb02b) & 0x71) == 0 && emu().readMemory8(0xfffffe19) == 0)		// None yet, and not super
				{
					const int kind = n3ds::shop::SHIELD_FIRE + (int)(svcGetSystemTick() >> 8) % (n3ds::shop::SHIELD_BUBBLE - n3ds::shop::SHIELD_FIRE + 1);
					shield = Game::instance().giveShield(kind);
					if (shield)
						playSound((kind == n3ds::shop::SHIELD_FIRE) ? 0x3e : (kind == n3ds::shop::SHIELD_LIGHTNING) ? 0x41 : 0x3f);
				}
				if (!shield)
					giveRings();
				RMX_LOG_INFO("Gifts: " << (shield ? "a shield" : "10 rings") << " from " << gift.mFrom);
				gear::showNotice(gift.mFrom, shield ? "sent you a shield!" : "sent you 10 rings!");
			}
		}

		void add(uint8 gift, const std::string& from)
		{
			if (gGifts.size() >= MAX_GIFTS)
				return;
			Gift newGift;
			newGift.mKind = gift;
			newGift.mFrom = from;
			gGifts.push_back(newGift);
			if (gState == State::AWAY)
				gWait = std::max(gWait, 60);
		}

		void preparePlane()
		{
			for (int k = 0; k <= NUM_PLANES + 1 && !prepareSprites(); ++k)
			{
			}
		}

		void drawPlane(const Vec2i& position, int age)
		{
			const uint64 key = gPlaneKeys[(age / 2) % NUM_PLANES];
			if (key != 0)
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, position, 0, 0, 0x9e10, Color::WHITE);
		}

		bool isWaiting()
		{
			return gAllowed && !gGifts.empty();		// Nothing has to wait for one that can't come here
		}

		void onControls(bool allowed)
		{
			gVisible = false;
			gAllowed = allowed;
			if (gGifts.empty() && gState == State::AWAY)
				return;

			// In an act that's running. Otherwise a gift on its way comes again later
			const bool inLevel = allowed && emu().readMemory8(0xfffff600) == 0x0c && (int8)emu().readMemory8(0xfffff711) > 0;		// global.level_started
			const uint8 state = emu().readMemory8(0xffffb005);
			if (!inLevel || (state != 0x02 && state != 0x04))		// Normal or hurt
			{
				gState = State::AWAY;
				gDropped = false;
				gWait = 200;
				return;
			}
			if (emu().readMemory16(0xfffff63a) != 0)				// global.game.paused
				return;
			gVisible = true;
			++gAge;

			const int characterX = emu().readMemory16(0xffffb010);
			const int characterY = emu().readMemory16(0xffffb014);
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = emu().readMemory16(0xffffee84);
			const float screenWidth = (float)VideoOut::instance().getScreenWidth();

			if (gState == State::AWAY)
			{
				const bool ready = prepareSprites();
				if (!isCharacterFree() || fairplay::isInLoop() || fairplay::isWaiting() || isBossFight())
				{
					gWait = std::max(gWait, 30);
					return;
				}
				if (--gWait > 0 || !ready || gGifts.empty())
					return;
				gState = State::PLANE;
				gPlaneX = -80.0f;
				gDropped = gDropDone = false;
			}

			if (gState == State::PLANE)
			{
				gPlaneX += 2.6f;
				if (!gDropDone && gPlaneX >= (float)(characterX - cameraX) + 34.0f && !gGifts.empty())
				{
					gDropped = gDropDone = true;
					gGiftX = gPlaneX - 14.0f + (float)cameraX;
					gGiftY = PLANE_Y + 34.0f + (float)cameraY;
					gVelocityX = 1.0f;
					gVelocityY = 0.0f;
					gGiftAge = 0;
					playSound(SFX_THROW);
				}
				if (gPlaneX > screenWidth + 80.0f)
					gState = gDropped ? State::FALLING : State::AWAY;
			}

			if (gDropped)
			{
				// Swinging down slowly at first, then faster and faster to wherever the character went
				++gGiftAge;
				const float dx = (float)characterX - gGiftX;
				const float dy = (float)characterY - gGiftY;
				const float hurry = std::max((float)(gGiftAge - 90) / 40.0f, 0.0f);
				const float limitX = 0.6f + hurry * 2.0f;
				const float limitY = 0.55f + hurry * 1.6f;
				gVelocityX += (clamp(dx * 0.06f, -limitX, limitX) - gVelocityX) * 0.12f;
				gVelocityY += (clamp(dy * 0.08f, -limitY, limitY) - gVelocityY) * 0.10f;
				gGiftX += gVelocityX;
				gGiftY += gVelocityY;
				if (gGiftAge > 600)			// E.g. in a level that goes round and round
				{
					gGiftX = (float)characterX;
					gGiftY = (float)characterY;
				}
				if (gGiftAge > 20 && std::abs(characterX - roundToInt(gGiftX)) < 20 && std::abs(characterY - roundToInt(gGiftY)) < 26 && isCharacterFree())
				{
					give();
					gDropped = false;
					if (gState == State::FALLING)
						gState = State::AWAY;
					gWait = 90;			// The next one, if there is one
				}
			}
		}

		void onPostFrame()
		{
			if (!gVisible || gState == State::AWAY)
				return;
			SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
			if (gState == State::PLANE)
			{
				const uint64 key = gPlaneKeys[(gAge / 2) % NUM_PLANES];
				if (key != 0)
					spriteManager.drawCustomSprite(key, Vec2i(roundToInt(gPlaneX), roundToInt(PLANE_Y + std::sin((float)gAge * 0.07f) * 3.0f)), 0, 0, 0x9e10, Color::WHITE);
			}
			if (gDropped)
			{
				const int x = roundToInt(gGiftX) - (int)emu().readMemory16(0xffffee80) + roundToInt(std::sin((float)gGiftAge * 0.08f) * 3.0f);
				const int y = roundToInt(gGiftY) - (int)emu().readMemory16(0xffffee84);
				spriteManager.drawCustomSprite(gParachuteKey, Vec2i(x, y - 7), 0, 0, 0x9e11, Color::WHITE);
				festival::drawPresent(gGifts.empty() ? 0 : (gGifts.front().mKind == friends::GIFT_SHIELD) ? 2 : (gGifts.front().mKind == friends::GIFT_PARTNER) ? 1 : 0, x, y);
			}
		}
	}
}

#endif
