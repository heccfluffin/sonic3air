/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Hey Ho, the Death Ball machine and Heat Arms in any act (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBossGuests.h"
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
	namespace bossguests
	{
		namespace
		{
			using romsprites::ArtLoad;

			// ----- Their sprites. See boss_mhz1.lemon, boss_lbz2_1.lemon and boss_lrz1.lemon -----

			enum HeyHoFrame { BREATHES, LIFTS = 4, AXE_OUT, FLIES, FLIES_ON, AXE_UP, AXE_BACK, TURNED, WOUND_UP, WOUND_UP_MORE, SWUNG, FROM_BEHIND, FROM_BEHIND_ON, FLAME, SLANTED_FLAME, NUM_HEY_HO };		// Four for breathing
			enum BowlerFrame { LAUNCHER, BALL, NUM_BOWLER };
			enum HeatFrame { REACHING, CLOSED = 4, HEAD, JOINT = 8, BULLET, NUM_HEAT };		// The hand closes in between, and the head spins
			const uint8 HEY_HO_FRAMES[NUM_HEY_HO] = { 0, 1, 2, 3, 20, 4, 5, 6, 7, 9, 12, 13, 15, 11, 16, 17, 22, 23 };
			const uint8 BOWLER_FRAMES[NUM_BOWLER] = { 0, 5 };
			const uint8 HEAT_FRAMES[NUM_HEAT] = { 1, 2, 3, 4, 5, 6, 7, 11, 8, 9 };

			struct Art
			{
				ArtLoad mLoad;
				uint32 mPalette;
				uint32 mMapping;
				uint16 mAttributes;
				const uint8* mFrames;
				int mCount;
			};
			const Art ARTS[(size_t)Kind::_NUM] =
			{
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x1680ca, 0x75a0 }, 0x075f28, 0x186168, 0xa3ad, HEY_HO_FRAMES, NUM_HEY_HO },
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x376542, 0x84a0 }, 0x0741fe, 0x360896, 0xa425, BOWLER_FRAMES, NUM_BOWLER },
				{ { ArtLoad::Type::KOSINSKI_MODULED, 0x16fcda, 0x7f60 }, 0x078e0a, 0x186ec8, 0xa3fb, HEAT_FRAMES, NUM_HEAT }
			};
			const int MAX_FRAMES = 18;
			uint64 gKeys[(size_t)Kind::_NUM][MAX_FRAMES][2] = {};		// As in the ROM (looking left), and mirrored

			const uint8 SFX_AXE = 0x51;
			const uint8 SFX_LANDS = 0x9b;
			const uint8 SFX_RUMBLE = 0x95;
			const uint8 SFX_GRAB = 0x4a;
			const uint8 SFX_AIMS = 0xab;
			const uint8 SFX_SHOT = 0x98;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_BREAKS = 0xb4;
			const uint8 SFX_RING = 0x33;

			// ----- What they do, and for how long -----

			enum HeyHoMove { COMES, WINDS_UP, SWINGS, KNOCKED, EXPLODES };
			enum BowlerMove { HOVERS, HOLDS, RESTS, REELS, BREAKS };
			enum HeatMove { ARMS, SEEKS, REACHES, CLOSES, FIST, SINKS, FALLS_APART };

			const float AXE_REACH = 44.0f;			// Where the character should be for it
			const int SWING_FROM = 2;
			const int SWING_TO = 9;
			const int SWING_TICKS = 18;
			const int KNOCKED_TICKS = 40;
			const int FLASH_TICKS = 32;
			const int EXPLODE_TICKS = 50;
			const float BOWLER_Y = 48.0f;			// On the screen
			const float BALL_RADIUS = 15.0f;
			const int BALL_LIFE = 330;

			const int NUM_JOINTS = 9;				// The last one is the head
			const float ARM_HEIGHT = 72.0f;
			const int ARM_RISES = 34;
			const int ARM_PAUSE = 105;
			const int ARM_AIMS = 28;
			const int ARM_VOLLEYS = 3;
			const int ARMS_WAIT = 110;				// For ground at the ends of the screen
			const float HAND_Y = 15.0f;				// Its middle is that far above the ground...
			const float HAND_DEPTH = 116.0f;		// ...and that far further down, nothing of it can be seen
			const int CLOSE_TICKS = 9;
			const int HOLD_TICKS = 105;

			// ----- Helpers -----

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

			struct World
			{
				float mX = 0.0f, mY = 0.0f;				// The character
				float mSpeedX = 0.0f, mSpeedY = 0.0f;
				int mCameraX = 0, mCameraY = 0;
				int mWidth = 0;
				bool mNormal = false;					// Under control, not hurt or dying
				bool mInAir = false;
				bool mAttacking = false;				// Rolling or something like it
				bool mCanBeHurt = false;
				bool mFair = false;						// A good moment to start something
			};
			World gWorld;

			void readWorld()
			{
				EmulatorInterface& emulatorInterface = emu();
				const uint8 bonus = emulatorInterface.readMemory8(0xffffb02b);
				const uint8 state = emulatorInterface.readMemory8(0xffffb020);
				const bool super = emulatorInterface.readMemory8(0xfffffe19) != 0;
				const bool inLoop = fairplay::isInLoop();
				gWorld.mX = (float)emulatorInterface.readMemory16(0xffffb010);
				gWorld.mY = (float)emulatorInterface.readMemory16(0xffffb014);
				gWorld.mSpeedX = (float)(int16)emulatorInterface.readMemory16(0xffffb018) / 256.0f;
				gWorld.mSpeedY = (float)(int16)emulatorInterface.readMemory16(0xffffb01a) / 256.0f;
				gWorld.mCameraX = emulatorInterface.readMemory16(0xffffee80);
				gWorld.mCameraY = emulatorInterface.readMemory16(0xffffee84);
				gWorld.mWidth = VideoOut::instance().getScreenWidth();
				gWorld.mNormal = emulatorInterface.readMemory8(0xffffb005) == 0x02;
				gWorld.mInAir = (emulatorInterface.readMemory8(0xffffb02a) & 0x02) != 0;
				gWorld.mAttacking = gWorld.mNormal && emulatorInterface.readMemory8(0xffffb02e) == 0 &&
									(state == 0x02 || state == 0x03 || emulatorInterface.readMemory8(0xffffb03d) != 0 || (emulatorInterface.readMemory8(0xffffb02f) == 1 && emulatorInterface.readMemory8(0xffffb038) != 1) || (bonus & 0x02) != 0 || super);
				gWorld.mCanBeHurt = gWorld.mNormal && emulatorInterface.readMemory8(0xffffb034) == 0 && emulatorInterface.readMemory8(0xffffb02e) == 0 && (bonus & 0x02) == 0 && !super && !inLoop;
				gWorld.mFair = gWorld.mNormal && !inLoop && !fairplay::isWaiting();
			}

			bool findGround(float x, float fromY, int reach, float& outY)
			{
				const int px = roundToInt(x);
				for (int y = roundToInt(fromY); y < roundToInt(fromY) + reach; y += 2)
				{
					if (robotnikraid::isSolid(px, y))
					{
						outY = (float)y;
						return true;
					}
				}
				return false;
			}

			bool hasRoomAbove(float x, float ground, int height)
			{
				for (int up = 14; up <= height; up += 12)
				{
					if (robotnikraid::isSolid(roundToInt(x), roundToInt(ground) - up))
						return false;
				}
				return true;
			}

			// The character bounces off, like off a boss
			void bounceOff(float fromX)
			{
				if (fairplay::isInLoop())
					return;
				EmulatorInterface& emulatorInterface = emu();
				const float speedX = std::max(std::fabs(gWorld.mSpeedX), 2.0f);
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(((gWorld.mX < fromX) ? -speedX : speedX) * 256.0f));
				if (gWorld.mInAir)
					emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)(std::min(-std::fabs(gWorld.mSpeedY), -3.0f) * 256.0f));
				else
					emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)(((gWorld.mX < fromX) ? -speedX : speedX) * 256.0f));
			}

			// Harmless: up in the air, tumbling, and then nothing can happen to them for a moment
			void fling(float speedX, float speedY)
			{
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(speedX * 256.0f));
				emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)(speedY * 256.0f));
				emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)(speedX * 256.0f));
				emulatorInterface.writeMemory8(0xffffb02a, (emulatorInterface.readMemory8(0xffffb02a) | 0x02) & ~0x2c);
				emulatorInterface.writeMemory8(0xffffb026, 0);
				emulatorInterface.writeMemory8(0xffffb040, 0);
				emulatorInterface.writeMemory8(0xffffb020, 0x0f);
				emulatorInterface.writeMemory8(0xffffb034, 100);
			}

			void drawSprite(Kind kind, int frame, const Vec2f& position, bool mirrored, uint16 queue, const Color& tint = Color::WHITE, float angle = 0.0f)
			{
				const uint64 key = gKeys[(size_t)kind][frame][mirrored ? 1 : 0];
				const int x = roundToInt(position.x) - (int)emu().readMemory16(0xffffee80);
				const int y = roundToInt(position.y) - (int)emu().readMemory16(0xffffee84);
				if (key == 0 || x < -80 || x > VideoOut::instance().getScreenWidth() + 80 || y < -140 || y > VideoOut::instance().getScreenHeight() + 140)
					return;
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(x, y), 0, 0x40, queue, tint, angle);
			}

			void drawDot(float x, float y, int size, const Color& color, uint16 queue)
			{
				const Recti rect(roundToInt(x) - (int)emu().readMemory16(0xffffee80) - size / 2, roundToInt(y) - (int)emu().readMemory16(0xffffee84) - size / 2, size, size);
				RenderParts::instance().getSpriteManager().addRectangle(rect, color, queue, SpacesManager::Space::SCREEN, false);
			}

			// Where something breaks through the ground
			void drawDirt(float x, float ground, int width, int age)
			{
				for (int k = 0; k < 9; ++k)
				{
					const int time = (age * 2 + k * 11) % 36;
					const float up = (float)(time * (36 - time)) / (float)(18 + k % 4 * 6);
					drawDot(x + (float)(k * width / 8 - width / 2 + (k * 7) % 5), ground - up, 2 + k % 2, (k % 3 == 0) ? Color(0.85f, 0.66f, 0.38f) : Color(0.42f, 0.30f, 0.19f), 0x9e12);
				}
			}

			inline Color getFlash(int flash)		{ return ((flash / 2) & 1) ? Color(0.6f, 0.6f, 0.6f, 0.0f) : Color::TRANSPARENT; }
			inline Color getWarning(bool warns, int age)	{ return (warns && (age / 3) % 2 == 0) ? Color(0.45f, 0.12f, 0.05f, 0.0f) : Color::TRANSPARENT; }

			SpriteManager& sprites()  { return RenderParts::instance().getSpriteManager(); }
		}


		bool prepare(Kind kind)
		{
			uint64 (&keys)[MAX_FRAMES][2] = gKeys[(size_t)kind];
			static bool failed[(size_t)Kind::_NUM] = {};
			if (failed[(size_t)kind] || (keys[0][0] != 0 && SpriteCollection::instance().hasSprite(keys[0][0])))
				return false;

			const Art& art = ARTS[(size_t)kind];
			romsprites::RomSprite romSprite;
			romSprite.mLoads[0] = art.mLoad;
			romSprite.mPaletteLine1 = art.mPalette;
			romSprite.mParts[0].mMapping = art.mMapping;
			romSprite.mParts[0].mAttributes = art.mAttributes;
			romSprite.mParts[0].mPriority = 0x100;
			for (int k = 0; k < MAX_FRAMES; ++k)
				keys[k][0] = keys[k][1] = 0;
			romsprites::drawFrames(romSprite, art.mFrames, art.mCount, [&](int k, Bitmap& bitmap, const Vec2i& origin)
			{
				for (int mirrored = 0; mirrored < 2; ++mirrored)
				{
					const uint64 key = rmx::getMurmur2_64(String(0, "n3ds_bossguest_%d_%d_%d", (int)kind, k, mirrored));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Bitmap& target = sprite.accessBitmap();
					target.create(bitmap.getWidth(), bitmap.getHeight(), 0);
					for (int y = 0; y < bitmap.getHeight(); ++y)
					{
						for (int x = 0; x < bitmap.getWidth(); ++x)
							target.setPixel(mirrored ? (bitmap.getWidth() - 1 - x) : x, y, bitmap.getPixel(x, y));
					}
					sprite.mOffset = Vec2i(mirrored ? (origin.x - bitmap.getWidth()) : -origin.x, -origin.y);
					++item.mChangeCounter;
					keys[k][mirrored] = key;
				}
			});
			failed[(size_t)kind] = (keys[0][0] == 0);
			if (failed[(size_t)kind])
				RMX_LOG_INFO("Boss guests: nothing to draw number " << (int)kind << " with");
			return true;
		}


		int Guest::pick(int danger, int chase, int prank) const			{ return (mMode == Mode::DANGER) ? danger : (mMode == Mode::CHASE) ? chase : prank; }
		float Guest::pick(float danger, float chase, float prank) const	{ return (mMode == Mode::DANGER) ? danger : (mMode == Mode::CHASE) ? chase : prank; }

		void Guest::next(int move)
		{
			mMove = move;
			mTicks = 0;
		}

		void Guest::start(Kind kind, Mode mode)
		{
			clear();
			prepare(kind);
			readWorld();
			mKind = kind;
			mMode = mode;
			mActive = true;
			// Hey Ho comes from where they are heading, a chaser from behind
			const bool goesRight = (std::fabs(gWorld.mSpeedX) > 0.5f) ? (gWorld.mSpeedX > 0.0f) : ((emu().readMemory8(0xffffb02a) & 0x01) == 0);
			const bool fromRight = (mode == Mode::CHASE) ? !goesRight : goesRight;
			mFacingRight = !fromRight;
			mPosition = Vec2f((float)gWorld.mCameraX + (fromRight ? (float)gWorld.mWidth + 50.0f : -50.0f), (float)gWorld.mCameraY - ((kind == Kind::BOWLER) ? 20.0f : 30.0f));
			mHitsLeft = (kind == Kind::HEAT_ARMS) ? pick(3, 3, 2) : pick(3, 4, 2);
			mMove = (kind == Kind::HEAT_ARMS && mode != Mode::DANGER) ? (int)SEEKS : 0;
			RMX_LOG_INFO("Boss guests: number " << (int)kind << " comes, mode " << (int)mode);
		}

		void Guest::leave()
		{
			mLeaving = true;
		}

		void Guest::fly(const Vec2f& goal, float fastest, float acceleration)
		{
			const Vec2f wanted(clamp((goal.x - mPosition.x) * 0.12f, -fastest, fastest), clamp((goal.y - mPosition.y) * 0.12f, -fastest, fastest));
			mSpeed.x += clamp(wanted.x - mSpeed.x, -acceleration, acceleration);
			mSpeed.y += clamp(wanted.y - mSpeed.y, -acceleration, acceleration);
			mPosition += mSpeed;
		}

		// Got them. True if that did something
		bool Guest::strike(bool fromRight, float speedX, float speedY)
		{
			if (!gWorld.mCanBeHurt)
				return false;
			RMX_LOG_INFO("Boss guests: number " << (int)mKind << " got the character");
			if (mMode == Mode::PRANK)
				fling(speedX, speedY);
			else
				robotnikraid::hurtCharacter(fromRight);
			gWorld.mCanBeHurt = false;		// Once is enough
			mNews = News::GOT_THEM;
			return true;
		}

		void Guest::takeHit()
		{
			playSound(SFX_HIT);
			mFlash = FLASH_TICKS;
			--mHitsLeft;
			mNews = (mHitsLeft <= 0) ? News::BEATEN : News::HURT;
			if (mHitsLeft <= 0)
			{
				mBeaten = true;
				RMX_LOG_INFO("Boss guests: number " << (int)mKind << " is beaten");
			}
		}

		void Guest::update()
		{
			if (!mActive)
				return;
			readWorld();
			++mAge;
			++mTicks;
			mFlash = std::max(mFlash - 1, 0);
			// Somewhere else all of a sudden, or left far behind
			if (std::fabs(mPosition.x - gWorld.mX) > 700.0f || std::fabs(mPosition.y - gWorld.mY) > 600.0f)
			{
				if (mKind != Kind::HEAT_ARMS || mMove != ARMS)
				{
					const Mode mode = mMode;
					const bool leaving = mLeaving || mBeaten;
					const int age = mAge;
					const int round = mRound;
					const int hits = mHitsLeft;
					start(mKind, mode);
					mAge = age;
					mRound = round;
					mHitsLeft = hits;
					mActive = !leaving;
				}
			}
			switch (mKind)
			{
				case Kind::HEY_HO:		updateHeyHo();	break;
				case Kind::BOWLER:		updateBowler();	break;
				case Kind::HEAT_ARMS:	updateHeat();	break;
				default:				mActive = false; break;
			}
		}

		// ----- Hey Ho: comes close, winds up, and swings the axe -----

		void Guest::updateHeyHo()
		{
			const float ahead = mFacingRight ? 1.0f : -1.0f;
			if (mMove == EXPLODES)
			{
				mSpeed.y = std::min(mSpeed.y + 0.05f, 1.5f);
				mPosition.y += mSpeed.y;
				if (mTicks % 7 == 1)
				{
					robotnikraid::spawnExplosion(roundToInt(mPosition.x) + (int)random(44) - 22, roundToInt(mPosition.y) + (int)random(44) - 22);
					playSound(SFX_BREAKS);
				}
				mActive = (mTicks < EXPLODE_TICKS);
				return;
			}
			if (mLeaving && mMove != SWINGS)
			{
				mSpeed.x *= 0.97f;
				mSpeed.y = std::max(mSpeed.y - 0.2f, -6.0f);
				mPosition += mSpeed;
				if (mMove != COMES)
					next(COMES);
				mActive = (mPosition.y > (float)gWorld.mCameraY - 60.0f && mPosition.y < (float)gWorld.mCameraY + 400.0f);
				return;
			}

			// A good hit sends him flying, and there's no swing then
			if (gWorld.mAttacking && mFlash == 0 && mMove != KNOCKED && std::fabs(gWorld.mX - mPosition.x) < 25.0f && std::fabs(gWorld.mY - mPosition.y) < 30.0f)
			{
				takeHit();
				bounceOff(mPosition.x);
				mSpeed = Vec2f((gWorld.mX < mPosition.x) ? 5.0f : -5.0f, -2.5f);
				next(mBeaten ? EXPLODES : KNOCKED);
				if (mBeaten)
					mSpeed.y = 0.0f;
				return;
			}

			switch (mMove)
			{
				case COMES:
				{
					if (std::fabs(gWorld.mX - mPosition.x) > 14.0f)
						mFacingRight = (gWorld.mX > mPosition.x);
					const float towards = mFacingRight ? 1.0f : -1.0f;
					const bool rests = (mRound > 0 && mTicks < pick(80, 50, 70));		// Backs off after a swing
					const Vec2f goal(gWorld.mX - towards * (rests ? 105.0f : AXE_REACH - 4.0f) + gWorld.mSpeedX * 6.0f, gWorld.mY - (rests ? 34.0f : 6.0f) + std::sin((float)mAge * 0.09f) * 3.0f);
					const bool farBehind = (std::fabs(gWorld.mX - mPosition.x) > (float)gWorld.mWidth * 0.5f + 40.0f);
					fly(goal, pick(3.0f, 5.8f, 4.0f) + (farBehind ? pick(1.0f, 4.0f, 3.0f) : 0.0f), pick(0.16f, 0.30f, 0.2f));
					if (mRound >= pick(4, 100, 3))
					{
						leave();
						break;
					}
					if (!rests && mTicks > 24 && gWorld.mFair && gWorld.mCanBeHurt && std::fabs(goal.x - mPosition.x) < 18.0f && std::fabs(goal.y - mPosition.y) < 18.0f)
					{
						playSound(SFX_AIMS);
						next(WINDS_UP);
					}
					break;
				}

				case WINDS_UP:
				{
					// Slower now: that's the moment to get away, or to hit him
					const Vec2f goal(gWorld.mX - ahead * AXE_REACH, gWorld.mY - 6.0f);
					fly(goal, pick(1.1f, 3.2f, 1.6f), 0.35f);
					if (mTicks >= pick(38, 30, 40))
					{
						playSound(SFX_AXE);
						mStruck = false;
						next(SWINGS);
					}
					break;
				}

				case SWINGS:
				{
					mSpeed = mSpeed * 0.86f;
					mPosition += mSpeed;
					if (!mStruck && mTicks >= SWING_FROM && mTicks <= SWING_TO && std::fabs(gWorld.mX - (mPosition.x + ahead * 34.0f)) < 34.0f && std::fabs(gWorld.mY - mPosition.y) < 30.0f)
						mStruck = strike(!mFacingRight, ahead * 6.0f, -7.0f);
					if (mTicks >= SWING_TICKS)
					{
						++mRound;
						next(COMES);
					}
					break;
				}

				default:
					mSpeed.x *= 0.93f;
					mSpeed.y = mSpeed.y * 0.93f + 0.05f;
					mPosition += mSpeed;
					if (mTicks >= KNOCKED_TICKS)
						next(COMES);
					break;
			}
		}

		void Guest::drawHeyHo() const
		{
			// With the game's own frames, and in its rhythm: he breathes with the axe down, lifts it, turns all the way around, and lets go
			const bool winds = (mMove == WINDS_UP);
			const bool hurries = (std::fabs(mSpeed.x) > 2.6f);
			int pose = AXE_OUT;
			switch (mMove)
			{
				case WINDS_UP:
				{
					static const uint8 POSES[] = { LIFTS, LIFTS, AXE_OUT, AXE_OUT, AXE_UP, AXE_BACK, TURNED };		// Two ticks each
					pose = (mTicks < 14) ? POSES[mTicks / 2] : ((mTicks / 3) & 1) ? WOUND_UP : WOUND_UP_MORE;
					break;
				}
				case SWINGS:
				{
					static const uint8 POSES[] = { SWUNG, AXE_BACK, AXE_UP, AXE_OUT, FLIES, FLIES_ON };
					pose = POSES[std::min(mTicks / 2, 5)];
					break;
				}
				case KNOCKED:
				case EXPLODES:
				{
					// Around and around
					static const uint8 POSES[] = { AXE_OUT, AXE_UP, AXE_BACK, TURNED, WOUND_UP, FROM_BEHIND, FROM_BEHIND_ON, WOUND_UP_MORE };
					pose = POSES[(mTicks / ((mMove == KNOCKED && mTicks < 24) ? 2 : 4)) % 8];
					break;
				}
				default:
				{
					// In a hurry, he holds it in front of him
					static const uint8 BREATH[] = { 0, 0, 1, 2, 3, 3, 2, 1 };
					static const uint8 FLIGHT[] = { AXE_OUT, FLIES, FLIES_ON, FLIES };
					pose = hurries ? FLIGHT[(mAge / 4) % 4] : (BREATHES + BREATH[(mAge / 5) % 8]);
					break;
				}
			}
			const float side = mFacingRight ? -1.0f : 1.0f;
			if ((mAge / 2) & 1)
			{
				const int flame = hurries ? SLANTED_FLAME : FLAME;
				drawSprite(mKind, flame, mPosition + Vec2f(side * 5.0f, 25.0f), mFacingRight, 0x9e02);
				drawSprite(mKind, flame, mPosition + Vec2f(side * 16.0f, 23.0f), mFacingRight, 0x9e02);
			}
			sprites().setCustomSpriteEffects(0x7fff, (mFlash > 0) ? getFlash(mFlash) : getWarning(winds, mTicks));
			drawSprite(mKind, pose, mPosition + Vec2f((mMove == EXPLODES) ? (((mTicks / 2) & 1) ? 1.0f : -1.0f) : 0.0f, 0.0f), mFacingRight, 0x9e04);
			sprites().setCustomSpriteEffects();
			if (mMove == SWINGS)
			{
				// The way of the axe
				for (int k = 0; k < 16; ++k)
				{
					const float angle = -1.35f + (float)k * 0.165f;
					const float alpha = clamp((float)(k * 14 - mTicks * 7) / 255.0f, 0.0f, 0.8f);
					if (alpha > 0.0f)
						drawDot(mPosition.x - side * std::cos(angle) * 60.0f, mPosition.y + std::sin(angle) * 30.0f, 2 + k / 4, Color(0.99f, 0.97f, 0.85f, alpha), 0x9e05);
				}
			}
		}

		// ----- The machine with the iron balls -----

		void Guest::updateBowler()
		{
			updateBalls();
			if (mMove == BREAKS)
			{
				mPosition.y += 0.6f;
				if (mTicks % 7 == 1)
				{
					robotnikraid::spawnExplosion(roundToInt(mPosition.x) + (int)random(52) - 26, roundToInt(mPosition.y) + (int)random(36) - 14);
					playSound(SFX_BREAKS);
				}
				mActive = (mTicks < EXPLODE_TICKS);
				return;
			}
			bool ballsLeft = false;
			for (const Ball& ball : mBalls)
				ballsLeft = ballsLeft || ball.mState != Ball::State::NONE;
			if (mLeaving)
			{
				mSpeed.y = std::max(mSpeed.y - 0.15f, -5.0f);
				mPosition += mSpeed;
				if (mMove == HOLDS)
					next(HOVERS);
				mActive = (mPosition.y > (float)gWorld.mCameraY - 70.0f) || (ballsLeft && mTicks < 400);
				return;
			}
			if (gWorld.mAttacking && mFlash == 0 && std::fabs(gWorld.mX - mPosition.x) < 38.0f && std::fabs(gWorld.mY - mPosition.y) < 28.0f)
			{
				takeHit();
				bounceOff(mPosition.x);
				next(mBeaten ? BREAKS : REELS);
				return;
			}

			// Ahead of them, so the ball comes towards them
			const bool runs = (std::fabs(gWorld.mSpeedX) > 1.5f);
			const float side = runs ? ((gWorld.mSpeedX > 0.0f) ? 1.0f : -1.0f) : ((mRound & 1) ? -1.0f : 1.0f);
			const float half = (float)gWorld.mWidth * 0.5f;
			const float middle = (float)gWorld.mCameraX + half;
			const Vec2f goal(clamp(gWorld.mX + side * 105.0f + clamp(gWorld.mSpeedX * 14.0f, -70.0f, 70.0f), middle - half - 10.0f, middle + half + 10.0f), (float)gWorld.mCameraY + BOWLER_Y + std::sin((float)mAge * 0.07f) * 4.0f);
			fly(goal, pick(5.0f, 9.0f, 6.0f), pick(0.3f, 0.5f, 0.35f));
			switch (mMove)
			{
				case HOVERS:
					if (mRound >= pick(5, 100, 4))
						leave();
					else if (mTicks > 30 && gWorld.mFair && std::fabs(goal.x - mPosition.x) < 30.0f)
						next(HOLDS);
					break;

				case HOLDS:
				{
					if (mTicks == 4)
						playSound(SFX_AIMS);
					if (mTicks < pick(44, 34, 44))
						break;
					for (Ball& ball : mBalls)
					{
						if (ball.mState != Ball::State::NONE)
							continue;
						ball = Ball();
						ball.mState = Ball::State::FALLING;
						ball.mPosition = mPosition + Vec2f(0.0f, 38.0f);
						ball.mSpeed = Vec2f(0.0f, 1.0f);
						// The machine may be up in a ceiling. The ball gets through that, down to where the character's height begins
						int y = roundToInt(gWorld.mY) - 16;
						while (y > roundToInt(ball.mPosition.y) && !robotnikraid::isSolid(roundToInt(ball.mPosition.x), y))
							y -= 8;
						ball.mFreeFrom = (float)(y + 24);
						playSound(SFX_AXE);
						break;
					}
					++mRound;
					next(RESTS);
					break;
				}

				default:
					if (mTicks >= ((mMove == REELS) ? 40 : pick(100, 62, 80)))
						next(HOVERS);
					break;
			}
		}

		void Guest::updateBalls()
		{
			for (Ball& ball : mBalls)
			{
				if (ball.mState == Ball::State::NONE)
					continue;
				const auto burst = [&ball]()
				{
					robotnikraid::spawnExplosion(roundToInt(ball.mPosition.x), roundToInt(ball.mPosition.y));
					ball.mState = Ball::State::NONE;
				};
				++ball.mAge;
				if (ball.mState == Ball::State::BACK)
				{
					// Back to where it came from
					const Vec2f way = mPosition + Vec2f(0.0f, 8.0f) - ball.mPosition;
					const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 0.1f);
					ball.mAngle += 0.4f;
					if (distance < 24.0f || ball.mAge > 100)
					{
						if (distance < 24.0f && !mBeaten && mFlash == 0)
						{
							takeHit();
							next(mBeaten ? BREAKS : REELS);
						}
						burst();
						continue;
					}
					ball.mPosition += way * (std::min(4.0f + (float)ball.mAge * 0.5f, 11.0f) / distance);
					continue;
				}

				ball.mPosition += ball.mSpeed;
				const int x = roundToInt(ball.mPosition.x);
				if (ball.mState == Ball::State::FALLING)
				{
					ball.mSpeed.y = std::min(ball.mSpeed.y + 0.22f, 7.0f);
					const int feet = roundToInt(ball.mPosition.y + BALL_RADIUS);
					if (ball.mPosition.y > ball.mFreeFrom && robotnikraid::isSolid(x, feet))
					{
						int y = feet;
						for (int k = 0; k < 12 && robotnikraid::isSolid(x, y - 1); ++k)
							--y;
						ball.mPosition.y = (float)y - BALL_RADIUS;
						if (ball.mSpeed.y > 3.0f)
							playSound(SFX_LANDS);
						if (ball.mSpeed.x == 0.0f)
							ball.mSpeed.x = (gWorld.mX > ball.mPosition.x) ? 0.4f : -0.4f;
						ball.mSpeed.y = 0.0f;
						ball.mState = Ball::State::ROLLING;
					}
				}
				else
				{
					// Faster and faster, down and up the slopes. A wall is the end of it
					const float direction = (ball.mSpeed.x > 0.0f) ? 1.0f : -1.0f;
					ball.mSpeed.x = clamp(ball.mSpeed.x + direction * 0.08f, -pick(2.8f, 3.6f, 3.8f), pick(2.8f, 3.6f, 3.8f));
					ball.mAngle += ball.mSpeed.x / BALL_RADIUS;
					const int feet = roundToInt(ball.mPosition.y + BALL_RADIUS);
					int y = feet - 9;
					while (y < feet + 9 && !robotnikraid::isSolid(x, y))
						++y;
					if (y == feet - 9)
					{
						burst();
						continue;
					}
					if (y >= feet + 9)
						ball.mState = Ball::State::FALLING;		// Over the edge
					else
						ball.mPosition.y = (float)y - BALL_RADIUS;
					ball.mFreeFrom = 0.0f;
				}
				if (ball.mAge > BALL_LIFE || std::fabs(ball.mPosition.x - gWorld.mX) > 420.0f || ball.mPosition.y > (float)gWorld.mCameraY + 330.0f)
				{
					if (std::fabs(ball.mPosition.x - gWorld.mX) < 260.0f && ball.mAge > BALL_LIFE)
						burst();
					ball.mState = Ball::State::NONE;
					continue;
				}

				if (ball.mHit || std::fabs(gWorld.mX - ball.mPosition.x) > 23.0f || std::fabs(gWorld.mY - ball.mPosition.y) > 29.0f)
					continue;
				if (gWorld.mAttacking && !mBeaten)
				{
					RMX_LOG_INFO("Boss guests: ball sent back");
					bounceOff(ball.mPosition.x);
					playSound(SFX_HIT);
					ball.mState = Ball::State::BACK;
					ball.mAge = 0;
					mNews = News::SENT_BACK;
				}
				else if (strike(ball.mPosition.x > gWorld.mX, clamp(ball.mSpeed.x * 2.0f, -7.0f, 7.0f), -7.5f))
				{
					ball.mHit = true;
					if (mMode != Mode::PRANK)
						burst();
				}
			}
		}

		void Guest::drawBowler() const
		{
			if (mMove == HOLDS)
			{
				sprites().setCustomSpriteEffects(0x7fff, getWarning(mTicks > pick(24, 14, 24), mTicks));
				drawSprite(mKind, BALL, mPosition + Vec2f(0.0f, 22.0f + (float)std::min(mTicks / 2, 16)), false, 0x9e03);
			}
			sprites().setCustomSpriteEffects(0x7fff, getFlash(mFlash));
			drawSprite(mKind, LAUNCHER, mPosition + Vec2f((mMove == BREAKS) ? (((mTicks / 2) & 1) ? 1.0f : -1.0f) : 0.0f, -12.0f), mSpeed.x > 0.0f, 0x9e04);
			sprites().setCustomSpriteEffects();
			for (const Ball& ball : mBalls)
			{
				if (ball.mState != Ball::State::NONE)
					drawSprite(mKind, BALL, ball.mPosition, false, 0x9e06, Color::WHITE, ball.mAngle);
			}
		}

		// ----- Heat Arms: one at each end of the screen, then the big hand below the character -----

		void Guest::updateHeat()
		{
			updateBullets();
			if (mMove == ARMS)
			{
				mPosition = Vec2f(gWorld.mX, gWorld.mY);
				updateArms();
				return;
			}
			updateHand();
		}

		void Guest::updateArms()
		{
			bool anyone = false;
			for (int k = 0; k < 2; ++k)
			{
				Arm& arm = mArms[k];
				if (!arm.mActive)
				{
					// Out of the ground, if there is some at this end of the screen
					if (mTicks > ARMS_WAIT || mLeaving || arm.mVolleys > 0 || !gWorld.mFair || (mTicks + k * 5) % 10 != 0)
					{
						anyone = anyone || (mTicks <= ARMS_WAIT && !mLeaving && arm.mVolleys == 0);
						continue;
					}
					anyone = true;
					for (int inwards = 0; inwards < 4; ++inwards)
					{
						const float x = (float)gWorld.mCameraX + ((k == 0) ? 32.0f + (float)(inwards * 14) : (float)gWorld.mWidth - 32.0f - (float)(inwards * 14)) + clamp(gWorld.mSpeedX * 14.0f, -90.0f, 90.0f);
						float ground = 0.0f;
						if (std::fabs(x - gWorld.mX) < 70.0f || !findGround(x, gWorld.mY - 50.0f, 130, ground) || ground < gWorld.mY - 46.0f || !hasRoomAbove(x, ground, 74) ||
							!robotnikraid::isReachable(roundToInt(gWorld.mX), roundToInt(gWorld.mY), roundToInt(x), roundToInt(ground) - 24))		// Not inside of a wall
							continue;
						arm = Arm();
						arm.mActive = true;
						arm.mX = x;
						arm.mGround = ground;
						arm.mInwardsRight = (k == 0);
						arm.mHits = 2;
						arm.mPause = 60 + k * 45;
						playSound(SFX_RUMBLE);
						break;
					}
					continue;
				}
				anyone = true;
				arm.mFlash = std::max(arm.mFlash - 1, 0);
				if (mLeaving || arm.mVolleys >= ARM_VOLLEYS || std::fabs(arm.mX - (float)gWorld.mCameraX - (float)gWorld.mWidth * 0.5f) > (float)gWorld.mWidth * 0.5f + 90.0f)
					arm.mSinks = true;
				arm.mRise = clamp(arm.mRise + (arm.mSinks ? -1.0f : 1.0f) / (float)ARM_RISES, 0.0f, 1.0f);
				if (arm.mSinks)
				{
					if (arm.mRise <= 0.0f)
					{
						arm.mActive = false;
						arm.mVolleys = std::max(arm.mVolleys, 1);
					}
					continue;
				}
				if (arm.mRise < 1.0f)
					continue;

				// Three in a row, at whoever stands there
				const Vec2f head = getJoint(k, NUM_JOINTS);
				if (arm.mPause > 0 || gWorld.mFair)
					--arm.mPause;
				if (arm.mPause == ARM_AIMS)
					playSound(SFX_AIMS);
				if (arm.mPause <= 0)
				{
					if (arm.mPause % 10 == 0 && arm.mFlash == 0)
					{
						for (Bullet& bullet : mBullets)
						{
							if (bullet.mActive)
								continue;
							const Vec2f way = Vec2f(gWorld.mX, gWorld.mY) - head;
							bullet.mActive = true;
							bullet.mAge = 0;
							bullet.mPosition = head;
							bullet.mSpeed = way * (2.2f / std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f));
							playSound(SFX_SHOT);
							break;
						}
					}
					if (arm.mPause <= -20)
					{
						arm.mPause = ARM_PAUSE;
						++arm.mVolleys;
					}
				}

				if (std::fabs(gWorld.mX - head.x) > 24.0f || std::fabs(gWorld.mY - head.y) > 28.0f)
					continue;
				if (gWorld.mAttacking && arm.mFlash == 0)
				{
					playSound(SFX_HIT);
					arm.mFlash = FLASH_TICKS;
					bounceOff(head.x);
					if (--arm.mHits <= 0)
					{
						for (int joint = 1; joint <= NUM_JOINTS; joint += 2)
						{
							const Vec2f place = getJoint(k, joint);
							robotnikraid::spawnExplosion(roundToInt(place.x), roundToInt(place.y));
						}
						playSound(SFX_BREAKS);
						arm.mActive = false;
						arm.mVolleys = ARM_VOLLEYS;
						if (mHitsLeft > 1)			// That's one hit less for the hand
						{
							--mHitsLeft;
							mNews = News::HURT;
						}
					}
				}
				else if (!gWorld.mAttacking)
				{
					strike(head.x > gWorld.mX, (head.x > gWorld.mX) ? -5.0f : 5.0f, -5.0f);
				}
			}
			if (anyone)
				return;
			if (mLeaving)
			{
				mActive = false;
				return;
			}
			mRound = 0;
			next(SEEKS);
		}

		void Guest::updateBullets()
		{
			for (Bullet& bullet : mBullets)
			{
				if (!bullet.mActive)
					continue;
				bullet.mPosition += bullet.mSpeed;
				if (++bullet.mAge > 260 || std::fabs(bullet.mPosition.x - gWorld.mX) > 330.0f || std::fabs(bullet.mPosition.y - gWorld.mY) > 240.0f)
				{
					bullet.mActive = false;
					continue;
				}
				if (!gWorld.mAttacking && std::fabs(bullet.mPosition.x - gWorld.mX) < 12.0f && std::fabs(bullet.mPosition.y - gWorld.mY) < 18.0f && strike(bullet.mPosition.x > gWorld.mX, bullet.mSpeed.x, -4.0f))
					bullet.mActive = false;
			}
		}

		void Guest::updateHand()
		{
			const float up = mGround - HAND_Y;
			const int seeks = pick(52, 34, 56);			// The ground trembles...
			const int locked = pick(18, 13, 16);		// ...and doesn't follow them any more
			switch (mMove)
			{
				case SEEKS:
				{
					if (mLeaving || mRound >= pick(3, 100, 3))
					{
						mActive = false;
						return;
					}
					const float wanted = gWorld.mX + clamp(gWorld.mSpeedX * pick(12.0f, 22.0f, 20.0f), -150.0f, 150.0f);
					float ground = 0.0f;
					const bool good = gWorld.mFair && findGround(wanted, gWorld.mY - 20.0f, 110, ground) && ground > gWorld.mY - 12.0f && hasRoomAbove(wanted, ground, 64);
					if (mTicks < seeks - locked)
					{
						if (good)
						{
							mPosition.x += (mTicks < 3) ? (wanted - mPosition.x) : clamp(wanted - mPosition.x, -9.0f, 9.0f);
							mGround = ground;
							if (mTicks % 14 == 2)
								playSound(SFX_RUMBLE);
						}
						else if (mAge % 400 == 399)
						{
							++mRound;		// Nowhere to come out for a long time
						}
						if (!good)
							mTicks = 1;
						mPosition.y = gWorld.mY;
						break;
					}
					if (mTicks < seeks)
					{
						findGround(mPosition.x, mGround - 24.0f, 48, mGround);
						break;
					}
					mPosition.y = up + HAND_DEPTH;
					mStruck = false;
					playSound(SFX_AXE);
					next(REACHES);
					break;
				}

				case REACHES:
				{
					mPosition.y = std::max(mPosition.y - 13.0f, up);
					if (mTicks < pick(38, 20, 24))
						break;
					playSound(SFX_GRAB);
					next(CLOSES);
					break;
				}

				case CLOSES:
				{
					if (!mStruck && mTicks >= 4 && !gWorld.mAttacking && gWorld.mCanBeHurt && std::fabs(gWorld.mX - mPosition.x) < 30.0f && gWorld.mY > mGround - 104.0f && gWorld.mY < mGround + 6.0f)
					{
						mStruck = true;
						if (mMode == Mode::PRANK)
						{
							RMX_LOG_INFO("Boss guests: the hand holds the character");
							mHolds = true;
							mNews = News::GOT_THEM;
						}
						else
						{
							strike(gWorld.mX < mPosition.x, 0.0f, -6.0f);
						}
					}
					if (mTicks >= CLOSE_TICKS)
						next(FIST);
					break;
				}

				case FIST:
				{
					if (!mHolds && gWorld.mAttacking && mFlash == 0 && std::fabs(gWorld.mX - mPosition.x) < 42.0f && std::fabs(gWorld.mY - (mPosition.y - 4.0f)) < 34.0f)
					{
						takeHit();
						bounceOff(mPosition.x);
						next(mBeaten ? FALLS_APART : SINKS);
						return;
					}
					if (mTicks >= (mHolds ? HOLD_TICKS : pick(85, 40, 60)) && !(mHolds && mTicks < HOLD_TICKS))
					{
						if (mHolds)
						{
							// And off they go
							mHolds = false;
							fling((float)((int)random(5) - 2), -10.0f);
							mNews = News::THROWN;
							playSound(SFX_AXE);
						}
						next(SINKS);
					}
					break;
				}

				case FALLS_APART:
				{
					mPosition.y += 1.2f;
					if (mTicks % 7 == 1)
					{
						robotnikraid::spawnExplosion(roundToInt(mPosition.x) + (int)random(60) - 30, roundToInt(mGround) - 6 - (int)random(30));
						playSound(SFX_BREAKS);
					}
					mActive = (mTicks < EXPLODE_TICKS);
					break;
				}

				default:
				{
					mPosition.y += 1.5f + (float)mTicks * 0.12f;
					if (mPosition.y < mGround + 40.0f || mTicks < pick(70, 34, 60))
						break;
					++mRound;
					next(SEEKS);
					break;
				}
			}

			if (!mHolds)
				return;
			if (!gWorld.mNormal || emu().readMemory8(0xffffb02e) != 0)
			{
				mHolds = false;
				return;
			}
			// Shaken, not stirred
			EmulatorInterface& emulatorInterface = emu();
			ControlsIn::instance().removeInputFlags(0, 0x007f);
			const float shaking = (mTicks > 30) ? std::sin((float)mTicks * 0.8f) * 4.0f : 0.0f;
			const float height = std::max(gWorld.mY - 6.0f, mPosition.y - 38.0f);
			emulatorInterface.writeMemory32(0xffffb010, (uint32)(int)((mPosition.x + shaking) * 65536.0f));
			emulatorInterface.writeMemory32(0xffffb014, (uint32)(int)(((mMove == CLOSES) ? height : (mPosition.y - 38.0f)) * 65536.0f));
			emulatorInterface.writeMemory16(0xffffb018, 0);
			emulatorInterface.writeMemory16(0xffffb01a, 0);
			emulatorInterface.writeMemory16(0xffffb01c, 0);
			emulatorInterface.writeMemory8(0xffffb020, 0x0e);			// As when a badnik in Flying Battery grabs them
			emulatorInterface.writeMemory8(0xffffb026, 0);
			emulatorInterface.writeMemory8(0xffffb02a, (emulatorInterface.readMemory8(0xffffb02a) | 0x02) & ~0x2c);
			emulatorInterface.writeMemory8(0xffffb02f, 0);
			emulatorInterface.writeMemory8(0xffffb040, 0);
			if (emulatorInterface.readMemory8(0xffffb034) < 7)
				emulatorInterface.writeMemory8(0xffffb034, 7);			// Nothing else gets to them meanwhile
			if (mMove == FIST && mTicks > 30 && mTicks % 16 == 0)
				playSound(SFX_RUMBLE);
		}

		Vec2f Guest::getJoint(int index, int joint) const
		{
			// Each one hangs on the one below, so it all winds back and forth
			const Arm& arm = mArms[index];
			const float time = (float)mAge * 0.07f + (float)index * 1.7f;
			const float along = (float)joint / (float)NUM_JOINTS;
			const float rise = arm.mRise * (2.0f - arm.mRise);
			const float x = arm.mX + (std::sin(time - along * 4.2f) * 11.0f + (arm.mInwardsRight ? 8.0f : -8.0f) * along) * along;
			return Vec2f(x, arm.mGround + 6.0f - ARM_HEIGHT * along * 1.08f + (1.0f - rise) * (ARM_HEIGHT + 24.0f) + std::sin(time * 1.6f) * 3.0f * along);
		}

		void Guest::drawHeat() const
		{
			const int cameraY = emu().readMemory16(0xffffee84);
			for (int k = 0; k < 2 && mMove == ARMS; ++k)
			{
				const Arm& arm = mArms[k];
				if (!arm.mActive)
					continue;
				sprites().setCustomSpriteEffects(roundToInt(arm.mGround) - cameraY + 1, (arm.mFlash > 0) ? getFlash(arm.mFlash) : getWarning(arm.mPause < ARM_AIMS && arm.mRise >= 1.0f, mAge));
				for (int joint = 1; joint <= NUM_JOINTS; ++joint)
					drawSprite(mKind, (joint == NUM_JOINTS) ? (HEAD + (mAge / 3) % 3) : JOINT, getJoint(k, joint), !arm.mInwardsRight, 0x9e04);
				sprites().setCustomSpriteEffects();
				if (arm.mRise > 0.0f && arm.mRise < 1.0f)
					drawDirt(arm.mX, arm.mGround, 34, mAge);
			}
			for (const Bullet& bullet : mBullets)
			{
				if (bullet.mActive)
					drawSprite(mKind, BULLET, bullet.mPosition, false, 0x9e08);
			}
			if (mMove == ARMS)
				return;
			if ((mMove == SEEKS && mTicks > 3) || (mMove == REACHES && mTicks < 14) || (mMove == SINKS && mPosition.y < mGround + 40.0f))
				drawDirt(mPosition.x, mGround, (mMove == SEEKS) ? (24 + std::min(mTicks, 50)) : 80, mAge);
			if (mMove == SEEKS)
				return;
			const bool warns = (mMove == REACHES && mTicks > pick(38, 20, 24) - 14);
			const int pose = (mMove == REACHES) ? (int)REACHING : (mMove == CLOSES) ? std::min((int)REACHING + 1 + mTicks / 3, (int)CLOSED) : (int)CLOSED;
			const float trembling = warns ? (float)((mAge & 1) * 2 - 1) : mHolds ? (mTicks > 30 ? std::sin((float)mTicks * 0.8f) * 4.0f : 0.0f) : 0.0f;
			sprites().setCustomSpriteEffects(roundToInt(mGround) - cameraY + 1, (mFlash > 0) ? getFlash(mFlash) : getWarning(warns, mTicks));
			drawSprite(mKind, pose, mPosition + Vec2f(trembling, 0.0f), false, 0xaf00);
			sprites().setCustomSpriteEffects();
		}

		void Guest::draw() const
		{
			if (!mActive)
				return;
			switch (mKind)
			{
				case Kind::HEY_HO:		drawHeyHo();	break;
				case Kind::BOWLER:		drawBowler();	break;
				case Kind::HEAT_ARMS:	drawHeat();		break;
				default:				break;
			}
		}


		// ----- The Chaos Challenge's dangers -----

		namespace
		{
			struct Danger
			{
				Guest mGuest;
				int mWait = 0;
			};
			Danger gDangers[(size_t)Kind::_NUM];
			const int FIRST_WAIT = 70;
			const int WAIT_BETWEEN = 330;
			const int WAIT_BEATEN = 960;
			const int REWARD_RINGS = 10;
		}

		void clearDangers()
		{
			for (int k = 0; k < (int)Kind::_NUM; ++k)
			{
				gDangers[k].mGuest.clear();
				gDangers[k].mWait = FIRST_WAIT + k * 160;		// On a Super day, all three may be there
			}
		}

		void updateDanger(Kind kind, bool quiet)
		{
			if (prepare(kind))
				return;
			Danger& danger = gDangers[(size_t)kind];
			Guest& guest = danger.mGuest;
			if (!guest.isActive())
			{
				if (quiet || fairplay::isWaiting() || fairplay::isInLoop() || --danger.mWait > 0)
					return;
				for (const Danger& other : gDangers)
				{
					if (other.mGuest.isActive())		// One after the other, please
						return;
				}
				guest.start(kind, Mode::DANGER);
				return;
			}
			if (quiet)
				guest.leave();
			guest.update();
			guest.takeNews();
			if (guest.isActive())
				return;
			danger.mWait = guest.isBeaten() ? WAIT_BEATEN : WAIT_BETWEEN;
			if (guest.isBeaten())
			{
				EmulatorInterface& emulatorInterface = emu();
				emulatorInterface.writeMemory16(0xfffffe20, (uint16)std::min(emulatorInterface.readMemory16(0xfffffe20) + REWARD_RINGS, 999));
				emulatorInterface.writeMemory8(0xfffffe1d, emulatorInterface.readMemory8(0xfffffe1d) | 0x80);		// hud.dirty.rings
				playSound(SFX_RING);
			}
		}

		void drawDangers()
		{
			for (const Danger& danger : gDangers)
				danger.mGuest.draw();
		}

		void paintIcon(Kind kind, bool isDoom, Bitmap& icon)
		{
			// The best part of each, as big as it is in the game or half of that
			struct Part { uint8 mFrame; int mX, mY, mScale; };
			static const Part PARTS[(size_t)Kind::_NUM + 1] = { { 4, 72, 28, 1 }, { 5, 16, 12, 2 }, { 6, 16, 12, 1 }, { 5, 16, 30, 1 } };
			const Part& part = PARTS[isDoom ? (size_t)Kind::_NUM : (size_t)kind];
			const Art& art = ARTS[(size_t)kind];
			romsprites::RomSprite romSprite;
			romSprite.mLoads[0] = art.mLoad;
			romSprite.mPaletteLine1 = art.mPalette;
			romSprite.mParts[0].mMapping = art.mMapping;
			romSprite.mParts[0].mAttributes = art.mAttributes;
			romSprite.mParts[0].mPriority = 0x100;
			romsprites::drawFrames(romSprite, &part.mFrame, 1, [&](int, Bitmap& bitmap, const Vec2i& origin)
			{
				for (int y = 0; y < icon.getHeight(); ++y)
				{
					for (int x = 0; x < icon.getWidth(); ++x)
					{
						const int sx = (x - part.mX) * part.mScale + origin.x;
						const int sy = (y - part.mY) * part.mScale + origin.y;
						if (sx >= 0 && sy >= 0 && sx < bitmap.getWidth() && sy < bitmap.getHeight() && (bitmap.getPixel(sx, sy) >> 24) >= 0x80)
							icon.setPixel(x, y, bitmap.getPixel(sx, sy) | 0xff000000);
					}
				}
			});
		}
	}
}

#endif
