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

			const int NUM_KINDS = (int)Kind::_NUM;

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

			struct Pictures
			{
				const RomSprite* mSprite;
				int mCount;
				uint8 mFrames[8];
			};
			const int MOST_FRAMES = 8;
			const Pictures PICTURES[NUM_KINDS] =
			{
				{ &MUSHROOM_HILL_VINE, 1, { 0 } },
				{ &MUSHROOM_HILL_CAP, 4, { 0, 1, 2, 3 } },
				{ &CARNIVAL_BALLOON, 8, { 5, 6, 7, 8, 10, 11, 12, 13 } },		// Two colors, the fourth one is when it bursts
				{ &CARNIVAL_BUMPER, 2, { 0, 1 } },
				{ &MARBLE_GARDEN_BALL, 2, { 3, 0 } },							// The ball and a link of its chain
				{ &FLYING_BATTERY_MINE, 2, { 0, 1 } },
				{ &FLYING_BATTERY_FLAME, 5, { 4, 5, 6, 7, 8 } }
			};
			uint64 gKeys[NUM_KINDS][MOST_FRAMES] = {};
			bool gIsReady[NUM_KINDS] = {};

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
			const uint8 FIRE_SHIELD = 0x10;

			struct State
			{
				int mTicks = 0;						// Since it did something, or 0
				int mPhase = 0;						// Of the vines: 0 for nothing there, 1 while it grows, 2 while it holds somebody, 3 on its way back
				Vec2f mEnd;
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

			void addSprite(Kind kind, int frame, float x, float y, uint16 queue, int cameraX, int cameraY, const Color& color = Color::WHITE)
			{
				if (gKeys[(int)kind][frame] != 0)
					RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[(int)kind][frame], Vec2i(roundToInt(x) - cameraX, roundToInt(y) - cameraY), 0, 0, queue, color);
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

					default:	// FLAME
					{
						int ticks = 0;
						const float height = getFlame(visitor, ticks);
						if (ticks == FLAME_WARNING)
							playSound(SFX_FLAME);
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
							const float age = (float)(state.mTicks - MINE_FUSE) / 24.0f;
							for (int k = 0; k < 6; ++k)
							{
								const float angle = -0.3f - (float)k * 0.51f;
								addSprite(Kind::FLAME, (state.mTicks / 3 + k) % 5, x + std::cos(angle) * 34.0f * age, y - 6.0f + std::sin(angle) * 40.0f * age, 0xa800, cameraX, cameraY, Color(1.0f, 1.0f, 1.0f, saturate(2.0f - age * 2.0f)));
							}
						}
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
		}

		void clear()
		{
			gStates.clear();
			for (bool& isReady : gIsReady)
				isReady = false;
		}

		void restart(const Act& act)
		{
			gStates.assign(act.mVisitors.size(), State());
		}

		void prepare(const Act& act)
		{
			clear();
			restart(act);
			bool isNeeded[NUM_KINDS] = {};
			for (const Visitor& visitor : act.mVisitors)
				isNeeded[(int)visitor.mKind] = true;
			if (isNeeded[(int)Kind::MINE])
				isNeeded[(int)Kind::FLAME] = true;			// For when it blows up
			int count = 0;
			for (int k = 0; k < NUM_KINDS; ++k)
			{
				if (!isNeeded[k])
					continue;
				const Pictures& pictures = PICTURES[k];
				gIsReady[k] = romsprites::drawFrames(*pictures.mSprite, pictures.mFrames, pictures.mCount, [&](int frame, Bitmap& bitmap, const Vec2i& origin)
				{
					gKeys[k][frame] = rmx::getMurmur2_64(String(0, "n3ds_madevisitors_%d_%d", k, frame));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k][frame]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					sprite.accessBitmap() = bitmap;
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				});
				count += gIsReady[k] ? 1 : 0;
			}
			RMX_LOG_INFO("Act Machine: " << act.mVisitors.size() << " things of " << count << " kinds from other zones, " << act.mForks << " forks, " << act.mSecrets.size() << " hidden halls");
		}

		void update(const Act& act)
		{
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
				if (visitor.mY > cameraY - NEAR && visitor.mY < cameraY + 224 + NEAR * 2 && gIsReady[(int)visitor.mKind])
					updateOne(visitor, gStates[k], character);
			}
		}

		void draw(const Act& act, int cameraX, int cameraY)
		{
			const int screenWidth = VideoOut::instance().getScreenWidth();
			for (size_t k = 0; k < gStates.size() && k < act.mVisitors.size(); ++k)
			{
				const Visitor& visitor = act.mVisitors[k];
				if (visitor.mX < cameraX - NEAR)
					continue;
				if (visitor.mX > cameraX + screenWidth + NEAR)
					break;
				if (visitor.mY > cameraY - NEAR && visitor.mY < cameraY + 224 + NEAR * 2 && gIsReady[(int)visitor.mKind])
					drawOne(visitor, gStates[k], cameraX, cameraY);
			}
		}
	}
}

#endif
