/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: things from other zones in the made-up acts (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeVisitors.h"
#include "sonic3air/data/N3DSMadeLocals.h"
#include "sonic3air/data/N3DSEggRobos.h"
#include "sonic3air/data/N3DSFairPlay.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSRomSprites.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace madevisitors
	{
		namespace
		{
			using madeact::Act;
			using madeact::Visitor;
			using Kind = madeact::VisitorKind;
			using romsprites::ArtLoad;
			using romsprites::RomSprite;

			const int NUM_KINDS = madeact::NUM_FOREIGN_KINDS;		// The others are in "N3DSMadeLocals"
			const int BOLT = NUM_KINDS;				// Goes with the lightning, but its pictures are from another place
			const int NUM_PICTURES = NUM_KINDS + 1;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			// ----- Their pictures: each zone has the art of its objects in one block -----

			constexpr RomSprite getSprite(uint32 art, uint16 target, uint32 mapping, uint16 attributes, uint32 colors)
			{
				return { { { ArtLoad::Type::NEMESIS, art, target } }, colors, { { mapping, attributes, 0 } }, 0, 0, colors + 0x20 };
			}
			const RomSprite MUSHROOM_HILL_VINE   = getSprite(0x14e846, 0x68e0, 0x03ed10, 0x240a, 0x0a945c);
			const RomSprite MUSHROOM_HILL_CAP    = getSprite(0x14e846, 0x68e0, 0x03e1fe, 0x4369, 0x0a943c);
			const RomSprite CARNIVAL_BALLOON     = getSprite(0x394ab6, 0x6a20, 0x230502, 0x0351, 0x0a8fbc);
			const RomSprite CARNIVAL_BUMPER      = getSprite(0x394ab6, 0x6a20, 0x2322ce, 0x4364, 0x0a8fbc);
			const RomSprite MARBLE_GARDEN_BALL   = getSprite(0x39382e, 0x6be0, 0x233572, 0x235f, 0x0a8f5c);
			const RomSprite FLYING_BATTERY_MINE  = getSprite(0x14c926, 0x6f20, 0x03ca06, 0x040a, 0x0a909c);
			const RomSprite FLYING_BATTERY_FLAME = getSprite(0x14c926, 0x6f20, 0x03cfd0, 0x041d, 0x0a909c);

			const RomSprite ANGEL_ISLAND_LOG     = getSprite(0x38e760, 0x5d20, 0x22b0f0, 0x42e9, 0x0a8bdc);
			const RomSprite LAVA_REEF_LAUNCHER   = getSprite(0x151df4, 0x81a0, 0x0449bc, 0x240d, 0x0a96dc);
			const RomSprite LAVA_REEF_FIREBALL   = getSprite(0x150dac, 0x7420, 0x042cb2, 0x03a1, 0x0a967c);
			const RomSprite FLYING_BATTERY_BOMB  = getSprite(0x14dbc0, 0x5ca0, 0x03c78e, 0xa32b, 0x0a909c);
			const RomSprite FLYING_BATTERY_ORB   = getSprite(0x14c926, 0x6f20, 0x03b25c, 0x2443, 0x0a909c);
			const RomSprite DEATH_EGG_BOLT       = getSprite(0x154552, 0x69a0, 0x04792e, 0x0379, 0x0a98bc);
			const RomSprite MARBLE_GARDEN_HEAD   = getSprite(0x39426c, 0x7fe0, 0x233812, 0xa3ff, 0x0a8f5c);
			const RomSprite ICECAP_CRYSTAL       = getSprite(0x371b0e, 0x76c0, 0x363c44, 0xc3b6, 0x0a915c);
			const RomSprite HYDROCITY_FAN        = getSprite(0x38fd88, 0x7940, 0x22f620, 0x240b, 0x0a8d9c);

			struct Pictures
			{
				const RomSprite* mSprite;
				int mCount;
				uint8 mFrames[16];
			};
			const int MOST_FRAMES = 16;
			const Pictures PICTURES[NUM_PICTURES] =
			{
				{ &MUSHROOM_HILL_VINE, 1, { 0 } },
				{ &MUSHROOM_HILL_CAP, 4, { 0, 1, 2, 3 } },
				{ &CARNIVAL_BALLOON, 8, { 5, 6, 7, 8, 10, 11, 12, 13 } },		// Two colors, the fourth one is when it bursts
				{ &CARNIVAL_BUMPER, 2, { 0, 1 } },
				{ &MARBLE_GARDEN_BALL, 2, { 3, 0 } },							// The ball and a link of its chain
				{ &FLYING_BATTERY_MINE, 2, { 0, 1 } },
				{ &FLYING_BATTERY_FLAME, 5, { 4, 5, 6, 7, 8 } },
				{ &ANGEL_ISLAND_LOG, 16, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
				{ &LAVA_REEF_LAUNCHER, 5, { 0, 1, 2, 3, 4 } },					// The ball, and what it comes from: cold and hot
				{ &FLYING_BATTERY_BOMB, 4, { 0, 1, 2, 3 } },					// The box, closed and open; the bomb, and with its parachute
				{ &FLYING_BATTERY_ORB, 1, { 0 } },
				{ &MARBLE_GARDEN_HEAD, 5, { 6, 0, 2, 3, 1 } },					// It looks to the left, and so does the arrow. Its eye: open, closed, hit
				{ &ICECAP_CRYSTAL, 6, { 2, 18, 19, 20, 21, 9 } },				// All of it, and pieces
				{ &LAVA_REEF_FIREBALL, 3, { 0, 1, 2 } },						// To the right, and a hole in the wall. Turned ones come after these
				{ &HYDROCITY_FAN, 3, { 0, 1, 2 } },
				{ &DEATH_EGG_BOLT, 4, { 1, 2, 3, 4 } }
			};
			uint64 gKeys[NUM_PICTURES][MOST_FRAMES] = {};
			bool gIsReady[NUM_PICTURES] = {};
			uint64 gBreezeKey = 0;
			const int FIREBALL_UP = 3, FIREBALL_DOWN = 5, FIREBALL_VENT = 7;		// Where the turned ones are

			// ----- What they do -----

			const int NEAR = 80;					// Around the screen; anything further away waits
			const int BALLOON_BACK = 170;			// Frames until there's a new one: some of them are the way up
			const int SPROUT_FRAMES = 22;
			const int HOLD_FRAMES = 150;
			const int FLAME_PERIOD = 170;
			const int FLAME_WARNING = 26;
			const int FLAME_FRAMES = 64;
			const float FLAME_HEIGHT = 92.0f;
			const float CHAIN_LENGTH = 54.0f;
			const int MINE_FUSE = 16;
			const uint8 SFX_BALLOON = 0x77, SFX_MUSHROOM = 0x87, SFX_BUMPER = 0xaa, SFX_CHAIN = 0xc9, SFX_MINE = 0xb4, SFX_FLAME = 0xc2, SFX_VINE = 0x4a, SFX_VINE_OFF = 0x7b;
			const uint8 FIRE_SHIELD = 0x10, LIGHTNING_SHIELD = 0x20;
			const uint8 SFX_HEAD_HIT = 0x6e, SFX_GRIND = 0x6f;
			const uint8 SFX_LAUNCH = 0x53, SFX_CLANK = 0x6e, SFX_SHOT = 0x67, SFX_HATCH = 0x6e, SFX_CRACK = 0x80, SFX_BOLT = 0x79;
			// As in the game's script (0x0448a8): it waits, blinks faster and faster, and the ball goes up. It always comes back to where it was
			const int MORTAR_WAITS = 129, MORTAR_BLINKS = 141, MORTAR_PERIOD = MORTAR_WAITS + MORTAR_BLINKS;
			const float MORTAR_GRAVITY = 0.21875f, MORTAR_BALL = 12.0f;
			const int BOMB_PERIOD = 200, BOMB_OPEN = 30;
			const int BOLT_PERIOD = 150, BOLT_WARNING = 40, BOLT_FRAMES = 34;
			const int ARROW_PERIOD = 110, ARROW_AIMING = 26;
			const int HEAD_HITS = 3, HEAD_FLASH = 32, HEAD_SINKS = 84;
			const float HEAD_UP = 55.0f;			// Its eye is that high above the ground
			const float HEAD_FRONT = 30.0f;		// From the wall. Nobody gets closer, and there are no arrows for anyone that close: there would be no way to dodge them
			const int LEAP_PERIOD = 130, LEAP_FRAMES = 72;
			const float LEAP_WIDTH = 72.0f, LEAP_HEIGHT = 104.0f;
			const int EXPLOSION_FRAMES = 24;

			struct State
			{
				int mTicks = 0;						// Since it did something, or 0
				int mPhase = 0;						// Of the vines: 0 for nothing there, 1 while it grows, 2 while it holds somebody, 3 on its way back
				Vec2f mEnd;
				Vec2f mShot, mShotSpeed;			// What it shoots, while "mShotTicks" isn't 0
				int mShotTicks = 0;
				bool mToRight = false;
			};
			std::vector<State> gStates;				// In the same order as in the act
			int gTicks = 0;

			struct Character
			{
				float mX = 0.0f, mY = 0.0f;			// Its middle
				int mSpeedX = 0, mSpeedY = 0;
				bool mIsInAir = false;
				bool mCanBePushed = false;			// Not in a loop, or held by something else
			};

			void playSound(uint8 sfx)
			{
				AudioOut::instance().playAudioDirect(sfx, AudioOut::SoundRegType::SOUND, AudioOut::CONTEXT_INGAME + AudioOut::CONTEXT_SOUND);
			}
			void playSoundAt(uint8 sfx, float x)
			{
				// As in the game: what isn't in the picture can't be heard
				const float onScreen = x - (float)(int16)emu().readMemory16(0xffffee80);
				if (onScreen > -16.0f && onScreen < (float)VideoOut::instance().getScreenWidth() + 16.0f)
					playSound(sfx);
			}

			void throwUp(Character& character, int speed, bool isJumping)
			{
				const uint8 flags = emu().readMemory8(0xffffb02a);
				emu().writeMemory16(0xffffb01a, (uint16)(int16)-speed);
				emu().writeMemory8(0xffffb02a, (flags | 0x02) & ~0x38);		// In the air; not rolling-jumping, pushing or on an object
				emu().writeMemory8(0xffffb040, 0);							// Letting go of the button doesn't cut it short
				if (!isJumping)
				{
					// Straight up like from a spring
					emu().writeMemory8(0xffffb020, 0x10);
					emu().writeMemory8(0xffffb02a, (uint8)(emu().readMemory8(0xffffb02a) & ~0x04));
				}
				character.mSpeedY = -speed;
				character.mIsInAir = true;
			}

			void hurt(const Character& character, float x)
			{
				if (eggrobos::canCharacterBeHurt() && !fairplay::isInLoop())
					robotnikraid::hurtCharacter(character.mX < x);
			}

			void addPicture(int pictures, int frame, float x, float y, uint16 queue, int cameraX, int cameraY, const Color& color = Color::WHITE, bool flip = false)
			{
				if (gKeys[pictures][frame] != 0)
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[pictures][frame], Vec2i(roundToInt(x) - cameraX, roundToInt(y) - cameraY), 0, flip ? 0x01 : 0x00, queue, color);
			}
			void addSprite(Kind kind, int frame, float x, float y, uint16 queue, int cameraX, int cameraY, const Color& color = Color::WHITE, bool flip = false)
			{
				addPicture((int)kind, frame, x, y, queue, cameraX, cameraY, color, flip);
			}

			void drawExplosion(float x, float y, int ticks, int cameraX, int cameraY)
			{
				const float age = (float)ticks / (float)EXPLOSION_FRAMES;
				for (int k = 0; k < 6; ++k)
				{
					const float angle = -0.3f - (float)k * 0.51f;
					addSprite(Kind::FLAME, (ticks / 3 + k) % 5, x + std::cos(angle) * 34.0f * age, y + std::sin(angle) * 40.0f * age, 0xa800, cameraX, cameraY, Color(1.0f, 1.0f, 1.0f, saturate(2.0f - age * 2.0f)));
				}
			}

			// Those that do something every now and then: not all of them at the same time
			int getClock(const Visitor& visitor, int period)  { return (gTicks + visitor.mX * 7) % period; }

			float getLogY(const Visitor& visitor)  { return (float)(visitor.mY - visitor.mUp) + std::sin((float)gTicks * 0.035f + (float)visitor.mX) * 5.0f; }

			bool isLeaping(const Visitor& visitor, Vec2f& outPosition, float& outShare, bool& outToRight)
			{
				const int ticks = getClock(visitor, LEAP_PERIOD * 2);
				outToRight = (ticks < LEAP_PERIOD);
				outShare = (float)(ticks % LEAP_PERIOD) / (float)LEAP_FRAMES;
				const float way = (outShare - 0.5f) * LEAP_WIDTH;
				outPosition = Vec2f((float)visitor.mX + (outToRight ? way : -way), (float)visitor.mY - 4.0f * LEAP_HEIGHT * outShare * (1.0f - outShare));
				return outShare < 1.0f;
			}

			Vec2f getBall(const Visitor& visitor)
			{
				const float angle = (float)gTicks * 0.045f * ((visitor.mX & 32) ? 1.0f : -1.0f) + (float)visitor.mX * 0.01f;
				return Vec2f((float)visitor.mX + std::cos(angle) * CHAIN_LENGTH, (float)(visitor.mY - visitor.mUp) + std::sin(angle) * CHAIN_LENGTH);
			}

			float getFlame(const Visitor& visitor, int& outTicks)		// How high it is
			{
				outTicks = (gTicks + visitor.mX / 4) % FLAME_PERIOD;
				const int ticks = outTicks - FLAME_WARNING;
				if (ticks < 0 || ticks >= FLAME_FRAMES)
					return 0.0f;
				return FLAME_HEIGHT * std::min(1.0f, std::min((float)ticks / 9.0f, (float)(FLAME_FRAMES - ticks) / 9.0f));
			}

			void updateVine(const Visitor& visitor, State& state, Character& character)
			{
				const float x = (float)visitor.mX, y = (float)visitor.mY;
				const float dx = character.mX - x, dy = character.mY + 10.0f - y;
				if (state.mPhase != 0)
					++state.mTicks;
				switch (state.mPhase)
				{
					case 0:
						if (state.mTicks > 0)
							--state.mTicks;			// It had somebody already
						else if (std::fabs(dx) < 34.0f && dy > -46.0f && dy < 12.0f && character.mCanBePushed)
						{
							state.mPhase = 1;
							state.mTicks = 0;
						}
						break;

					case 1:
						state.mEnd = Vec2f(x, y - 30.0f * (float)state.mTicks / (float)SPROUT_FRAMES);
						if (state.mTicks < SPROUT_FRAMES)
							break;
						// Whoever runs past is gone by now
						state.mTicks = 0;
						state.mPhase = 3;
						if (std::fabs(dx) < 30.0f && dy > -46.0f && dy < 12.0f && !character.mIsInAir && std::abs(character.mSpeedX) < 0x500 && character.mCanBePushed)
						{
							state.mPhase = 2;
							playSound(SFX_VINE);
						}
						break;

					case 2:
					{
						const float distance = std::sqrt(dx * dx + dy * dy);
						state.mEnd = Vec2f(character.mX, character.mY + 8.0f);
						if (distance > 84.0f || state.mTicks > HOLD_FRAMES || !character.mCanBePushed)
						{
							state.mPhase = 3;
							state.mTicks = 0;
							playSound(SFX_VINE_OFF);
							break;
						}
						if (distance > 18.0f)
						{
							const float pull = std::min((distance - 18.0f) * 0.035f, 2.2f);
							emu().writeMemory32(0xffffb010, emu().readMemory32(0xffffb010) - (uint32)(int)(dx / distance * pull * 65536.0f));
						}
						break;
					}

					default:
						if (state.mTicks > 18)
						{
							state.mPhase = 0;
							state.mTicks = 90;
						}
						break;
				}
			}

			// It shoots at whoever comes near, until its eye has been hit three times. Then it goes down into the ground, and the wall behind it opens. "mPhase" counts
			// the hits, and "mEnd.x" how long the last one is ago
			void updateHead(const Visitor& visitor, State& state, Character& character)
			{
				const float out = state.mToRight ? 1.0f : -1.0f;		// Away from the wall
				const float wallX = (float)visitor.mX - out * 16.0f;
				const float dx = character.mX - (float)visitor.mX;
				const float dy = character.mY - ((float)visitor.mY - HEAD_UP);
				state.mEnd.x += 1.0f;
				const int since = roundToInt(std::min(state.mEnd.x, 10000.0f));
				const bool isBroken = (state.mPhase >= HEAD_HITS);
				if (!isBroken || since < HEAD_SINKS)
				{
					// Nobody gets in there yet
					const float way = (character.mX - wallX) * out;
					if (way < HEAD_FRONT && way > -44.0f && character.mY > (float)visitor.mY - 84.0f && character.mY < (float)visitor.mY + 8.0f && emu().readMemory8(0xffffb005) == 0x02)
					{
						character.mX = wallX + out * HEAD_FRONT;
						emu().writeMemory32(0xffffb010, (uint32)roundToInt(character.mX) << 16);
						if ((float)character.mSpeedX * out < 0.0f)
						{
							emu().writeMemory16(0xffffb018, 0);
							emu().writeMemory16(0xffffb01c, 0);
							character.mSpeedX = 0;
						}
					}
				}
				if (isBroken)
				{
					if (since < HEAD_SINKS && std::fabs(dx) < 300.0f && since % 8 == 0)
					{
						emu().writeMemory16(0xffffeecc, 0x0006);		// The ground shakes
						playSound(SFX_GRIND);
					}
					return;
				}
				if (since > HEAD_FLASH && std::fabs(dx) < 23.0f && std::fabs(dy) < 30.0f && character.mCanBePushed && eggrobos::isCharacterAttacking())
				{
					++state.mPhase;
					state.mEnd.x = 0.0f;
					state.mTicks = 0;
					playSound(SFX_HEAD_HIT);
					if (character.mIsInAir)
						robotnikraid::bounceCharacter();
					emu().writeMemory16(0xffffb018, (uint16)(int16)roundToInt(out * 512.0f));
					if (state.mPhase >= HEAD_HITS)
						robotnikraid::spawnExplosion(visitor.mX + roundToInt(out * 4.0f), visitor.mY - roundToInt(HEAD_UP));
					return;
				}
				if (dx * out < 44.0f || dx * out > 224.0f || dy > 72.0f || dy < -100.0f)
					return;
				if (++state.mTicks >= ARROW_PERIOD)
				{
					state.mTicks = 0;
					state.mShotTicks = 1;
					state.mShot = Vec2f((float)visitor.mX + out * 14.0f, (float)visitor.mY - 23.0f);
					state.mShotSpeed = Vec2f(out * 4.0f, 0.0f);
					playSoundAt(SFX_SHOT, (float)visitor.mX);
				}
			}

			void updateOne(const Visitor& visitor, State& state, Character& character)
			{
				const float x = (float)visitor.mX;
				const float y = (float)(visitor.mY - visitor.mUp);
				const float dx = character.mX - x;
				const float dy = character.mY - y;
				switch (visitor.mKind)
				{
					case Kind::VINE:
						updateVine(visitor, state, character);
						break;

					case Kind::MUSHROOM:
						if (state.mTicks > 0 && ++state.mTicks > 16)
							state.mTicks = 0;
						if (character.mIsInAir && character.mSpeedY > 0 && character.mCanBePushed && std::fabs(dx) < 36.0f && dy > -50.0f && dy < -8.0f)
						{
							// Harder each time, up to a point; like at home
							const int speed = (character.mSpeedY >= 0x760) ? 0x880 : 0x7a0;
							throwUp(character, speed, false);
							state.mTicks = 1;
							playSound(SFX_MUSHROOM);
						}
						break;

					case Kind::BALLOON:
						if (state.mTicks > 0)
						{
							if (++state.mTicks > BALLOON_BACK)
								state.mTicks = 0;
						}
						else if (std::fabs(dx) < 22.0f && std::fabs(dy) < 32.0f && character.mCanBePushed)
						{
							throwUp(character, 0x700, true);
							state.mTicks = 1;
							playSound(SFX_BALLOON);
						}
						break;

					case Kind::BUMPER:
						if (state.mTicks > 0 && ++state.mTicks > 14)
							state.mTicks = 0;
						if (state.mTicks == 0 && character.mCanBePushed && dx * dx + dy * dy < 28.0f * 28.0f)
						{
							const float distance = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
							const int speedY = roundToInt(dy / distance * 1792.0f);
							throwUp(character, character.mIsInAir ? -speedY : std::max(-speedY, 0x300), true);
							emu().writeMemory16(0xffffb018, (uint16)(int16)roundToInt(dx / distance * 1792.0f));
							state.mTicks = 1;
							playSound(SFX_BUMPER);
						}
						break;

					case Kind::SPIKE_BALL:
					{
						const Vec2f ball = getBall(visitor);
						if (std::fabs(character.mX - ball.x) < 28.0f && std::fabs(character.mY - ball.y) < 34.0f)
							hurt(character, ball.x);
						break;
					}

					case Kind::MINE:
						if (state.mTicks > 0)
						{
							++state.mTicks;
							if (state.mTicks == MINE_FUSE)
							{
								playSound(SFX_MINE);
								if (std::fabs(dx) < 30.0f && dy > -44.0f && dy < 16.0f)
									hurt(character, x);
							}
							else if (state.mTicks > MINE_FUSE + 24)
								state.mTicks = MINE_FUSE + 24;		// That was it
						}
						else if (std::fabs(dx) < 18.0f && dy > -30.0f && dy < 8.0f && !character.mIsInAir)
							state.mTicks = 1;
						break;

					case Kind::LOG:
						if (std::fabs(dx) < 58.0f && std::fabs(character.mY - getLogY(visitor)) < 27.0f)
							hurt(character, x);
						break;

					case Kind::MORTAR:
					{
						const int ticks = getClock(visitor, MORTAR_PERIOD);
						if (state.mShotTicks > 0)
						{
							++state.mShotTicks;
							state.mShot.y += state.mShotSpeed.y;
							state.mShotSpeed.y += MORTAR_GRAVITY;
							if (state.mShotSpeed.y > 0.0f && state.mShot.y > y - MORTAR_BALL)
								state.mShotTicks = 0;
						}
						else if (ticks == 0)
						{
							state.mShotTicks = 1;
							state.mShotSpeed = Vec2f(0.0f, (visitor.mX & 0x20) ? -6.0f : -7.0f);
							playSoundAt(SFX_CLANK, x);
						}
						if (state.mShotTicks == 0)
							state.mShot = Vec2f(x, y - MORTAR_BALL);
						if (ticks == MORTAR_WAITS)
							playSoundAt(SFX_LAUNCH, x);
						if (std::fabs(character.mX - x) < 19.0f && std::fabs(character.mY - state.mShot.y) < 26.0f)
							hurt(character, x);
						break;
					}

					case Kind::BOMBS:
						if (state.mPhase == 1)
						{
							// Up, and slowly down again with the parachute, to where the character is
							++state.mShotTicks;
							if (state.mShotSpeed.y < 0.9f)
								state.mShotSpeed.y += 0.11f;
							if (state.mShotSpeed.y > 0.0f)
								state.mShotSpeed.x = clamp(state.mShotSpeed.x + ((character.mX > state.mShot.x) ? 0.03f : -0.03f), -0.9f, 0.9f);
							state.mShot += state.mShotSpeed;
							state.mShot.x = clamp(state.mShot.x, x - 88.0f, x + 88.0f);
							const bool isHit = (std::fabs(character.mX - state.mShot.x) < 17.0f && std::fabs(character.mY - state.mShot.y) < 30.0f);
							if (isHit || (state.mShotSpeed.y > 0.0f && state.mShot.y > y - 12.0f))
							{
								if (std::fabs(character.mX - state.mShot.x) < 34.0f && std::fabs(character.mY - state.mShot.y) < 42.0f)
									hurt(character, state.mShot.x);
								state.mPhase = 2;
								state.mShotTicks = 0;
								playSound(SFX_MINE);
							}
						}
						else if (state.mPhase == 2)
						{
							if (++state.mShotTicks >= EXPLOSION_FRAMES)
								state.mPhase = 0;
						}
						else if (std::fabs(dx) < 190.0f)
						{
							++state.mTicks;
							if (state.mTicks == BOMB_PERIOD - BOMB_OPEN)
								playSoundAt(SFX_HATCH, (float)visitor.mX);
							if (state.mTicks >= BOMB_PERIOD)
							{
								state.mTicks = 60;
								state.mPhase = 1;
								state.mShotTicks = 0;
								state.mShot = Vec2f(x, y - 6.0f);
								state.mShotSpeed = Vec2f(0.0f, -5.5f);
								playSoundAt(SFX_SHOT, (float)visitor.mX);
							}
						}
						break;

					case Kind::LIGHTNING:
					{
						const int ticks = getClock(visitor, BOLT_PERIOD);
						if (ticks == BOLT_WARNING)
							playSoundAt(SFX_BOLT, (float)visitor.mX);
						if (std::fabs(dx) < 24.0f && std::fabs(dy) < 32.0f)
							hurt(character, x);
						else if (ticks >= BOLT_WARNING && ticks < BOLT_WARNING + BOLT_FRAMES && std::fabs(dx) < 17.0f && dy > 0.0f && character.mY < (float)visitor.mY && (emu().readMemory8(0xffffb02b) & LIGHTNING_SHIELD) == 0)
							hurt(character, x);
						break;
					}

					case Kind::ARROWS:
						if (state.mShotTicks > 0)
						{
							state.mShot += state.mShotSpeed;
							if (std::fabs(character.mX - state.mShot.x) < 21.0f && std::fabs(character.mY - state.mShot.y) < 20.0f)
								hurt(character, state.mShot.x);
							if (++state.mShotTicks > 90 || robotnikraid::isSolid(roundToInt(state.mShot.x), roundToInt(state.mShot.y)))
								state.mShotTicks = 0;
						}
						updateHead(visitor, state, character);
						break;

					case Kind::ICE:
						if (state.mTicks > 0)
							state.mTicks = std::min(state.mTicks + 1, 60);
						else if (std::fabs(dx) < 30.0f && dy > -58.0f && dy < 0.0f && character.mCanBePushed)
						{
							const bool isRolling = (emu().readMemory8(0xffffb02a) & 0x04) != 0;
							if (isRolling || character.mIsInAir || std::abs(character.mSpeedX) >= 0x900)
							{
								state.mTicks = 1;
								playSound(SFX_CRACK);
								if (character.mIsInAir && character.mSpeedY > 0 && dy < -34.0f)
									robotnikraid::bounceCharacter();
							}
							else
							{
								// Solid, for whoever just walks into it
								emu().writeMemory32(0xffffb010, (uint32)(visitor.mX + ((dx > 0.0f) ? 30 : -30)) << 16);
								if ((dx > 0.0f) != (character.mSpeedX > 0))
								{
									emu().writeMemory16(0xffffb018, 0);
									emu().writeMemory16(0xffffb01c, 0);
								}
							}
						}
						break;

					case Kind::FIREBALL:
					{
						Vec2f position;
						float share = 0.0f;
						bool toRight = false;
						if (!isLeaping(visitor, position, share, toRight))
							break;
						if (getClock(visitor, LEAP_PERIOD) == 0)
							playSoundAt(SFX_SHOT, (float)visitor.mX);
						if (std::fabs(character.mX - position.x) < 18.0f && std::fabs(character.mY - position.y) < 26.0f && (emu().readMemory8(0xffffb02b) & FIRE_SHIELD) == 0)
							hurt(character, position.x);
						break;
					}

					case Kind::FAN:
						if (std::fabs(dx) < 28.0f && dy < 0.0f && dy > -190.0f && character.mCanBePushed)
						{
							// Strong near it, and just enough to float further up
							if (!character.mIsInAir)
								throwUp(character, 0x280, false);
							const int wanted = (dy > -140.0f) ? -0x480 : roundToInt((-dy - 165.0f) * 12.0f);
							const int speed = clamp(wanted, character.mSpeedY - 0xb0, character.mSpeedY + 0x20);
							emu().writeMemory16(0xffffb01a, (uint16)(int16)speed);
							if (state.mTicks == 0)
								playSound(0x5b);
							state.mTicks = 30;
						}
						else if (state.mTicks > 0)
							--state.mTicks;
						break;

					default:	// FLAME
					{
						int ticks = 0;
						const float height = getFlame(visitor, ticks);
						if (ticks == FLAME_WARNING)
							playSoundAt(SFX_FLAME, (float)visitor.mX);
						if (height > 20.0f && std::fabs(dx) < 16.0f && dy > -height - 12.0f && dy < 10.0f && (emu().readMemory8(0xffffb02b) & FIRE_SHIELD) == 0)
							hurt(character, x);
						break;
					}
				}
			}

			void drawOne(const Visitor& visitor, const State& state, int cameraX, int cameraY)
			{
				const float x = (float)visitor.mX;
				const float y = (float)(visitor.mY - visitor.mUp);
				switch (visitor.mKind)
				{
					case Kind::VINE:
					{
						if (state.mPhase == 0)
						{
							// Just the tips look out of the ground, so there's something to see: in front of the scenery, but not of the ground
							SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
							spriteManager.setCustomSpriteEffects(visitor.mY + 1 - cameraY);
							for (int k = 0; k < 3; ++k)
								addSprite(Kind::VINE, 0, x + (float)(k - 1) * 9.0f, y - 1.0f - ((k == 1) ? 4.0f : 0.0f) + std::sin((float)gTicks * 0.06f + (float)k) * 1.5f, 0x9b00, cameraX, cameraY);
							spriteManager.setCustomSpriteEffects();
							break;
						}
						const float back = (state.mPhase == 3) ? saturate(1.0f - (float)state.mTicks / 18.0f) : 1.0f;
						const int count = 9;
						for (int k = 0; k <= count; ++k)
						{
							const float share = (float)k / (float)count;
							const float bend = std::sin(share * 3.1416f) * 5.0f * std::sin((float)gTicks * ((state.mPhase == 3) ? 0.8f : 0.2f));
							addSprite(Kind::VINE, 0, x + (state.mEnd.x - x) * share * back + bend, y + (state.mEnd.y - y) * share * back, 0xae00, cameraX, cameraY);
						}
						if (state.mPhase == 2)
						{
							for (int k = 0; k < 8; ++k)
							{
								const float angle = (float)k * 0.785f + (float)gTicks * 0.05f;
								addSprite(Kind::VINE, 0, state.mEnd.x + std::cos(angle) * 13.0f, state.mEnd.y + std::sin(angle) * 4.0f, (std::sin(angle) < 0.0f) ? 0x9c10 : 0xae00, cameraX, cameraY);
							}
						}
						break;
					}

					case Kind::MUSHROOM:
						addSprite(Kind::MUSHROOM, (state.mTicks == 0) ? 0 : (state.mTicks < 7) ? 1 : (state.mTicks < 12) ? 2 : 3, x, y - 3.0f, 0x9d00, cameraX, cameraY);
						break;

					case Kind::BALLOON:
					{
						const int color = ((visitor.mX / 16) & 1) * 4;
						const float sway = std::sin((float)gTicks * 0.05f + x) * 3.0f;
						if (state.mTicks == 0)
							addSprite(Kind::BALLOON, color + (gTicks / 10) % 3, x, y + sway, 0x9d00, cameraX, cameraY);
						else if (state.mTicks < 8)
							addSprite(Kind::BALLOON, color + 3, x, y + sway, 0x9d00, cameraX, cameraY);
						else if (state.mTicks > BALLOON_BACK - 24)
							addSprite(Kind::BALLOON, color, x, y + sway, 0x9d00, cameraX, cameraY, Color(1.0f, 1.0f, 1.0f, (float)(state.mTicks - BALLOON_BACK + 24) / 24.0f));
						break;
					}

					case Kind::BUMPER:
						addSprite(Kind::BUMPER, (state.mTicks > 0) ? 1 : 0, x, y, 0x9d00, cameraX, cameraY);
						break;

					case Kind::SPIKE_BALL:
					{
						const Vec2f ball = getBall(visitor);
						for (int k = 0; k < 4; ++k)
							addSprite(Kind::SPIKE_BALL, 1, x + (ball.x - x) * (float)k * 0.2f, y + (ball.y - y) * (float)k * 0.2f, 0x9c00, cameraX, cameraY);
						addSprite(Kind::SPIKE_BALL, 0, ball.x, ball.y, 0x9d00, cameraX, cameraY);
						break;
					}

					case Kind::MINE:
						if (state.mTicks < MINE_FUSE)
							addSprite(Kind::MINE, (state.mTicks / 3) & 1, x, y - 4.0f, 0x9c00, cameraX, cameraY);
						else if (state.mTicks < MINE_FUSE + 24)
						{
							drawExplosion(x, y - 6.0f, state.mTicks - MINE_FUSE, cameraX, cameraY);
						}
						break;

					case Kind::LOG:
						for (int k = 0; k < 2; ++k)
							addSprite(Kind::LOG, (gTicks / 6 + k * 8) % 16, x + (float)(k * 48 - 24), getLogY(visitor), 0x9d00, cameraX, cameraY);
						break;

					case Kind::MORTAR:
					{
						// Hot, cold, hot, cold, and each time shorter than the last
						bool isHot = false;
						int left = getClock(visitor, MORTAR_PERIOD) - MORTAR_WAITS;
						for (int length = 14, half = 0; left >= 0; ++half)
						{
							isHot = ((half & 1) == 0);
							left -= length;
							if (half & 1)
								length = std::max(length - 2, 1);
						}
						const float ballY = (state.mShotTicks > 0) ? state.mShot.y : y - MORTAR_BALL;
						addSprite(Kind::MORTAR, (state.mShotTicks > 0) ? (state.mShotTicks / 3) % 3 : 0, x, ballY, 0x9d00, cameraX, cameraY);
						addSprite(Kind::MORTAR, isHot ? 4 : 3, x, y - 4.0f, 0x9d01, cameraX, cameraY);
						break;
					}

					case Kind::BOMBS:
					{
						if (state.mPhase == 1)
							addSprite(Kind::BOMBS, (state.mShotSpeed.y > 0.0f) ? 3 : 2, state.mShot.x + std::sin((float)gTicks * 0.08f) * 2.0f, state.mShot.y, 0x9d00, cameraX, cameraY);
						else if (state.mPhase == 2)
							drawExplosion(state.mShot.x, state.mShot.y, state.mShotTicks, cameraX, cameraY);
						const int lid = ((state.mPhase == 0 && state.mTicks > BOMB_PERIOD - BOMB_OPEN) || (state.mPhase == 1 && state.mShotTicks < 24)) ? 1 : 0;
						if (gKeys[(int)Kind::BOMBS][lid] != 0)		// In the ground, just like in the ship's hull. With priority: some of the floors have that, too
							RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[(int)Kind::BOMBS][lid], Vec2i(roundToInt(x) - cameraX, roundToInt(y) + 19 - cameraY), 0, 0x40, 0x9b00, Color::WHITE);
						break;
					}

					case Kind::LIGHTNING:
					{
						const int ticks = getClock(visitor, BOLT_PERIOD);
						const float jitter = (ticks < BOLT_WARNING) ? (float)((ticks / 2) & 1) : 0.0f;
						addSprite(Kind::LIGHTNING, 0, x + jitter, y, 0x9d01, cameraX, cameraY);
						if (ticks < BOLT_WARNING)
						{
							if ((ticks / 4) & 1)
								addPicture(BOLT, 0, x, y + 18.0f, 0x9d00, cameraX, cameraY);
						}
						else if (ticks < BOLT_WARNING + BOLT_FRAMES)
						{
							for (int k = 0; k < 2; ++k)
								addPicture(BOLT, 2 + ((ticks / 3 + k) & 1), x, y + 26.0f + (float)k * 42.0f, 0x9d00, cameraX, cameraY, Color::WHITE, ((ticks / 5 + k) & 1) != 0);
						}
						break;
					}

					case Kind::ARROWS:
					{
						const bool isBroken = (state.mPhase >= HEAD_HITS);
						const float since = state.mEnd.x;
						if (!isBroken || since < (float)HEAD_SINKS)
						{
							const bool isAiming = (state.mTicks > ARROW_PERIOD - ARROW_AIMING);
							const float shake = (isAiming || isBroken) ? (float)((gTicks / 2) & 1) : 0.0f;
							const float down = isBroken ? std::max(since - 12.0f, 0.0f) * 1.2f : 0.0f;
							const float headY = y - HEAD_UP + down;
							SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
							spriteManager.setCustomSpriteEffects(visitor.mY - cameraY);
							addSprite(Kind::ARROWS, 0, x + shake, headY, 0x9b00, cameraX, cameraY, Color::WHITE, state.mToRight);
							if (!isBroken)
							{
								const bool isHit = (state.mPhase > 0 && since < (float)HEAD_FLASH && ((int)since / 2) % 2 == 0);
								addSprite(Kind::ARROWS, isHit ? 4 : (isAiming || gTicks % 200 > 8) ? 2 : 3, x + shake, headY, 0x9b01, cameraX, cameraY, Color::WHITE, state.mToRight);
							}
							spriteManager.setCustomSpriteEffects();
						}
						if (state.mShotTicks > 0)
							addSprite(Kind::ARROWS, 1, state.mShot.x, state.mShot.y, 0x9d00, cameraX, cameraY, Color::WHITE, state.mShotSpeed.x > 0.0f);
						break;
					}

					case Kind::ICE:
						if (state.mTicks == 0)
							addSprite(Kind::ICE, 0, x, y - 20.0f, 0x9d00, cameraX, cameraY);
						else if (state.mTicks < 60)
						{
							const float age = (float)state.mTicks;
							for (int k = 0; k < 9; ++k)
							{
								const float sideways = (float)(k % 3 - 1) * 1.7f + (float)(k / 3 - 1) * 0.4f;
								const float up = 2.0f + (float)(k / 3) * 1.3f;
								addSprite(Kind::ICE, 1 + (k + state.mTicks / 4) % 5, x + sideways * age, y - 20.0f + (float)(1 - k / 3) * 10.0f - up * age + 0.11f * age * age, 0xa000, cameraX, cameraY);
							}
						}
						break;

					case Kind::FIREBALL:
					{
						addSprite(Kind::FIREBALL, FIREBALL_VENT, x - LEAP_WIDTH * 0.5f, y - 2.0f, 0x9b00, cameraX, cameraY);
						addSprite(Kind::FIREBALL, FIREBALL_VENT, x + LEAP_WIDTH * 0.5f, y - 2.0f, 0x9b00, cameraX, cameraY);
						Vec2f position;
						float share = 0.0f;
						bool toRight = false;
						if (isLeaping(visitor, position, share, toRight))
						{
							SpriteManager& spriteManager = RenderParts::instance().getSpriteManager();
							spriteManager.setCustomSpriteEffects(visitor.mY - cameraY);
							addSprite(Kind::FIREBALL, ((share < 0.4f) ? FIREBALL_UP : (share > 0.6f) ? FIREBALL_DOWN : 0) + ((gTicks / 4) & 1), position.x, position.y, 0x9d00, cameraX, cameraY, Color::WHITE, !toRight);
							spriteManager.setCustomSpriteEffects();
						}
						break;
					}

					case Kind::FAN:
						for (int k = 0; k < 5 && gBreezeKey != 0; ++k)
						{
							const float way = (float)((gTicks * 4 + k * 37) % 180);
							RenderParts::instance().getSpriteManager().drawCustomSprite(gBreezeKey, Vec2i(roundToInt(x) - cameraX + (k * 17) % 45 - 22, roundToInt(y - 14.0f - way) - cameraY), 0, 0, 0x9d00, Color(1.0f, 1.0f, 1.0f, 0.55f * (1.0f - way / 180.0f)));
						}
						addSprite(Kind::FAN, (gTicks / 2) % 3, x, y - 7.0f, 0x9b00, cameraX, cameraY);
						break;

					default:	// FLAME
					{
						int ticks = 0;
						const float height = getFlame(visitor, ticks);
						if (height <= 0.0f)
						{
							// It shows where it is, and gets restless before it goes off
							const float size = (ticks < FLAME_WARNING) ? (2.0f + (float)(ticks % 6)) : 0.0f;
							addSprite(Kind::FLAME, 4, x, y - 3.0f - size, 0x9c00, cameraX, cameraY);
							break;
						}
						for (float up = 0.0f; up < height; up += 13.0f)
							addSprite(Kind::FLAME, (gTicks / 3 + roundToInt(up)) % 5, x + std::sin((float)gTicks * 0.4f + up) * 2.5f, y - 6.0f - up, 0x9d00, cameraX, cameraY);
						break;
					}
				}
			}

			void setPicture(uint64 key, const Bitmap& bitmap, const Vec2i& origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			void turn(const Bitmap& source, const Vec2i& origin, bool up, Bitmap& outBitmap, Vec2i& outOrigin)		// What looks to the right looks up or down then
			{
				const int width = source.getWidth(), height = source.getHeight();
				outBitmap.create(height, width, 0);
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
						outBitmap.setPixel(up ? y : (height - 1 - y), up ? (width - 1 - x) : x, source.getPixel(x, y));
				}
				outOrigin = up ? Vec2i(origin.y, width - 1 - origin.x) : Vec2i(height - 1 - origin.y, origin.x);
			}
		}

		void clear()
		{
			madelocals::clear();
			gStates.clear();
			for (bool& isReady : gIsReady)
				isReady = false;
		}

		void restart(const Act& act)
		{
			madelocals::restart(act);
			gStates.assign(act.mVisitors.size(), State());
			for (size_t k = 0; k < gStates.size(); ++k)
			{
				const Visitor& visitor = act.mVisitors[k];
				if (visitor.mSecret >= 0 && visitor.mSecret < (int)act.mSecrets.size())
					gStates[k].mToRight = !act.mSecrets[(size_t)visitor.mSecret].mIsFromLeft;
				gStates[k].mEnd = Vec2f((float)HEAD_FLASH, 0.0f);
			}
		}

		int getGate(const Act& act, int secret)
		{
			for (size_t k = 0; k < gStates.size() && k < act.mVisitors.size(); ++k)
			{
				if (act.mVisitors[k].mSecret == secret)
					return (gStates[k].mPhase >= HEAD_HITS && gStates[k].mEnd.x >= 12.0f) ? 2 : 1;
			}
			return 0;
		}

		void prepare(const Act& act)
		{
			clear();
			restart(act);
			madelocals::prepare(act);
			bool isNeeded[NUM_PICTURES] = {};
			for (const Visitor& visitor : act.mVisitors)
			{
				if ((int)visitor.mKind < NUM_KINDS)
					isNeeded[(int)visitor.mKind] = true;
			}
			if (isNeeded[(int)Kind::MINE] || isNeeded[(int)Kind::BOMBS])
				isNeeded[(int)Kind::FLAME] = true;			// For when it blows up
			isNeeded[BOLT] = isNeeded[(int)Kind::LIGHTNING];
			if (isNeeded[(int)Kind::FAN])
			{
				Bitmap bitmap;
				bitmap.create(2, 14, 0xffffffff);
				gBreezeKey = rmx::getMurmur2_64(String("n3ds_madevisitors_breeze"));
				setPicture(gBreezeKey, bitmap, Vec2i(1, 7));
			}
			int count = 0;
			for (int k = 0; k < NUM_PICTURES; ++k)
			{
				if (!isNeeded[k])
					continue;
				const Pictures& pictures = PICTURES[k];
				gIsReady[k] = romsprites::drawFrames(*pictures.mSprite, pictures.mFrames, pictures.mCount, [&](int frame, Bitmap& bitmap, const Vec2i& origin)
				{
					const auto set = [&](int index, const Bitmap& picture, const Vec2i& pictureOrigin)
					{
						gKeys[k][index] = rmx::getMurmur2_64(String(0, "n3ds_madevisitors_%d_%d", k, index));
						setPicture(gKeys[k][index], picture, pictureOrigin);
					};
					if (k != (int)Kind::FIREBALL)
					{
						set(frame, bitmap, origin);
						return;
					}
					Bitmap turned;
					Vec2i turnedOrigin;
					turn(bitmap, origin, true, turned, turnedOrigin);
					set((frame < 2) ? (FIREBALL_UP + frame) : FIREBALL_VENT, turned, turnedOrigin);
					if (frame < 2)
					{
						set(frame, bitmap, origin);
						turn(bitmap, origin, false, turned, turnedOrigin);
						set(FIREBALL_DOWN + frame, turned, turnedOrigin);
					}
				});
				count += gIsReady[k] ? 1 : 0;
			}
			RMX_LOG_INFO("Act Machine: " << act.mVisitors.size() << " things of " << count << " kinds from other zones, " << act.mForks << " forks, " << act.mSecrets.size() << " hidden halls");
		}

		void update(const Act& act)
		{
			madelocals::update(act);
			if ((int8)emu().readMemory8(0xfffff711) <= 0 || gStates.size() != act.mVisitors.size())
				return;
			++gTicks;
			Character character;
			character.mX = (float)emu().readMemory16(0xffffb010);
			character.mY = (float)emu().readMemory16(0xffffb014);
			character.mSpeedX = (int16)emu().readMemory16(0xffffb018);
			character.mSpeedY = (int16)emu().readMemory16(0xffffb01a);
			character.mIsInAir = (emu().readMemory8(0xffffb02a) & 0x02) != 0;
			character.mCanBePushed = emu().readMemory8(0xffffb005) == 0x02 && emu().readMemory8(0xffffb02e) == 0 && !fairplay::isInLoop();
			if (emu().readMemory8(0xffffb005) >= 0x06)
				return;
			const int cameraX = emu().readMemory16(0xffffee80);
			const int cameraY = (int16)emu().readMemory16(0xffffee84);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			for (size_t k = 0; k < gStates.size(); ++k)
			{
				const Visitor& visitor = act.mVisitors[k];
				if (visitor.mX < cameraX - NEAR)
					continue;
				if (visitor.mX > cameraX + screenWidth + NEAR)
					break;
				if (visitor.mY > cameraY - NEAR && visitor.mY < cameraY + 224 + NEAR * 2 && (int)visitor.mKind < NUM_KINDS && gIsReady[(int)visitor.mKind])
					updateOne(visitor, gStates[k], character);
			}
		}

		void draw(const Act& act, int cameraX, int cameraY)
		{
			madelocals::draw(act, cameraX, cameraY);
			const int screenWidth = VideoOut::instance().getScreenWidth();
			for (size_t k = 0; k < gStates.size() && k < act.mVisitors.size(); ++k)
			{
				const Visitor& visitor = act.mVisitors[k];
				if (visitor.mX < cameraX - NEAR)
					continue;
				if (visitor.mX > cameraX + screenWidth + NEAR)
					break;
				if (visitor.mY > cameraY - NEAR && visitor.mY < cameraY + 224 + NEAR * 2 && (int)visitor.mKind < NUM_KINDS && gIsReady[(int)visitor.mKind])
					drawOne(visitor, gStates[k], cameraX, cameraY);
			}
		}
	}
}

#endif
