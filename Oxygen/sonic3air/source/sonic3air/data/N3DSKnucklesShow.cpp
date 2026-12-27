/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the "& Knuckles" prank (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSKnucklesShow.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSPartner.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/menu/N3DSGear.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/audio/AudioOut.h"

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
	namespace knucklesshow
	{
		namespace
		{
			const int KNUCKLES = 2;
			const float HEIGHT = 19.0f;				// Of his middle above the ground
			const float BALL_HEIGHT = 14.0f;
			const int CROWD_FROM = 200;				// Frames
			const int CROWD_UNTIL = 34 * 60;
			const int FIGHT_FROM = 38 * 60;
			const int FIGHT_FRAMES = 36 * 60;		// He gets bored then
			const int HITS = 4;
			const size_t MAX_CROWD = 7;
			const uint8 MUSIC_KNUCKLES = 0x1f;

			const uint8 SFX_JUMP = 0x62;
			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_HIM_HIT = 0x5d;
			const uint8 SFX_CHARGE = 0xab;
			const uint8 SFX_RELEASE = 0xb6;
			const uint8 SFX_FALL = 0x90;

			// Sprites, as the game counts them
			const uint8 WALK[8] = { 7, 8, 1, 2, 3, 4, 5, 6 };
			const uint8 RUN[4] = { 0x21, 0x22, 0x23, 0x24 };
			const uint8 ROLLS[8] = { 0x9a, 0x96, 0x9a, 0x97, 0x9a, 0x98, 0x9a, 0x99 };
			const uint8 CHARGES[10] = { 0x86, 0x87, 0x86, 0x88, 0x86, 0x89, 0x86, 0x8a, 0x86, 0x8b };
			const uint8 BOXES[4] = { 0xd8, 0xd9, 0xda, 0xdb };
			const uint8 PUNCH = 0xde;
			const uint8 CROUCHES[5] = { 0xda, 0xda, 0x9b, 0x9c, 0x9b };
			const uint8 GETS_UP[4] = { 0xcc, 0x9b, 0x9c, 0x9b };
			const uint8 GUARDS[3] = { 0xda, 0x9b, 0x9c };
			const uint8 GLIDES = 0xc0;
			const uint8 DROPS[2] = { 0xca, 0xcb };
			const uint8 HURT = 0x8d;

			// Out cold, with stars around his head
			const int NUM_DIZZY = 4;
			const uint8 DIZZY_FRAMES[NUM_DIZZY] = { 2, 3, 4, 5 };
			uint64 gDizzyKeys[NUM_DIZZY] = {};
			bool gDizzyFailed = false;

			inline EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			uint32 random(uint32 range)
			{
				static uint32 state = (uint32)svcGetSystemTick() | 1;
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return (state >> 4) % range;
			}

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			struct World
			{
				float mX = 0.0f, mY = 0.0f;			// The character
				float mSpeedX = 0.0f, mSpeedY = 0.0f;
				int mCameraX = 0, mCameraY = 0;
				int mWidth = 0;
				bool mInAir = false;
				bool mAttacking = false;
				bool mCanBeHurt = false;
				bool mInFront = false;
			};
			World gWorld;

			void readWorld()
			{
				EmulatorInterface& memory = emu();
				const uint8 bonus = memory.readMemory8(0xffffb02b);
				const uint8 pose = memory.readMemory8(0xffffb020);
				const bool super = memory.readMemory8(0xfffffe19) != 0;
				const bool isFree = memory.readMemory8(0xffffb005) == 0x02 && memory.readMemory8(0xffffb02e) == 0;
				gWorld.mX = (float)memory.readMemory16(0xffffb010);
				gWorld.mY = (float)memory.readMemory16(0xffffb014);
				gWorld.mSpeedX = (float)(int16)memory.readMemory16(0xffffb018) / 256.0f;
				gWorld.mSpeedY = (float)(int16)memory.readMemory16(0xffffb01a) / 256.0f;
				gWorld.mCameraX = memory.readMemory16(0xffffee80);
				gWorld.mCameraY = memory.readMemory16(0xffffee84);
				gWorld.mWidth = VideoOut::instance().getScreenWidth();
				gWorld.mInAir = (memory.readMemory8(0xffffb02a) & 0x02) != 0;
				gWorld.mInFront = (memory.readMemory8(0xffffb00a) & 0x80) != 0;
				gWorld.mAttacking = isFree && (pose == 0x02 || pose == 0x03 || memory.readMemory8(0xffffb03d) != 0 || (memory.readMemory8(0xffffb02f) == 1 && memory.readMemory8(0xffffb038) != 1) || (bonus & 0x02) != 0 || super);
				gWorld.mCanBeHurt = isFree && memory.readMemory8(0xffffb034) == 0 && (bonus & 0x02) == 0 && !super && !fairplay::isInLoop();
			}

			bool isSolid(float x, float y)		{ return robotnikraid::isSolid(roundToInt(x), roundToInt(y)); }

			bool findGround(float x, float fromY, int reach, float& outY)
			{
				for (int k = 0; k < reach; k += 2)
				{
					if (isSolid(x, fromY + (float)k))
					{
						outY = std::floor(fromY) + (float)k;
						return true;
					}
				}
				return false;
			}

			// The top of something, with enough space for him on it
			bool findPlace(float x, float fromY, int reach, float& outY)
			{
				if (x < 16.0f || isSolid(x, fromY) || !findGround(x, fromY, reach, outY))
					return false;
				return !isSolid(x, outY - 20.0f) && !isSolid(x, outY - 38.0f);
			}

			// The character bounces off, like off a boss
			void bounceOff(float fromX)
			{
				if (fairplay::isInLoop())
					return;
				const float speed = std::max(std::fabs(gWorld.mSpeedX), 2.0f) * ((gWorld.mX < fromX) ? -256.0f : 256.0f);
				emu().writeMemory16(0xffffb018, (uint16)(int16)speed);
				if (gWorld.mInAir)
					emu().writeMemory16(0xffffb01a, (uint16)(int16)(std::min(-std::fabs(gWorld.mSpeedY), -3.0f) * 256.0f));
				else
					emu().writeMemory16(0xffffb01c, (uint16)(int16)speed);
			}

			// Up in the air and tumbling, but all rings stay
			void fling(float speedX, float speedY)
			{
				EmulatorInterface& memory = emu();
				memory.writeMemory16(0xffffb018, (uint16)(int16)(speedX * 256.0f));
				memory.writeMemory16(0xffffb01a, (uint16)(int16)(speedY * 256.0f));
				memory.writeMemory16(0xffffb01c, (uint16)(int16)(speedX * 256.0f));
				memory.writeMemory8(0xffffb02a, (memory.readMemory8(0xffffb02a) | 0x02) & ~0x2c);
				memory.writeMemory8(0xffffb026, 0);
				memory.writeMemory8(0xffffb040, 0);
				memory.writeMemory8(0xffffb020, 0x0f);
				memory.writeMemory8(0xffffb034, 100);
				gWorld.mCanBeHurt = false;
			}

			// ----- All the others -----

			struct Fan
			{
				enum class Move { RUNS, GLIDES, BOXES, FALLS, KNOCKED };
				Move mMove = Move::RUNS;
				Vec2f mFeet;
				Vec2f mSpeed;
				bool mFacingLeft = false;
				int mTicks = 0;
				float mSteps = 0.0f;
				int mStays = 0;			// Until this many frames of boxing
				bool mStopped = false;	// Once is enough
			};
			std::vector<Fan> gFans;
			int gNextFan = 0;

			void addFan(int count)
			{
				Fan fan;
				const bool ahead = (random(4) != 0);
				const bool goesLeft = (std::fabs(gWorld.mSpeedX) > 1.0f) ? (gWorld.mSpeedX < 0.0f) : (random(2) == 0);
				const bool fromLeft = (ahead == goesLeft);
				fan.mFeet.x = (float)(gWorld.mCameraX + (fromLeft ? -26 : gWorld.mWidth + 26));
				fan.mFacingLeft = !fromLeft;
				// Fast enough to be seen while running along
				const float along = fromLeft ? std::max(gWorld.mSpeedX, 0.0f) : std::max(-gWorld.mSpeedX, 0.0f);
				const float speed = 2.6f + (float)random(20) * 0.1f + along;
				fan.mSpeed.x = fromLeft ? speed : -speed;
				float ground = 0.0f;
				const bool hasGround = findPlace(fan.mFeet.x, gWorld.mY - 60.0f, 190, ground) || findPlace(fan.mFeet.x, gWorld.mY - 10.0f, 140, ground);
				if (!hasGround || count % 3 == 2)
				{
					fan.mMove = Fan::Move::GLIDES;
					fan.mFeet.y = gWorld.mY - 20.0f - (float)random(70);
					fan.mSpeed.y = 0.3f;
					fan.mStays = 40 + (int)random(80);
				}
				else
				{
					fan.mFeet.y = ground;
					fan.mStays = 30 + (int)random(50);
				}
				gFans.push_back(fan);
			}

			void updateFan(Fan& fan)
			{
				++fan.mTicks;
				if (gWorld.mAttacking && fan.mMove != Fan::Move::KNOCKED && std::fabs(gWorld.mX - fan.mFeet.x) < 22.0f && std::fabs(gWorld.mY - (fan.mFeet.y - HEIGHT)) < 28.0f)
				{
					if (gWorld.mInAir && gWorld.mSpeedY > 0.0f)
						bounceOff(fan.mFeet.x);
					fan.mSpeed = Vec2f((gWorld.mX < fan.mFeet.x) ? 3.0f : -3.0f, -4.5f);
					fan.mMove = Fan::Move::KNOCKED;
					playSound(SFX_HIM_HIT);
				}
				switch (fan.mMove)
				{
					case Fan::Move::RUNS:
					{
						fan.mFeet.x += fan.mSpeed.x;
						fan.mSteps += std::fabs(fan.mSpeed.x) * 0.055f;
						float ground = 0.0f;
						if (isSolid(fan.mFeet.x, fan.mFeet.y - 18.0f))
						{
							fan.mMove = Fan::Move::FALLS;		// Over whatever it is
							fan.mSpeed.y = -7.0f;
						}
						else if (findGround(fan.mFeet.x, fan.mFeet.y - 14.0f, 32, ground))
							fan.mFeet.y = ground;
						else
						{
							fan.mMove = Fan::Move::FALLS;
							fan.mSpeed.y = -5.5f;				// Jumps off
						}
						if (!fan.mStopped && fan.mTicks > fan.mStays && fan.mMove == Fan::Move::RUNS)
						{
							fan.mStopped = true;
							fan.mTicks = 0;
							fan.mStays = 80 + (int)random(60);
							fan.mMove = Fan::Move::BOXES;
						}
						break;
					}

					case Fan::Move::BOXES:
						fan.mFacingLeft = (gWorld.mX < fan.mFeet.x);
						if (fan.mTicks > fan.mStays)
						{
							fan.mMove = Fan::Move::RUNS;
							fan.mSpeed.x = std::fabs(fan.mSpeed.x) * (fan.mFacingLeft ? -1.0f : 1.0f);
						}
						break;

					case Fan::Move::GLIDES:
						fan.mFeet += fan.mSpeed;
						if (isSolid(fan.mFeet.x, fan.mFeet.y) && !isSolid(fan.mFeet.x, fan.mFeet.y - 20.0f))
							fan.mMove = Fan::Move::RUNS;
						else if (fan.mTicks > fan.mStays && !isSolid(fan.mFeet.x, fan.mFeet.y - HEIGHT))
							fan.mMove = Fan::Move::FALLS;
						break;

					case Fan::Move::FALLS:
					{
						fan.mSpeed.y = std::min(fan.mSpeed.y + 0.22f, 9.0f);
						const float before = fan.mFeet.y;
						fan.mFeet += fan.mSpeed;
						float ground = 0.0f;
						if (fan.mSpeed.y > 0.0f && !isSolid(fan.mFeet.x, before - 16.0f) && findGround(fan.mFeet.x, before - 14.0f, roundToInt(fan.mSpeed.y) + 16, ground))
						{
							fan.mFeet.y = ground;
							fan.mSpeed.y = 0.0f;
							fan.mTicks = 0;
							fan.mMove = Fan::Move::RUNS;
						}
						break;
					}

					case Fan::Move::KNOCKED:
						fan.mSpeed.y += 0.22f;
						fan.mFeet += fan.mSpeed;
						break;
				}
			}

			bool isGone(const Vec2f& feet)
			{
				const float x = feet.x - (float)gWorld.mCameraX;
				const float y = feet.y - (float)gWorld.mCameraY;
				return x < -90.0f || x > (float)gWorld.mWidth + 90.0f || y < -120.0f || y > 340.0f;
			}

			// ----- And the one from the Hidden Palace -----

			enum class Move { AWAY, ENTERS, BOXES, GUARDS, PUNCHES, CROUCHES, JUMPS, GLIDES, DROPS, GETS_UP, CHARGES, ROLLS, HURT, BEATEN, LIES, LEAVES };
			struct Fighter
			{
				Move mMove = Move::AWAY;
				int mTicks = 0;
				int mAge = 0;
				Vec2f mFeet;
				Vec2f mSpeed;
				bool mFacingLeft = false;
				int mHits = HITS;
				int mRound = 0;
				bool mWasBeaten = false;
			};
			Fighter gFighter;
			std::string gFrom;
			int gFrames = 0;
			bool gToldAboutPunch = false;
			bool gHasMusic = false;
			uint8 gMusicBefore = 0;

			void next(Move move)
			{
				gFighter.mMove = move;
				gFighter.mTicks = 0;
			}

			void runMusicScript()
			{
				uint32 registers[16];
				for (size_t k = 0; k < 16; ++k)
					registers[k] = emu().getRegister(k);
				emu().getRegister(EmulatorInterface::Register::A0) = 0xffffb000;
				Application::instance().getSimulation().getCodeExec().executeScriptFunction("chooseFittingMusic", false);
				for (size_t k = 0; k < 16; ++k)
					emu().getRegister(k) = registers[k];
			}

			void setMusic(bool his)
			{
				if (gHasMusic == his)
					return;
				if (his)
				{
					gMusicBefore = emu().readMemory8(0xffffff91);			// level.default_music
					emu().writeMemory8(0xffffff91, MUSIC_KNUCKLES);
				}
				else if (emu().readMemory8(0xffffff91) == MUSIC_KNUCKLES)	// Otherwise it's the next act's by now
				{
					emu().writeMemory8(0xffffff91, gMusicBefore);
				}
				gHasMusic = his;
				// The act's own boss may have started in the meantime, and that one keeps his music
				const AudioPlayer& audioPlayer = AudioOut::instance().getAudioPlayer();
				const bool isPlaying = audioPlayer.isPlayingSfxIdQuietly(0x1f) || audioPlayer.isPlayingSfxIdQuietly(0xf4) || audioPlayer.isPlayingSfxIdQuietly(0xf5) || audioPlayer.isPlayingSfxIdQuietly(0xf9);
				const uint8 state = emu().readMemory8(0xffffb005);
				if ((his || isPlaying) && emu().readMemory8(0xfffff600) == 0x0c && (state == 0x02 || state == 0x04))
					runMusicScript();
			}

			void enter()
			{
				// From above, in front of them, where there's something to stand on
				gFighter.mFeet = Vec2f(gWorld.mX, (float)gWorld.mCameraY - 30.0f);
				const float side = (emu().readMemory8(0xffffb02a) & 0x01) ? -1.0f : 1.0f;
				static const float DISTANCES[6] = { 110.0f, 80.0f, -110.0f, -80.0f, 50.0f, -50.0f };
				for (float distance : DISTANCES)
				{
					float ground = 0.0f;
					const float x = gWorld.mX + distance * side;
					if (findPlace(x, gWorld.mY - 50.0f, 150, ground))
					{
						gFighter.mFeet.x = x;
						break;
					}
				}
				gFighter.mSpeed = Vec2f(0.0f, 2.0f);
				next(Move::ENTERS);
			}

			void facePlayer()		{ gFighter.mFacingLeft = (gWorld.mX < gFighter.mFeet.x); }
			float getForward()		{ return gFighter.mFacingLeft ? -1.0f : 1.0f; }
			bool isWallAhead(float distance)	{ return isSolid(gFighter.mFeet.x + getForward() * distance, gFighter.mFeet.y - 20.0f); }

			// True once he's on something solid. While falling
			bool land()
			{
				float ground = 0.0f;
				if (gFighter.mSpeed.y <= 0.0f || isSolid(gFighter.mFeet.x, gFighter.mFeet.y - 18.0f) || !findGround(gFighter.mFeet.x, gFighter.mFeet.y - 14.0f, 16, ground))
					return false;
				gFighter.mFeet.y = ground;
				return true;
			}

			// While he's on the ground. False if there isn't any
			bool stayOnGround()
			{
				float ground = 0.0f;
				if (!findGround(gFighter.mFeet.x, gFighter.mFeet.y - 14.0f, 34, ground))
					return false;
				gFighter.mFeet.y = ground;
				return true;
			}

			// Knocked away, but never out of the act: that's how he'd fall out of it
			void flyBack()
			{
				gFighter.mSpeed.y += 0.22f;
				const float x = gFighter.mFeet.x + gFighter.mSpeed.x;
				if (isSolid(x + gFighter.mSpeed.x * 2.0f, gFighter.mFeet.y - 24.0f) || x < (float)gWorld.mCameraX + 40.0f || x > (float)(gWorld.mCameraX + gWorld.mWidth) - 40.0f)
					gFighter.mSpeed.x = 0.0f;
				gFighter.mFeet += gFighter.mSpeed;
			}

			// He had some rings with him
			void giveRings()
			{
				emu().writeMemory16(0xfffffe20, (uint16)std::min((int)emu().readMemory16(0xfffffe20) + 20, 999));
				emu().writeMemory8(0xfffffe1d, 1);
				playSound(0xb3);
				gear::showNotice("Knuckles", "Ooof... take my 20 rings. You're good.");
			}

			void hitThem()
			{
				if (!gWorld.mCanBeHurt)
					return;
				fling((gWorld.mX < gFighter.mFeet.x) ? -5.0f : 5.0f, -5.5f);
				playSound(SFX_HIT);
				if (!gToldAboutPunch)
					gear::showNotice("Knuckles", "Hehehe! Is that all you've got?");
				gToldAboutPunch = true;
			}

			void takeHit()
			{
				playSound(SFX_HIM_HIT);
				bounceOff(gFighter.mFeet.x);
				gFighter.mSpeed = Vec2f((gWorld.mX < gFighter.mFeet.x) ? 3.0f : -3.0f, -3.0f);
				if (isSolid(gFighter.mFeet.x + gFighter.mSpeed.x * 4.0f, gFighter.mFeet.y - 24.0f))
					gFighter.mSpeed.x = 0.0f;
				if (--gFighter.mHits > 0)
				{
					next(Move::HURT);
					return;
				}
				gFighter.mWasBeaten = true;
				gFighter.mSpeed.y = -4.5f;
				next(Move::BEATEN);
				setMusic(false);
				RMX_LOG_INFO("Knuckles show: he's beaten");
			}

			// The two of them touch, maybe
			void touch(bool dangerous, bool open)
			{
				if (std::fabs(gWorld.mX - gFighter.mFeet.x) > 24.0f || std::fabs(gWorld.mY - (gFighter.mFeet.y - HEIGHT)) > 32.0f)
					return;
				if (gWorld.mAttacking && open)
				{
					if (gFighter.mMove == Move::BOXES && !gWorld.mInAir)
					{
						// He sees a spin dash coming
						bounceOff(gFighter.mFeet.x);
						facePlayer();
						gFighter.mSpeed.x = getForward() * -2.75f;
						playSound(SFX_HIT);
						next(Move::GUARDS);
						return;
					}
					takeHit();
					return;
				}
				if (dangerous)
					hitThem();
			}

			// False once he's gone
			bool updateFighter()
			{
				Fighter& he = gFighter;
				++he.mTicks;
				++he.mAge;
				const bool isDone = (he.mMove == Move::BEATEN || he.mMove == Move::LIES || he.mMove == Move::LEAVES);
				if (!isDone && he.mAge > FIGHT_FRAMES && (he.mMove == Move::BOXES || he.mMove == Move::GETS_UP))
				{
					gear::showNotice("Knuckles", "I'm bored. Come back when you can fight!");
					setMusic(false);
					next(Move::LEAVES);
				}
				if (std::fabs(he.mFeet.x - gWorld.mX) > 460.0f || std::fabs(he.mFeet.y - gWorld.mY) > 330.0f)
				{
					if (isDone)
					{
						if (he.mMove == Move::BEATEN)
							giveRings();
						return false;
					}
					enter();
				}
				switch (he.mMove)
				{
					case Move::ENTERS:
						he.mSpeed.y = std::min(he.mSpeed.y + 0.22f, 8.0f);
						he.mFeet.y += he.mSpeed.y;
						facePlayer();
						if (land())
							next(Move::BOXES);
						break;

					case Move::BOXES:
						facePlayer();
						if (!stayOnGround())
						{
							he.mSpeed = Vec2f(0.0f, 0.0f);
							next(Move::DROPS);
							break;
						}
						touch(false, true);
						if (he.mMove != Move::BOXES)
							break;
						if (gWorld.mCanBeHurt && !gWorld.mAttacking && std::fabs(gWorld.mX - he.mFeet.x) < 30.0f && std::fabs(gWorld.mY - he.mFeet.y + HEIGHT) < 30.0f)
						{
							next(Move::PUNCHES);
							break;
						}
						if (he.mTicks > 55)
						{
							++he.mRound;
							next((he.mRound % 3 == 0) ? Move::CHARGES : Move::CROUCHES);
						}
						break;

					case Move::GUARDS:
						he.mSpeed.x *= 0.92f;
						if (!isSolid(he.mFeet.x + he.mSpeed.x * 4.0f, he.mFeet.y - 20.0f))
							he.mFeet.x += he.mSpeed.x;
						stayOnGround();
						if (he.mTicks > 32)
							next(Move::CROUCHES);
						break;

					case Move::PUNCHES:
						if (he.mTicks == 6)
							hitThem();
						if (he.mTicks > 18)
							next(Move::BOXES);
						break;

					case Move::CROUCHES:
						facePlayer();
						touch(false, true);
						if (he.mMove == Move::CROUCHES && he.mTicks > 18)
						{
							he.mSpeed = Vec2f(0.0f, (random(3) == 0) ? -5.25f : -6.0f);
							playSound(SFX_JUMP);
							next(Move::JUMPS);
						}
						break;

					case Move::JUMPS:
						he.mSpeed.y += 0.22f;
						if (isSolid(he.mFeet.x, he.mFeet.y - 38.0f))
							he.mSpeed.y = 0.0f;
						he.mFeet.y += he.mSpeed.y;
						touch(true, false);
						if (he.mSpeed.y >= 0.0f)
						{
							facePlayer();
							he.mSpeed = Vec2f(getForward() * 4.0f, 0.5f);
							next(Move::GLIDES);
						}
						break;

					case Move::GLIDES:
						he.mFeet += he.mSpeed;
						touch(true, gWorld.mY < he.mFeet.y - 34.0f);		// From above only
						if (he.mMove != Move::GLIDES)
							break;
						if (isWallAhead(12.0f) || (gWorld.mX - he.mFeet.x) * getForward() < -48.0f || he.mTicks > 100 || isSolid(he.mFeet.x, he.mFeet.y))
						{
							he.mFacingLeft = !he.mFacingLeft;
							he.mSpeed = Vec2f(0.0f, 1.0f);
							next(Move::DROPS);
						}
						break;

					case Move::DROPS:
						he.mSpeed.y = std::min(he.mSpeed.y + 0.22f, 8.0f);
						he.mFeet.y += he.mSpeed.y;
						touch(false, true);
						if (he.mMove == Move::DROPS && land())
							next(Move::GETS_UP);
						break;

					case Move::GETS_UP:
						touch(false, true);
						if (he.mMove == Move::GETS_UP && he.mTicks > 20)
							next(Move::BOXES);
						break;

					case Move::CHARGES:
						facePlayer();
						if (he.mTicks % 16 == 1)
							playSound(SFX_CHARGE);
						touch(true, false);
						if (he.mTicks > 58)
						{
							he.mSpeed = Vec2f(getForward() * 8.0f, 0.0f);
							playSound(SFX_RELEASE);
							next(Move::ROLLS);
						}
						break;

					case Move::ROLLS:
						he.mSpeed.x -= getForward() * 0.0625f;
						he.mFeet.x += he.mSpeed.x;
						touch(true, false);
						if (!stayOnGround())
						{
							he.mSpeed.y = 1.0f;
							he.mSpeed.x = 0.0f;
							next(Move::DROPS);
						}
						else if (isWallAhead(16.0f) || he.mSpeed.x * getForward() < 1.0f || (gWorld.mX - he.mFeet.x) * getForward() < -150.0f)
						{
							he.mFacingLeft = !he.mFacingLeft;
							next(Move::BOXES);
						}
						break;

					case Move::HURT:
						flyBack();
						if (land())
							next((random(2) == 0) ? Move::CHARGES : Move::CROUCHES);
						break;

					case Move::BEATEN:
						flyBack();
						if (land())
						{
							playSound(SFX_FALL);
							next(Move::LIES);
							giveRings();
						}
						else if (he.mTicks > 110)			// Into a pit
						{
							giveRings();
							return false;
						}
						break;

					case Move::LIES:
						if (he.mTicks > 200)
							next(Move::LEAVES);
						break;

					case Move::LEAVES:
						if (he.mTicks == 1)
						{
							playSound(SFX_JUMP);
							he.mSpeed = Vec2f(getForward() * 3.0f, -7.0f);
						}
						he.mSpeed.y = (he.mSpeed.y > 0.0f) ? 0.4f : (he.mSpeed.y + 0.22f);		// And glides away
						he.mFeet += he.mSpeed;
						if (he.mTicks > 260 || isGone(he.mFeet))
							return false;
						break;

					default:
						break;
				}
				return true;
			}

			void prepareDizzy()
			{
				if (gDizzyFailed || (gDizzyKeys[0] != 0 && SpriteCollection::instance().hasSprite(gDizzyKeys[0])))
					return;
				const romsprites::RomSprite sprite = { { { romsprites::ArtLoad::Type::OBJECT_FRAME, 0x067078, 0, 0x172406 } }, 0x066912, { { 0x066f36, 0x2000, 0, 0, 0, 0x100 } } };
				gDizzyFailed = !romsprites::drawFrames(sprite, DIZZY_FRAMES, NUM_DIZZY, [](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					gDizzyKeys[index] = rmx::getMurmur2_64(String(0, "n3ds_dizzy_knuckles_%d", index));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gDizzyKeys[index]);
					ComponentSprite& component = *static_cast<ComponentSprite*>(item.mSprite);
					component.accessBitmap() = bitmap;
					component.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				});
				if (gDizzyFailed)
					RMX_LOG_INFO("Knuckles show: no sprites of him lying around");
			}

			void drawFighter()
			{
				const Fighter& he = gFighter;
				if (he.mMove == Move::AWAY)
					return;
				uint8 sprite = HURT;
				bool isBall = false;
				switch (he.mMove)
				{
					case Move::ENTERS:
					case Move::JUMPS:
					case Move::ROLLS:
						sprite = ROLLS[(he.mTicks / 2) & 7];
						isBall = true;
						break;
					case Move::BOXES:	 sprite = BOXES[(he.mTicks / 5) & 3];								break;
					case Move::GUARDS:	 sprite = GUARDS[std::min(he.mTicks / 5, 2)];						break;
					case Move::PUNCHES:	 sprite = (he.mTicks < 5) ? BOXES[2] : PUNCH;						break;
					case Move::CROUCHES: sprite = CROUCHES[std::min(he.mTicks / 4, 4)];						break;
					case Move::GLIDES:	 sprite = GLIDES;													break;
					case Move::DROPS:	 sprite = DROPS[std::min(he.mTicks / 6, 1)];						break;
					case Move::GETS_UP:	 sprite = GETS_UP[std::min(he.mTicks / 5, 3)];						break;
					case Move::CHARGES:	 sprite = (he.mTicks < 8) ? 0x9b : CHARGES[(he.mTicks / 2) % 10];	break;
					case Move::LEAVES:	 sprite = (he.mSpeed.y > 0.0f) ? GLIDES : ROLLS[(he.mTicks / 2) & 7]; isBall = (he.mSpeed.y <= 0.0f);	break;
					case Move::LIES:
						if (!gDizzyFailed && gDizzyKeys[0] != 0)
						{
							const uint64 key = gDizzyKeys[(he.mTicks / 5) % NUM_DIZZY];
							const Vec2i position(roundToInt(he.mFeet.x) - (int)emu().readMemory16(0xffffee80), roundToInt(he.mFeet.y - HEIGHT) - (int)emu().readMemory16(0xffffee84));
							RenderParts::instance().getSpriteManager().drawCustomSprite(key, position, 0, (he.mFacingLeft ? 0x01 : 0x00) | (gWorld.mInFront ? 0x40 : 0x00), 0x9eff, Color::WHITE);
							return;
						}
						sprite = 0x9b;
						break;
					default:
						break;
				}
				partner::drawCharacter(KNUCKLES, he.mFeet - Vec2f(0.0f, isBall ? BALL_HEIGHT : HEIGHT), sprite, he.mFacingLeft, gWorld.mInFront, 0, (uint16)he.mAge, 0x99960000);
			}
		}


		void start(const std::string& from)
		{
			clear();
			gFrom = from;
			partner::start(KNUCKLES, LONGEST);
		}

		bool update()
		{
			readWorld();
			++gFrames;
			if (gFrames == 1)
				prepareDizzy();

			// More and more of them
			if (gFrames >= CROWD_FROM && gFrames < CROWD_UNTIL && --gNextFan <= 0)
			{
				const int progress = gFrames - CROWD_FROM;
				if (gFans.size() < std::min<size_t>(2 + (size_t)(progress / 300), MAX_CROWD))
					addFan(progress / 7);
				gNextFan = std::max(110 - progress / 16, 24);
			}
			for (Fan& fan : gFans)
				updateFan(fan);
			gFans.erase(std::remove_if(gFans.begin(), gFans.end(), [](const Fan& fan) { return isGone(fan.mFeet); }), gFans.end());

			if (gFrames < FIGHT_FROM)
				return true;
			if (gFrames == FIGHT_FROM)
			{
				gear::showNotice("Knuckles", "ENOUGH! There's only ONE Knuckles. Fight me!");
				setMusic(true);
				partner::leave();
			}
			if (gFrames < FIGHT_FROM + 90)
				return true;
			if (gFrames == FIGHT_FROM + 90)
				enter();
			return updateFighter();
		}

		void draw()
		{
			readWorld();
			uint32 tag = 0x99950000;
			for (const Fan& fan : gFans)
			{
				uint8 sprite = HURT;
				bool isBall = false;
				switch (fan.mMove)
				{
					case Fan::Move::RUNS:	sprite = (std::fabs(fan.mSpeed.x) >= 5.5f) ? RUN[(int)(fan.mSteps * 1.5f) & 3] : WALK[(int)(fan.mSteps * 2.0f) & 7];	break;
					case Fan::Move::BOXES:	sprite = BOXES[(fan.mTicks / 5) & 3];		break;
					case Fan::Move::GLIDES:	sprite = GLIDES;							break;
					case Fan::Move::FALLS:	sprite = ROLLS[(fan.mTicks / 2) & 7]; isBall = true;	break;
					default:	break;
				}
				partner::drawCharacter(KNUCKLES, fan.mFeet - Vec2f(0.0f, isBall ? BALL_HEIGHT : HEIGHT), sprite, fan.mFacingLeft, gWorld.mInFront, 0, (uint16)fan.mTicks, tag);
				tag += 0x10;
			}
			drawFighter();
		}

		void clear()
		{
			setMusic(false);
			if (gFrames > 0)
				partner::leave();
			gFans.clear();
			gFighter = Fighter();
			gFrames = 0;
			gNextFan = 0;
			gToldAboutPunch = false;
		}

		bool hasOwnMusic()
		{
			return gHasMusic;
		}
	}
}

#endif
