/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: enemies and things that only live in the zones made up for the Act Machine (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeLocals.h"
#include "sonic3air/data/N3DSMadeLocalsArt.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSMadeMusic.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace madelocals
	{
		namespace
		{
			using madeact::Act;
			using madeact::Visitor;
			typedef madeact::VisitorKind Kind;

			const int NUM_KINDS = (int)Kind::_NUM - madeact::NUM_FOREIGN_KINDS;
			const int MOST_FRAMES = 12;
			uint64 gKeys[NUM_KINDS][MOST_FRAMES] = {};

			const int NEAR = 110;					// Around the screen; whoever is further away sleeps
			const int FAR = 420;					// And whoever is even further away goes back home
			const uint8 SFX_RING = 0x33, SFX_MANY_RINGS = 0xb3, SFX_BOUNCE = 0x87, SFX_SPRING = 0xb1, SFX_CLANK = 0x6e, SFX_BURST = 0x6f, SFX_SHOT = 0x4d, SFX_DROP = 0x67;
			const uint16 BEHIND = 0x9b00, NORMAL = 0x9d00, SHOTS = 0x9d08, FRONT = 0xa800;

			// The row of keys
			const int NUM_NOTES = 6;
			const int NOTE_DISTANCE = 27;
			const int NOTE_TOP = 47;
			const int SCALE_TIME = 300;				// Whoever plays all of them within that time gets something

			const float AXLE = 98.0f, BLADE = 51.0f;		// How high the axe hangs, and how far down the middle of its blade is
			const int TOWER = 96, PAD = 38;
			const int BEAT = 30;

			struct State
			{
				Vec2f mPosition;					// Its feet, or the middle of those that fly
				Vec2f mSpeed;
				bool mToRight = false;
				bool mAwake = false;
				bool mGone = false;					// Until the act starts again
				int mTicks = 0;						// Since it woke up
				int mState = 0, mSince = 0;			// What it's doing, and for how long
				int mCount = 0;
				uint8 mPlayed = 0;
				uint8 mDown[NUM_NOTES] = { 0 };
				Vec2f mShot, mShotSpeed;
				int mShotTicks = 0;
			};
			std::vector<State> gStates;				// In the same order as in the act
			int gTicks = 0;

			struct Character
			{
				float mX = 0.0f, mY = 0.0f;			// Its middle
				int mSpeedX = 0, mSpeedY = 0;
				bool mIsInAir = false;
				bool mCanBePushed = false;			// Not in a loop, or held by something else
				bool mIsAlive = false;
			};

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			inline bool isLocal(const Visitor& visitor)  { return (int)visitor.mKind >= madeact::NUM_FOREIGN_KINDS; }

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}

			void giveRings(int count)
			{
				emu().writeMemory16(0xfffffe20, (uint16)std::min((int)emu().readMemory16(0xfffffe20) + count, 999));
				emu().writeMemory8(0xfffffe1d, emu().readMemory8(0xfffffe1d) | 0x80);
				playSound((count >= 10) ? SFX_MANY_RINGS : SFX_RING);
			}

			void throwUp(Character& character, int speed)
			{
				// Whoever comes rolling stays a ball, everybody else flies up like from a spring
				const uint8 flags = emu().readMemory8(0xffffb02a);
				emu().writeMemory16(0xffffb01a, (uint16)(int16)-speed);
				emu().writeMemory8(0xffffb02a, (uint8)((flags | 0x02) & ~0x38));
				emu().writeMemory8(0xffffb040, 0);
				if ((flags & 0x04) == 0)
					emu().writeMemory8(0xffffb020, 0x10);
				character.mSpeedY = -speed;
				character.mIsInAir = true;
			}

			void pushBack(const Character& character, float x)
			{
				const int16 speed = (character.mX < x) ? -0x400 : 0x400;
				emu().writeMemory16(0xffffb018, (uint16)speed);
				emu().writeMemory16(0xffffb01c, (uint16)speed);
				if (character.mIsInAir)
					emu().writeMemory16(0xffffb01a, (uint16)(int16)-0x300);
			}

			void hurt(const Character& character, float x)
			{
				if (eggrobos::canCharacterBeHurt() && !fairplay::isInLoop())
					robotnikraid::hurtCharacter(character.mX < x);
			}

			int getGround(const Act& act, const Visitor& home, int x)
			{
				const std::vector<int16_t>& heights = (home.mLayer >= 0) ? act.mSurface[home.mLayer] : act.mGround;
				return (x >= 0 && x < (int)heights.size()) ? heights[(size_t)x] : -1;
			}

			// False at the end of its way: not down a cliff or up a wall, and not too far away
			bool walk(const Act& act, const Visitor& home, State& state, float speed, int reach)
			{
				const float x = state.mPosition.x + speed;
				const int ahead = roundToInt(x) + ((speed > 0.0f) ? 10 : -10);
				const int ground = getGround(act, home, ahead);
				const bool isFree = (std::abs(roundToInt(x) - home.mX) <= reach && ground > 0 && std::abs((float)ground - state.mPosition.y) <= 10.0f);
				if (isFree)
					state.mPosition.x = x;
				const int here = getGround(act, home, roundToInt(state.mPosition.x));
				if (here > 0)
					state.mPosition.y = (float)here;
				return isFree;
			}

			void setState(State& state, int newState)
			{
				state.mState = newState;
				state.mSince = 0;
			}

			float forward(const State& state, float speed)  { return state.mToRight ? speed : -speed; }

			// Whether somebody touches it, and what comes from that. "up" is how far its middle is above its position
			enum class Guard { NONE, FRONT };
			bool fight(State& state, const Character& character, float up, float halfWidth, float halfHeight, Guard guard = Guard::NONE)
			{
				const float dx = character.mX - state.mPosition.x;
				const float dy = character.mY - (state.mPosition.y - up);
				if (std::fabs(dx) >= halfWidth + 9.0f || std::fabs(dy) >= halfHeight + 15.0f || !character.mIsAlive)
					return false;
				if (eggrobos::isCharacterAttacking())
				{
					const bool isInFront = ((dx > 0.0f) == state.mToRight && std::fabs(dx) > halfWidth * 0.5f && dy > -halfHeight - 4.0f);
					if (guard == Guard::FRONT && isInFront)
					{
						if (state.mCount == 0)
							playSound(SFX_CLANK);
						state.mCount = 10;
						pushBack(character, state.mPosition.x);
						return false;
					}
					state.mGone = true;
					eggrobos::popBadnik(roundToInt(state.mPosition.x), roundToInt(state.mPosition.y - up));
					return true;
				}
				hurt(character, state.mPosition.x);
				return false;
			}

			void shoot(State& state, const Vec2f& from, const Vec2f& speed)
			{
				state.mShot = from;
				state.mShotSpeed = speed;
				state.mShotTicks = 1;
			}

			bool isLandingOn(const Character& character, float x, float top, float halfWidth)
			{
				const float dy = character.mY - top;
				return character.mIsInAir && character.mSpeedY > 0 && character.mCanBePushed && std::fabs(character.mX - x) < halfWidth && dy > -26.0f && dy < 8.0f;
			}

			float getNoteX(const Visitor& visitor, int index)  { return (float)visitor.mX + ((float)index - (float)(NUM_NOTES - 1) * 0.5f) * (float)NOTE_DISTANCE; }

			float getBladeAngle(const Visitor& visitor)  { return std::sin((float)(gTicks + visitor.mX * 3) * 0.042f) * 0.96f; }

			void updateNotes(const Act& act, const Visitor& visitor, State& state, Character& character)
			{
				if (state.mSince > SCALE_TIME)
					state.mPlayed = 0;
				for (int k = 0; k < NUM_NOTES; ++k)
				{
					if (state.mDown[k] > 0)
						--state.mDown[k];
					const float x = getNoteX(visitor, k);
					const int ground = getGround(act, visitor, roundToInt(x));
					if (ground <= 0 || state.mDown[k] > 8)
						continue;
					const float top = (float)(ground - NOTE_TOP);
					const bool isOnTop = isLandingOn(character, x, top, 15.0f);
					// Whoever just runs past them plays them as well
					const bool isPassing = (character.mIsAlive && std::fabs(character.mX - x) < 10.0f && character.mY > top - 10.0f && character.mY < (float)ground && std::abs(character.mSpeedX) > 0x100);
					if (!isOnTop && !(isPassing && state.mDown[k] == 0))
						continue;
					state.mDown[k] = 22;
					mademusic::playKey(k, 0.4f, x, top - 8.0f);
					if (isOnTop)
						throwUp(character, 0x5c0);
					if (state.mPlayed == 0)
						state.mSince = 0;
					state.mPlayed |= (1 << k);
					if (state.mPlayed == (1 << NUM_NOTES) - 1 && state.mCount == 0)
					{
						state.mCount = 1;			// Once in each act
						giveRings(10);
					}
				}
			}

			void updateOne(const Act& act, const Visitor& visitor, State& state, Character& character)
			{
				++state.mTicks;
				++state.mSince;
				const float dx = character.mX - state.mPosition.x;
				const float dy = character.mY - state.mPosition.y;
				if (state.mShotTicks > 0)
				{
					++state.mShotTicks;
					state.mShot += state.mShotSpeed;
				}
				switch (visitor.mKind)
				{
					case Kind::NOTES:
						updateNotes(act, visitor, state, character);
						break;

					case Kind::CYMBAL:
					case Kind::SAPLING:
					case Kind::CUSHION:
					{
						// Each of them throws up whoever lands on it, harder after a deep fall
						const float top = state.mPosition.y - ((visitor.mKind == Kind::CYMBAL) ? 46.0f : (visitor.mKind == Kind::SAPLING) ? 40.0f : 20.0f);
						if (state.mState > 0 && state.mSince > 44)
							setState(state, 0);
						if (isLandingOn(character, state.mPosition.x, top, (visitor.mKind == Kind::CYMBAL) ? 38.0f : (visitor.mKind == Kind::SAPLING) ? 22.0f : 32.0f))
						{
							state.mToRight = (character.mX > state.mPosition.x);
							throwUp(character, (character.mSpeedY >= 0x760) ? 0x880 : 0x7a0);
							setState(state, 1);
							playSound((visitor.mKind == Kind::SAPLING) ? SFX_SPRING : SFX_BOUNCE);
							if (visitor.mKind == Kind::CYMBAL)
								mademusic::playCrash(state.mPosition.x, top - 8.0f);
						}
						break;
					}

					case Kind::METRONOME:
					{
						// A step with each beat
						const int beat = state.mTicks % BEAT;
						if (beat == 0)
							mademusic::playKey(((state.mTicks / BEAT) & 1) ? 0 : 4, 0.13f, -1.0f, -1.0f);
						if (beat < 9 && !walk(act, visitor, state, forward(state, 1.6f), 90))
							state.mToRight = !state.mToRight;
						fight(state, character, 25.0f, 15.0f, 20.0f);
						break;
					}

					case Kind::DRUMBUG:
					{
						if (state.mState == 0 && state.mSince > 44)
						{
							state.mToRight = (dx > 0.0f);
							setState(state, 1);
						}
						else if (state.mState == 1 && state.mSince > 14)
						{
							state.mSpeed = Vec2f(forward(state, 1.5f), -4.4f);
							setState(state, 2);
						}
						else if (state.mState == 2)
						{
							const float height = state.mPosition.y + state.mSpeed.y;
							state.mSpeed.y += 0.22f;
							const Vec2f before = state.mPosition;
							const int here = getGround(act, visitor, roundToInt(before.x));
							const int there = getGround(act, visitor, roundToInt(before.x + state.mSpeed.x * 6.0f));
							if (here > 0 && there > 0 && std::abs(here - there) < 14 && std::abs(roundToInt(before.x + state.mSpeed.x) - visitor.mX) < 100)
								state.mPosition.x += state.mSpeed.x;
							const int ground = getGround(act, visitor, roundToInt(state.mPosition.x));
							state.mPosition.y = height;
							if (state.mSpeed.y > 0.0f && ground > 0 && height >= (float)ground)
							{
								state.mPosition.y = (float)ground;
								setState(state, 0);
								mademusic::playThump(0.3f);
							}
						}
						// It's a drum: whoever lands on its skin only flies up again
						if (isLandingOn(character, state.mPosition.x, state.mPosition.y - 32.0f, 22.0f))
						{
							throwUp(character, 0x7a0);
							mademusic::playThump(0.5f);
							playSound(SFX_BOUNCE);
							if (state.mState != 2)
								setState(state, 1);
							break;
						}
						fight(state, character, 14.0f, 17.0f, 11.0f);
						break;
					}

					case Kind::HORN:
					{
						const int clock = state.mTicks % 170;
						state.mPosition.y = (float)(visitor.mY - visitor.mUp) + std::sin((float)state.mTicks * 0.05f) * 7.0f;
						if (clock < 110)
						{
							state.mToRight = (dx > 0.0f);
							const float x = clamp(state.mPosition.x + clamp(dx - forward(state, 80.0f), -0.8f, 0.8f), (float)visitor.mX - 70.0f, (float)visitor.mX + 70.0f);
							state.mPosition.x = x;
						}
						setState(state, (clock >= 126 && clock < 150) ? 1 : 0);
						if (clock == 130 && std::fabs(dx) < 230.0f)
						{
							const Vec2f from = state.mPosition + Vec2f(forward(state, 26.0f), 0.0f);
							Vec2f way(character.mX - from.x, character.mY - from.y);
							const float length = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
							way.x = forward(state, std::max(std::fabs(way.x) / length, 0.5f));
							shoot(state, from, Vec2f(way.x * 1.9f, clamp(way.y / length, -0.8f, 0.8f) * 1.9f));
							mademusic::playToot();
							playSound(SFX_SHOT);
						}
						fight(state, character, 0.0f, 17.0f, 11.0f);
						break;
					}

					case Kind::PILE:
						if (state.mState > 0)
							break;
						if (std::fabs(dx) < 30.0f && dy > -34.0f && dy < 4.0f && character.mIsAlive && (eggrobos::isCharacterAttacking() || std::abs(character.mSpeedX) > 0x500))
						{
							state.mToRight = (character.mSpeedX > 0);
							setState(state, 1);
							playSound(SFX_BURST);
							if (((visitor.mX >> 4) % 3) == 0)
								giveRings(5);			// Somebody has lost them in there
						}
						break;

					case Kind::PENGUIN:
						if (state.mState == 0)
						{
							if (!walk(act, visitor, state, forward(state, 0.45f), 60))
								state.mToRight = !state.mToRight;
							if (state.mSince > 40 && std::fabs(dx) < 170.0f && std::fabs(dy) < 70.0f)
							{
								state.mToRight = (dx > 0.0f);
								setState(state, 1);
							}
						}
						else if (state.mState == 1)
						{
							// First a little jump, and then off it goes
							if (state.mSince > 16 && (!walk(act, visitor, state, forward(state, 3.1f), 190) || state.mSince > 100))
								setState(state, 2);
						}
						else if (state.mSince > 50)
						{
							state.mToRight = (visitor.mX > roundToInt(state.mPosition.x));
							if (std::abs(visitor.mX - roundToInt(state.mPosition.x)) < 60 || !walk(act, visitor, state, forward(state, 0.7f), 200))
								setState(state, 0);
						}
						fight(state, character, (state.mState == 1) ? 12.0f : 19.0f, (state.mState == 1) ? 18.0f : 11.0f, (state.mState == 1) ? 9.0f : 16.0f);
						break;

					case Kind::PLOW:
					case Kind::KNIGHT:
					{
						// Hard in front, so jump over it
						const bool isPlow = (visitor.mKind == Kind::PLOW);
						if (state.mCount > 0)
							--state.mCount;
						if (state.mState == 0)
						{
							if (!walk(act, visitor, state, forward(state, isPlow ? 1.1f : 0.6f), isPlow ? 110 : 80))
								setState(state, 1);
						}
						else if (state.mSince > 30)
						{
							state.mToRight = !state.mToRight;
							setState(state, 0);
						}
						fight(state, character, isPlow ? 19.0f : 24.0f, isPlow ? 24.0f : 15.0f, isPlow ? 15.0f : 20.0f, Guard::FRONT);
						break;
					}

					case Kind::AXE:
					{
						const float angle = getBladeAngle(visitor);
						const float x = state.mPosition.x + std::sin(angle) * BLADE;
						const float y = state.mPosition.y - AXLE + std::cos(angle) * BLADE;
						// Rolling, one fits below it
						if (std::fabs(character.mX - x) < 26.0f && std::fabs(character.mY - y) < 30.0f)
							hurt(character, x);
						break;
					}

					case Kind::CHEST:
						if (state.mState == 0 && std::fabs(dx) < 27.0f && dy > -56.0f && dy < 0.0f && character.mIsAlive && eggrobos::isCharacterAttacking())
						{
							setState(state, 1);
							giveRings(10);
							if (character.mIsInAir && character.mSpeedY > 0)
								throwUp(character, 0x400);
						}
						break;

					case Kind::CANDLE:
					{
						const int clock = state.mTicks % 160;
						state.mToRight = (dx > 0.0f);
						state.mPosition.x = clamp(state.mPosition.x + clamp(dx * 0.03f, -1.0f, 1.0f), (float)visitor.mX - 110.0f, (float)visitor.mX + 110.0f);
						state.mPosition.y = (float)(visitor.mY - visitor.mUp) + std::sin((float)state.mTicks * 0.07f) * 9.0f;
						if (clock == 130 && std::fabs(dx) < 150.0f)
						{
							shoot(state, state.mPosition + Vec2f(0.0f, 22.0f), Vec2f(0.0f, 0.4f));
							playSound(SFX_DROP);
						}
						if (state.mShotTicks > 0)
						{
							const int ground = getGround(act, visitor, roundToInt(state.mShot.x));
							state.mShotSpeed.y = std::min(state.mShotSpeed.y + 0.10f, 4.0f);
							if (ground > 0 && state.mShot.y >= (float)ground - 9.0f)
							{
								// There, it burns a little longer
								state.mShot.y = (float)ground - 9.0f;
								state.mShotSpeed.y = 0.0f;
								state.mShotTicks = std::max(state.mShotTicks, 110);
							}
						}
						fight(state, character, -2.0f, 11.0f, 17.0f);
						break;
					}

					case Kind::STRIKER:
					{
						const float pad = state.mPosition.x - (float)PAD;
						if (state.mState > 0 && state.mSince > 80)
							setState(state, 0);
						if (isLandingOn(character, pad, state.mPosition.y - 12.0f, 24.0f))
						{
							// The harder somebody lands on it, the higher the weight goes. And not only the weight
							const int speed = character.mSpeedY;
							state.mSpeed.x = saturate((float)speed / 1900.0f);
							setState(state, 1);
							throwUp(character, clamp(speed + 0x120, 0x600, 0xa00));
							playSound(SFX_SPRING);
						}
						if (state.mState == 1 && state.mSince == 12 && state.mSpeed.x >= 0.95f)
						{
							playSound(SFX_CLANK);
							if (state.mCount == 0)
								giveRings(10);
							state.mCount = 1;
						}
						break;
					}

					case Kind::JACK:
					{
						if (state.mState == 0 && state.mSince > 50 && std::fabs(dx) < 90.0f && std::fabs(dy) < 110.0f)
						{
							state.mToRight = (dx > 0.0f);
							setState(state, 1);
							playSound(SFX_SPRING);
						}
						else if (state.mState == 1 && state.mSince > 110)
							setState(state, 0);
						fight(state, character, (state.mState == 1) ? 46.0f : 18.0f, 15.0f, (state.mState == 1) ? 40.0f : 15.0f);
						break;
					}

					case Kind::MOUSE:
					{
						if (state.mState == 0)
						{
							const bool isAhead = ((dx > 0.0f) == state.mToRight && std::fabs(dx) < 150.0f && std::fabs(dy) < 60.0f);
							if (!walk(act, visitor, state, forward(state, isAhead ? 3.0f : 1.9f), 130))
								setState(state, 1);
						}
						else if (state.mSince > 36)
						{
							state.mToRight = !state.mToRight;
							setState(state, 0);
						}
						fight(state, character, 14.0f, 18.0f, 10.0f);
						break;
					}

					default:
						break;
				}
				if (state.mShotTicks > 0)
				{
					if (std::fabs(character.mX - state.mShot.x) < 14.0f && std::fabs(character.mY - state.mShot.y) < 20.0f && character.mIsAlive)
						hurt(character, state.mShot.x);
					if (state.mShotTicks > 150)
						state.mShotTicks = 0;
				}
			}

			void addPicture(Kind kind, int frame, float x, float y, uint16 queue, int cameraX, int cameraY, bool flip = false, const Color& color = Color::WHITE)
			{
				const uint64 key = gKeys[(int)kind - madeact::NUM_FOREIGN_KINDS][frame];
				if (key != 0)
					RenderParts::instance().getSpriteManager().drawCustomSprite(key, Vec2i(roundToInt(x) - cameraX, roundToInt(y) - cameraY), 0, flip ? 0x01 : 0x00, queue, color);
			}

			void drawOne(const Act& act, const Visitor& visitor, const State& state, int cameraX, int cameraY)
			{
				const Kind kind = visitor.mKind;
				const float x = state.mPosition.x, y = state.mPosition.y;
				const auto add = [&](int frame, float px, float py, uint16 queue = NORMAL)  { addPicture(kind, frame, px, py, queue, cameraX, cameraY, state.mToRight); };
				const auto addStill = [&](int frame, float px, float py, uint16 queue = NORMAL)  { addPicture(kind, frame, px, py, queue, cameraX, cameraY); };
				switch (kind)
				{
					case Kind::NOTES:
						for (int k = 0; k < NUM_NOTES; ++k)
						{
							const float there = getNoteX(visitor, k);
							const int ground = getGround(act, visitor, roundToInt(there));
							if (ground > 0)
								addStill(k + ((state.mDown[k] > 12) ? NUM_NOTES : 0), there, (float)ground + 1.0f, BEHIND);
						}
						break;

					case Kind::CYMBAL:
						addStill((state.mState == 0) ? 0 : ((state.mSince / 5) % 4 == 1) ? 0 : ((state.mSince / 5) % 4 == 3) ? 0 : (((state.mSince / 10) & 1) != 0) == state.mToRight ? 2 : 1, x, y + 1.0f);
						break;

					case Kind::SAPLING:
						addPicture(kind, (state.mState == 0) ? 0 : (state.mSince < 9) ? 1 : (state.mSince < 32 && ((state.mSince / 6) & 1) != 0) ? 2 : 0, x, y + 2.0f, NORMAL, cameraX, cameraY, (state.mState > 0) && !state.mToRight);
						break;

					case Kind::CUSHION:
						addStill((state.mState > 0 && state.mSince < 9) ? 1 : 0, x, y + 1.0f);
						break;

					case Kind::METRONOME:
					{
						const float swing = std::cos((float)state.mTicks * 3.1416f / (float)BEAT);
						const int beat = state.mTicks % BEAT;
						addStill(clamp(roundToInt(swing * 2.4f), -2, 2) + 2, x, y + 1.0f - ((beat < 9) ? (std::sin((float)beat * 0.349f) * 4.0f) : 0.0f));
						break;
					}

					case Kind::DRUMBUG:
						addStill((state.mState == 2) ? 2 : (state.mState == 1) ? 1 : 0, x, y + 1.0f);
						break;

					case Kind::HORN:
						add((state.mState == 1) ? 2 : ((state.mTicks / 5) & 1), x, y);
						if (state.mShotTicks > 0)
							addStill(3 + ((visitor.mX >> 4) & 1), state.mShot.x, state.mShot.y + std::sin((float)state.mShotTicks * 0.25f) * 4.0f, SHOTS);
						break;

					case Kind::PILE:
						if (state.mState == 0)
							addStill(0, x, y + 1.0f, FRONT);
						for (int k = 0; k < 9 && state.mState > 0 && state.mSince < 46; ++k)
						{
							const float age = (float)state.mSince;
							const float speedX = (float)((k * 5) % 9 - 4) * 0.62f + (state.mToRight ? 1.5f : -1.5f);
							addStill(1 + (k & 1), x + (float)(k * 7 - 28) + speedX * age, y - 10.0f - (float)(2 + (k * 7) % 4) * 0.95f * age + 0.11f * age * age, FRONT);
						}
						break;

					case Kind::PENGUIN:
						if (state.mState == 1)
							add((state.mSince < 7) ? 0 : 2, x, y + 1.0f - ((state.mSince < 16) ? (std::sin((float)state.mSince * 0.196f) * 12.0f) : 0.0f));
						else
							add((state.mTicks / 9) & 1, x, y + 1.0f);
						break;

					case Kind::PLOW:
					case Kind::MOUSE:
						add((state.mTicks / 5) & 1, x, y + 1.0f);
						break;

					case Kind::KNIGHT:
						add((state.mState == 0) ? ((state.mTicks / 11) & 1) : 0, x, y + 1.0f);
						break;

					case Kind::AXE:
					{
						const float angle = getBladeAngle(visitor);
						addStill(6, x, y - AXLE, BEHIND);
						// Its pictures swing out to the right
						addPicture(kind, clamp(roundToInt(std::fabs(angle) / 0.192f), 0, 5), x, y - AXLE, NORMAL, cameraX, cameraY, angle < 0.0f);
						break;
					}

					case Kind::CHEST:
						addStill(state.mState, x, y + 1.0f);
						break;

					case Kind::CANDLE:
						addStill((state.mTicks / 6) & 1, x, y);
						if (state.mShotTicks > 0)
							addPicture(kind, 2 + ((state.mShotTicks / 4) & 1), state.mShot.x, state.mShot.y, SHOTS, cameraX, cameraY, (state.mShotTicks & 8) != 0);
						break;

					case Kind::STRIKER:
					{
						const float age = (float)state.mSince;
						const float up = (state.mState == 0) ? 0.0f : ((age < 12.0f) ? std::sin(age * 0.131f) : saturate(1.0f - (age - 12.0f) * (age - 12.0f) * 0.0016f)) * state.mSpeed.x;
						addStill(0, x, y + 1.0f, BEHIND);
						addStill(1, x, y - 14.0f - up * 76.0f, BEHIND + 1);
						addStill((state.mState > 0 && state.mSince < 9) ? 3 : 2, x - (float)PAD, y + 1.0f);
						break;
					}

					case Kind::JACK:
						if (state.mState == 1)
						{
							const float age = (float)state.mSince;
							const float out = saturate(age / 5.0f) * saturate((110.0f - age) / 8.0f);
							const float height = out * (32.0f + std::sin(age * 0.45f) * 9.0f * std::exp(-age * 0.035f));
							const float lean = std::sin(age * 0.2f) * 3.0f;
							if (height > 9.0f)
								addStill((height > 30.0f) ? 5 : (height > 18.0f) ? 4 : 3, x + lean * 0.5f, y - 30.0f, BEHIND);
							addStill(1, x + lean, y - 25.0f - height, BEHIND + 1);
							addStill(2, x, y + 1.0f);
						}
						else
							addStill(0, x + ((state.mSince > 44 && state.mSince < 60) ? (float)((state.mSince / 2) & 1) : 0.0f), y + 1.0f);
						break;

					default:
						break;
				}
			}

			void goHome(const Visitor& visitor, State& state)
			{
				State fresh;
				fresh.mPosition = Vec2f((float)visitor.mX, (float)(visitor.mY - visitor.mUp));
				fresh.mGone = state.mGone;
				// What has been taken stays taken
				if (visitor.mKind == Kind::NOTES || visitor.mKind == Kind::STRIKER)
					fresh.mCount = state.mCount;
				if (visitor.mKind == Kind::CHEST || visitor.mKind == Kind::PILE)
				{
					fresh.mState = state.mState;
					fresh.mSince = 1000;
				}
				state = fresh;
			}
		}

		void clear()
		{
			gStates.clear();
		}

		void restart(const Act& act)
		{
			gStates.assign(act.mVisitors.size(), State());
			for (size_t k = 0; k < gStates.size(); ++k)
				goHome(act.mVisitors[k], gStates[k]);
		}

		void prepare(const Act& act)
		{
			restart(act);
			int count = 0;
			for (int k = 0; k < NUM_KINDS; ++k)
			{
				const Kind kind = (Kind)(madeact::NUM_FOREIGN_KINDS + k);
				if (!std::any_of(act.mVisitors.begin(), act.mVisitors.end(), [kind](const Visitor& visitor)  { return visitor.mKind == kind; }))
					continue;
				++count;
				for (int frame = 0; frame < std::min(getNumFrames(kind), MOST_FRAMES); ++frame)
				{
					Bitmap bitmap;
					Vec2i origin;
					paint(kind, frame, bitmap, origin);
					gKeys[k][frame] = rmx::getMurmur2_64(String(0, "n3ds_madelocals_%d_%d", k, frame));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k][frame]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					sprite.accessBitmap() = bitmap;
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				}
			}
			if (count > 0)
				RMX_LOG_INFO("Act Machine: " << count << " kinds that only live here");
		}

		void update(const Act& act)
		{
			if ((int8)emu().readMemory8(0xfffff711) <= 0 || gStates.size() != act.mVisitors.size())
				return;
			++gTicks;
			Character character;
			character.mX = (float)emu().readMemory16(0xffffb010);
			character.mY = (float)(int16)emu().readMemory16(0xffffb014);
			character.mSpeedX = (int16)emu().readMemory16(0xffffb018);
			character.mSpeedY = (int16)emu().readMemory16(0xffffb01a);
			character.mIsInAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
			character.mIsAlive = emu().readMemory8(0xffffb005) < 0x06;
			character.mCanBePushed = emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop();
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			for (size_t k = 0; k < gStates.size(); ++k)
			{
				const Visitor& visitor = act.mVisitors[k];
				if (visitor.mX > cameraX + screenWidth + FAR + 40)
					break;
				State& state = gStates[k];
				if (visitor.mX < cameraX - FAR - 40 || !isLocal(visitor) || state.mGone)
					continue;
				const int distance = std::max(std::max(cameraX - visitor.mX, visitor.mX - cameraX - screenWidth), std::max(cameraY - visitor.mY, visitor.mY - cameraY - 224) - 60);
				if (state.mAwake && distance > FAR)
					goHome(visitor, state);
				else if (!state.mAwake && distance < NEAR)
				{
					state.mAwake = true;
					state.mToRight = (character.mX > (float)visitor.mX) && visitor.mKind != Kind::PLOW;
				}
				if (state.mAwake && character.mIsAlive)
					updateOne(act, visitor, state, character);
			}
		}

		void draw(const Act& act, int cameraX, int cameraY)
		{
			const int screenWidth = VideoOut::instance().getScreenWidth();
			for (size_t k = 0; k < gStates.size() && k < act.mVisitors.size(); ++k)
			{
				const Visitor& visitor = act.mVisitors[k];
				const State& state = gStates[k];
				if (!isLocal(visitor) || !state.mAwake || state.mGone)
					continue;
				const int x = roundToInt(state.mPosition.x) - cameraX, y = roundToInt(state.mPosition.y) - cameraY;
				if (x > -130 && x < screenWidth + 130 && y > -60 && y < 370)
					drawOne(act, visitor, state, cameraX, cameraY);
			}
		}
	}
}

#endif
