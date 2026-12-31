/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the bosses of the Act Machine (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSBossMachines.h"
#include "sonic3air/data/N3DSMadeGuests.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSMechaBoss.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSVisitJobs.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/drawing/Drawer.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"

#include <3ds.h>


namespace n3ds
{
	namespace madeboss
	{
		namespace
		{
			using namespace pranktools;

			enum class Weapon : uint8 { BOMBS = 0, BALL, FIRE, RAY, SPIKES, BADNIKS, DIVE, STOMP, _NUM };
			const int NUM_WEAPONS = (int)Weapon::_NUM;
			enum class Phase : uint8 { NONE, ENTERS, HOVERS, ATTACKS, EXPLODES, FLEES, GONE };

			const uint8 SFX_HIT = 0x6e;
			const uint8 SFX_EXPLOSION = 0xb4;
			const uint8 SFX_THROW = 0x51;
			const uint8 SFX_FIRE = 0x43;
			const uint8 SFX_RAY = 0x45;
			const uint8 SFX_STOMP = 0x5f;
			const uint8 SFX_BOUNCE = 0x7b;
			const uint8 SFX_WARNING = 0x63;
			const uint16 QUEUE = 0x9e11;			// Robotnik himself is at 0x9e12
			const float HIGH = 108.0f;				// Over the ground
			const float LOW = 86.0f;				// Within reach

			struct Thing
			{
				enum class What : uint8 { BOMB, SPIKES, FIRE, WAVE, BADNIK };
				What mWhat = What::BOMB;
				Vec2f mPosition;
				Vec2f mSpeed;
				float mAngle = 0.0f;
				int mAge = 0;
				int mKind = 0;
				bool mLanded = false;
				bool mGone = false;
			};

			struct Boss
			{
				Phase mPhase = Phase::NONE;
				int mTicks = 0;
				int mAge = 0;
				Vec2f mPosition;
				Vec2f mSpeed;
				bool mFacingRight = false;
				int mHits = 0;				// Still needed
				int mMost = 0;
				int mFlash = 0;
				int mRound = 0;
				Weapon mWeapon = Weapon::BOMBS;
				Vec2f mFrom;				// For whatever the weapon does right now
				Vec2f mAim;
				int mCount = 0;
				int mWait = 0;
				float mBall = 0.0f;			// How far it's let down
				float mSwing = 0.0f;
			};

			struct Speech
			{
				std::string mText;
				int mFrames = 0;
				int mAge = 0;
			};

			enum Picture { BOMB = 0, SPIKE_BALL, WRECKING_BALL, LINK, SIGHT, FLAME_1, FLAME_2, FLAME_3, WAVE, WHITE_LEFT, WHITE_RIGHT, NUM_PICTURES };

			bool gIsMecha = false;
			std::string gName;
			uint32 gState = 1;
			int gLevel = 0;
			Weapon gWeapons[2] = { Weapon::BOMBS, Weapon::DIVE };
			int gMachine = -1;					// See N3DSBossMachines
			Color gTint = Color::WHITE;
			Boss gBoss;
			Speech gBossSpeech;
			std::vector<Thing> gThings;
			float gLeft = 0.0f, gRight = 0.0f;
			int gMusic = -1;					// The act's own
			uint64 gKeys[NUM_PICTURES] = {};

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }

			int dice(int range)
			{
				gState ^= gState << 13;
				gState ^= gState >> 17;
				gState ^= gState << 5;
				return (range <= 0) ? 0 : (int)((gState >> 4) % (uint32)range);
			}

			Vec2f getCharacter()  { return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			bool isAlive()  { const uint8 state = emu().readMemory8(0xffffb005); return state == 0x02 || state == 0x04; }

			bool isAttacking()
			{
				return isRolling() || (emu().readMemory8(0xffffb02b) & 0x02) != 0 || emu().readMemory8(0xfffffe19) != 0;		// Invincible, or super
			}

			float getGround(float x)  { return (float)madezone::getGround(roundToInt(x)); }

			void tell(const char* text, int frames)
			{
				gBossSpeech.mText = text;
				gBossSpeech.mFrames = frames;
				gBossSpeech.mAge = 0;
			}

			bool hurt(float fromX)
			{
				if (isUntouchable() || !isAlive() || emu().readMemory8(0xffffb005) != 0x02)
					return false;
				robotnikraid::hurtCharacter(fromX > getCharacter().x);
				static const char* const LINES[4] = { "HOHOHO! Right on target!", "And THAT'S what I call engineering!", "Write that down: 1 to 0 for ME!", "Too slow! WAY too slow!" };
				if (gBossSpeech.mFrames < 30 && gBoss.mPhase != Phase::NONE)
				{
					const int line = dice(4);
					const char* text = (gMachine >= 0) ? bossmachines::getOtherLine((bossmachines::Kind)gMachine, 6) : nullptr;
					tell((nullptr != text) ? text : LINES[line], 90);
				}
				return true;
			}

			// ----- Pictures -----

			uint32 toPixel(int red, int green, int blue)  { return 0xff000000 | ((uint32)clamp(blue, 0, 255) << 16) | ((uint32)clamp(green, 0, 255) << 8) | (uint32)clamp(red, 0, 255); }

			// Round and shiny, in a few steps like the console would do it
			void paintBall(Bitmap& bitmap, float centerX, float centerY, float radius, const Color& color)
			{
				for (int y = 0; y < bitmap.getHeight(); ++y)
				{
					for (int x = 0; x < bitmap.getWidth(); ++x)
					{
						const float dx = ((float)x + 0.5f - centerX) / radius, dy = ((float)y + 0.5f - centerY) / radius;
						const float distance = std::sqrt(dx * dx + dy * dy);
						if (distance > 1.0f)
							continue;
						const float shine = std::sqrt((dx + 0.35f) * (dx + 0.35f) + (dy + 0.4f) * (dy + 0.4f));
						const float light = (distance > 1.0f - 1.3f / radius) ? 0.12f : (shine < 0.22f) ? 2.2f : (shine < 0.5f) ? 1.35f : (shine < 0.9f) ? 1.0f : (shine < 1.2f) ? 0.7f : 0.45f;
						bitmap.setPixel(x, y, toPixel(roundToInt(color.r * light * 255.0f), roundToInt(color.g * light * 255.0f), roundToInt(color.b * light * 255.0f)));
					}
				}
			}

			void paint(int picture, Bitmap& bitmap, Vec2i& origin)
			{
				switch (picture)
				{
					case BOMB:
						bitmap.create(17, 21, 0);
						paintBall(bitmap, 8.5f, 13.0f, 7.5f, Color(0.27f, 0.25f, 0.38f));
						for (int k = 0; k < 4; ++k)
						{
							bitmap.setPixel(7 + k % 3, 5, toPixel(150, 140, 160));
							bitmap.setPixel(9 + k, 4 - k, toPixel(220, 190, 130));
						}
						origin = Vec2i(8, 13);
						break;

					case SPIKE_BALL:
					case WRECKING_BALL:
					{
						const bool big = (picture == WRECKING_BALL);
						const int size = big ? 41 : 27;
						const float center = (float)size * 0.5f;
						const float radius = big ? 15.0f : 8.5f;
						bitmap.create(size, size, 0);
						if (!big)
						{
							for (int k = 0; k < 8; ++k)
							{
								const float angle = (float)k * 0.7854f;
								for (float way = radius - 1.0f; way < radius + 5.0f; way += 0.5f)
								{
									const float half = (radius + 5.0f - way) * 0.42f;
									for (float side = -half; side <= half; side += 0.5f)
									{
										const int x = (int)(center + std::cos(angle) * way - std::sin(angle) * side), y = (int)(center + std::sin(angle) * way + std::cos(angle) * side);
										if (x >= 0 && y >= 0 && x < size && y < size)
											bitmap.setPixel(x, y, (side < -half * 0.3f) ? toPixel(238, 238, 255) : (side < half * 0.5f) ? toPixel(170, 170, 200) : toPixel(74, 74, 108));
									}
								}
							}
						}
						paintBall(bitmap, center, center, radius, big ? Color(0.62f, 0.44f, 0.24f) : Color(0.45f, 0.45f, 0.62f));
						if (big)
						{
							// The checkered one, of course
							for (int y = 0; y < size; ++y)
							{
								for (int x = 0; x < size; ++x)
								{
									const uint32 color = bitmap.getPixel(x, y);
									if (color == 0 || (color & 0xff) < 40)
										continue;
									const float dx = ((float)x + 0.5f - center) / radius, dy = ((float)y + 0.5f - center) / radius;
									const float bulge = std::sqrt(std::max(1.0f - dx * dx - dy * dy, 0.05f));
									const int column = (int)std::floor(std::atan2(dx, bulge) * 2.55f + 8.0f), row = (int)std::floor(std::atan2(dy, bulge) * 2.55f + 8.0f);
									if (((column + row) & 1) != 0)
										bitmap.setPixel(x, y, toPixel((int)((color & 0xff) * 5 / 10), (int)(((color >> 8) & 0xff) * 4 / 10), (int)(((color >> 16) & 0xff) * 4 / 10)));
								}
							}
						}
						origin = Vec2i(size / 2, size / 2);
						break;
					}

					case LINK:
						bitmap.create(9, 9, 0);
						paintBall(bitmap, 4.5f, 4.5f, 4.2f, Color(0.6f, 0.6f, 0.68f));
						for (int k = 0; k < 4; ++k)
							bitmap.setPixel(4 + (k & 1), 4 + (k >> 1), 0);
						origin = Vec2i(4, 4);
						break;

					case WHITE_LEFT:
					case WHITE_RIGHT:
						// Hit: what's black is white, like the game does it with its colors
						if (!robotnikraid::paintRobotnik(2, picture == WHITE_RIGHT, bitmap, origin))
							break;
						for (int k = 0; k < bitmap.getPixelCount(); ++k)
						{
							uint32& pixel = bitmap.getData()[k];
							if ((pixel >> 24) != 0 && (pixel & 0xff) < 0x48 && ((pixel >> 8) & 0xff) < 0x48 && ((pixel >> 16) & 0xff) < 0x48)
								pixel = 0xffffffff;
						}
						break;

					case SIGHT:
						bitmap.create(31, 31, 0);
						for (int y = 0; y < 31; ++y)
						{
							for (int x = 0; x < 31; ++x)
							{
								const float distance = std::sqrt((float)((x - 15) * (x - 15) + (y - 15) * (y - 15)));
								const bool isCross = (x == 15 || y == 15) && distance > 4.0f;
								if (std::fabs(distance - 11.0f) < 1.1f || isCross)
									bitmap.setPixel(x, y, 0xffffffff);
							}
						}
						origin = Vec2i(15, 15);
						break;

					case FLAME_1:
					case FLAME_2:
					case FLAME_3:
					{
						const float phase = (float)(picture - FLAME_1) * 2.1f;
						bitmap.create(20, 34, 0);
						for (int y = 0; y < 34; ++y)
						{
							const float up = (float)(33 - y) / 33.0f;
							const float middle = 10.0f + std::sin(phase + up * 5.0f) * 3.0f * up;
							const float half = 8.5f * std::pow(1.0f - up, 0.7f) * (0.8f + 0.2f * std::sin(phase * 1.7f + up * 9.0f)) * ((up < 0.12f) ? 0.8f : 1.0f);
							for (int x = 0; x < 20; ++x)
							{
								const float side = std::fabs((float)x + 0.5f - middle);
								if (side > half)
									continue;
								const float heat = (1.0f - side / std::max(half, 0.1f)) * (1.0f - up * 0.6f);
								bitmap.setPixel(x, y, (heat > 0.62f) ? toPixel(255, 250, 200) : (heat > 0.38f) ? toPixel(255, 210, 60) : (heat > 0.16f) ? toPixel(255, 130, 24) : toPixel(208, 48, 16));
							}
						}
						origin = Vec2i(10, 33);
						break;
					}

					default:		// WAVE
						bitmap.create(22, 18, 0);
						for (int y = 0; y < 18; ++y)
						{
							for (int x = 0; x < 22; ++x)
							{
								const float along = ((float)x + 0.5f) / 22.0f;
								const float top = 17.0f - 16.0f * std::sin(along * 3.1416f) * (0.55f + 0.45f * along);
								if ((float)y >= top)
									bitmap.setPixel(x, y, ((float)y < top + 2.0f) ? toPixel(255, 255, 230) : ((float)y < top + 6.0f) ? toPixel(255, 214, 110) : toPixel(214, 140, 66));
							}
						}
						origin = Vec2i(11, 17);
						break;
				}
			}

			void preparePictures()
			{
				visitjobs::preparePictures();
				if (gKeys[0] != 0 && SpriteCollection::instance().hasSprite(gKeys[0]))
					return;
				for (int k = 0; k < NUM_PICTURES; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_madeboss_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					Vec2i origin;
					paint(k, sprite.accessBitmap(), origin);
					sprite.mOffset = Vec2i(-origin.x, -origin.y);
					++item.mChangeCounter;
				}
			}

			Vec2i toScreen(float x, float y)  { return Vec2i(roundToInt(x) - (int)emu().readMemory16(0xffffee80), roundToInt(y) - (int)(int16)emu().readMemory16(0xffffee84)); }

			void drawIt(Picture picture, float x, float y, uint16 queue, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f), bool flip = false)
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[picture], toScreen(x, y), 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}

			// ----- The Egg Mobile -----

			void enter(Phase phase)
			{
				gBoss.mPhase = phase;
				gBoss.mTicks = 0;
				gBoss.mCount = 0;
				gBoss.mWait = 0;
			}

			void flyTo(const Vec2f& goal, float fastest, float acceleration)
			{
				const Vec2f wanted(clamp((goal.x - gBoss.mPosition.x) * 0.09f, -fastest, fastest), clamp((goal.y - gBoss.mPosition.y) * 0.09f, -fastest, fastest));
				gBoss.mSpeed.x += clamp(wanted.x - gBoss.mSpeed.x, -acceleration, acceleration);
				gBoss.mSpeed.y += clamp(wanted.y - gBoss.mSpeed.y, -acceleration, acceleration);
				gBoss.mPosition += gBoss.mSpeed;
			}

			bool isAngry()  { return gBoss.mHits * 3 <= gBoss.mMost * 2; }
			int getRest()  { return isAngry() ? 64 : 92; }		// Between two attacks

			Thing* add(Thing::What what, const Vec2f& position, const Vec2f& speed)
			{
				if (gThings.size() >= 24)
					return nullptr;
				Thing thing;
				thing.mWhat = what;
				thing.mPosition = position;
				thing.mSpeed = speed;
				gThings.push_back(thing);
				return &gThings.back();
			}

			Vec2f getBallPosition()
			{
				return gBoss.mPosition + Vec2f(std::sin(gBoss.mSwing), std::cos(gBoss.mSwing)) * (18.0f + gBoss.mBall);
			}

			void startAttack()
			{
				// One weapon to begin with; once he's angry, both
				gBoss.mWeapon = gWeapons[isAngry() ? (gBoss.mRound & 1) : 0];
				++gBoss.mRound;
				enter(Phase::ATTACKS);
				gBoss.mFrom = gBoss.mPosition;
				gBoss.mAim = gBoss.mPosition;
			}

			void endAttack()
			{
				enter(Phase::HOVERS);
			}

			void updateWeapon()
			{
				const Vec2f character = getCharacter();
				const int ticks = gBoss.mTicks;
				const float middle = (gLeft + gRight) * 0.5f;
				const float ground = getGround(gBoss.mPosition.x);
				const bool angry = isAngry();
				const float bob = std::sin((float)gBoss.mAge * 0.06f) * 5.0f;
				if (gBoss.mWeapon != Weapon::DIVE && gBoss.mWeapon != Weapon::FIRE)
					gBoss.mFacingRight = (character.x > gBoss.mPosition.x);
				switch (gBoss.mWeapon)
				{
					case Weapon::BOMBS:
					{
						flyTo(Vec2f(clamp(character.x + ((gBoss.mRound & 1) ? 90.0f : -90.0f), gLeft + 50.0f, gRight - 50.0f), ground - HIGH + 8.0f + bob), 1.8f, 0.08f);
						const int step = angry ? 24 : 34;
						if (ticks >= 30 && (ticks - 30) % step == 0 && gBoss.mCount < (angry ? 4 : 3))
						{
							++gBoss.mCount;
							const float time = 46.0f;
							const float way = character.x + (float)(int16)emu().readMemory16(0xffffb018) / 256.0f * 16.0f - gBoss.mPosition.x;
							add(Thing::What::BOMB, gBoss.mPosition + Vec2f(0.0f, 16.0f), Vec2f(clamp(way / time, -4.5f, 4.5f), -2.2f));
							playSound(SFX_THROW);
						}
						if (ticks > 200)
							endAttack();
						break;
					}

					case Weapon::BALL:
					{
						const int LENGTH = angry ? 400 : 330;
						const float goal = middle + std::sin((float)ticks * 0.012f) * (gRight - gLeft) * 0.32f;
						flyTo(Vec2f(goal, ground - HIGH - 2.0f), 2.4f, 0.09f);
						gBoss.mBall = clamp(std::min((float)ticks * 1.4f, (float)(LENGTH + 40 - ticks) * 1.8f), 0.0f, 66.0f);
						gBoss.mSwing = std::sin((float)ticks * (angry ? 0.062f : 0.050f)) * 1.15f * saturate((float)ticks / 60.0f);
						if (gBoss.mBall > 20.0f && std::fabs(std::fmod((float)ticks * (angry ? 0.062f : 0.050f), 3.1416f)) < 0.06f)
							playSound(0x4d);
						const Vec2f ball = getBallPosition();
						if (gBoss.mBall > 10.0f && std::fabs(ball.x - character.x) < 22.0f && std::fabs(ball.y - character.y) < 26.0f)
							hurt(ball.x);
						if (ticks > LENGTH + 40)
						{
							gBoss.mBall = 0.0f;
							endAttack();
						}
						break;
					}

					case Weapon::FIRE:
					{
						// From one side to the other, with a fire every few steps. There's room between them
						const bool toRight = (gBoss.mFrom.x < middle);
						const float start = toRight ? (gLeft + 34.0f) : (gRight - 34.0f);
						if (gBoss.mCount == 0)
						{
							gBoss.mFacingRight = toRight;
							flyTo(Vec2f(start, ground - HIGH + 12.0f), 3.2f, 0.14f);
							if (ticks > 40 && std::fabs(gBoss.mPosition.x - start) < 14.0f)
								gBoss.mCount = 1;
							break;
						}
						gBoss.mSpeed = Vec2f(toRight ? (angry ? 2.9f : 2.2f) : (angry ? -2.9f : -2.2f), 0.0f);
						gBoss.mPosition.x += gBoss.mSpeed.x;
						gBoss.mPosition.y += (ground - HIGH + 14.0f + bob - gBoss.mPosition.y) * 0.1f;
						const float way = std::fabs(gBoss.mPosition.x - start);
						if (way > (float)(gBoss.mCount - 1) * 74.0f + 20.0f)
						{
							++gBoss.mCount;
							add(Thing::What::FIRE, gBoss.mPosition + Vec2f(0.0f, 18.0f), Vec2f(0.0f, 2.0f));
							playSound(SFX_FIRE);
						}
						if (toRight ? (gBoss.mPosition.x > gRight - 40.0f) : (gBoss.mPosition.x < gLeft + 40.0f))
							endAttack();
						break;
					}

					case Weapon::RAY:
					{
						const int AIMS = angry ? 48 : 62;
						const int ROUND = AIMS + 52;
						const int part = ticks % ROUND;
						flyTo(Vec2f(clamp(gBoss.mFrom.x, gLeft + 60.0f, gRight - 60.0f), ground - HIGH + bob), 2.0f, 0.08f);
						if (part < AIMS)
						{
							const Vec2f step = character - gBoss.mAim;
							gBoss.mAim += step * 0.12f;
							if (part % 12 == 0)
								playSound(SFX_WARNING);
						}
						else if (part == AIMS + 26)
						{
							playSound(SFX_RAY);
							robotnikraid::spawnExplosion(roundToInt(gBoss.mAim.x), roundToInt(gBoss.mAim.y));
							if (std::fabs(gBoss.mAim.x - character.x) < 24.0f && std::fabs(gBoss.mAim.y - character.y) < 28.0f)
								hurt(gBoss.mAim.x);
						}
						if (ticks >= ROUND * (angry ? 3 : 2) - 1)
							endAttack();
						break;
					}

					case Weapon::SPIKES:
					{
						flyTo(Vec2f((gBoss.mFrom.x < middle) ? (gLeft + 48.0f) : (gRight - 48.0f), ground - HIGH + bob), 2.6f, 0.1f);
						if (ticks >= 45 && (ticks - 45) % 46 == 0 && gBoss.mCount < (angry ? 4 : 3))
						{
							const float side = (gBoss.mPosition.x < middle) ? 1.0f : -1.0f;
							add(Thing::What::SPIKES, gBoss.mPosition + Vec2f(0.0f, 14.0f), Vec2f(side * (1.7f + 0.5f * (float)(gBoss.mCount % 3)), 0.0f));
							++gBoss.mCount;
							playSound(SFX_THROW);
						}
						if (ticks > 260)
							endAttack();
						break;
					}

					case Weapon::BADNIKS:
					{
						flyTo(Vec2f(middle + std::sin((float)ticks * 0.02f) * 130.0f, ground - HIGH - 8.0f + bob), 2.4f, 0.09f);
						if ((ticks == 40 || ticks == 95) && gBoss.mCount < 2)
						{
							int still = 0;
							for (const Thing& thing : gThings)
								still += (thing.mWhat == Thing::What::BADNIK);
							const int kind = madezone::getGuestKind(dice(5));
							if (still < 3 && kind >= 0 && madeguests::isReadyToDrop(kind))
							{
								if (Thing* thing = add(Thing::What::BADNIK, gBoss.mPosition + Vec2f(0.0f, 20.0f), Vec2f((ticks == 40) ? -0.7f : 0.7f, 0.0f)))
									thing->mKind = kind;
								playSound(SFX_THROW);
							}
							++gBoss.mCount;
						}
						if (ticks > 170)
							endAttack();
						break;
					}

					case Weapon::DIVE:
					{
						const bool toRight = (gBoss.mFrom.x < middle);
						const float start = toRight ? (gLeft + 40.0f) : (gRight - 40.0f);
						const float end = toRight ? (gRight - 40.0f) : (gLeft + 40.0f);
						const int WARNS = angry ? 70 : 88;
						const int DIVES = angry ? 62 : 78;
						gBoss.mFacingRight = toRight;
						if (ticks < WARNS)
						{
							flyTo(Vec2f(start, ground - HIGH - 12.0f), 3.6f, 0.16f);
							if (ticks > WARNS - 36)
							{
								gBoss.mPosition.x += ((ticks / 2) & 1) ? 1.5f : -1.5f;
								if (ticks % 12 == 0)
									playSound(SFX_WARNING);
							}
							gBoss.mAim = gBoss.mPosition;
						}
						else
						{
							if (ticks == WARNS)
								playSound(0xb6);
							const float share = saturate((float)(ticks - WARNS) / (float)DIVES);
							gBoss.mPosition.x = gBoss.mAim.x + (end - gBoss.mAim.x) * share;
							const float low = getGround(gBoss.mPosition.x) - 27.0f;
							gBoss.mPosition.y = gBoss.mAim.y + (low - gBoss.mAim.y) * std::pow(std::max(std::sin(share * 3.1416f), 0.0f), 0.6f);
							gBoss.mSpeed = Vec2f();
							if (share >= 1.0f)
								endAttack();
						}
						break;
					}

					default:		// STOMP
					{
						const int FOLLOWS = angry ? 64 : 84;
						if (gBoss.mCount == 0)
						{
							if (ticks < FOLLOWS)
							{
								flyTo(Vec2f(clamp(character.x, gLeft + 30.0f, gRight - 30.0f), ground - HIGH - 14.0f), 3.8f, 0.2f);
							}
							else if (ticks < FOLLOWS + 22)
							{
								gBoss.mSpeed = Vec2f();
								gBoss.mPosition.x += ((ticks / 2) & 1) ? 1.5f : -1.5f;
							}
							else
							{
								gBoss.mSpeed.x = 0.0f;
								gBoss.mSpeed.y = std::min(gBoss.mSpeed.y + 0.7f, 11.0f);
								gBoss.mPosition.y += gBoss.mSpeed.y;
								if (gBoss.mPosition.y >= ground - 25.0f)
								{
									gBoss.mPosition.y = ground - 25.0f;
									gBoss.mSpeed = Vec2f();
									gBoss.mCount = 1;
									gBoss.mWait = angry ? 46 : 70;
									playSound(SFX_STOMP);
									add(Thing::What::WAVE, Vec2f(gBoss.mPosition.x - 20.0f, ground), Vec2f(-3.0f, 0.0f));
									add(Thing::What::WAVE, Vec2f(gBoss.mPosition.x + 20.0f, ground), Vec2f(3.0f, 0.0f));
									emu().writeMemory16(0xffffeecc, 0x0010);		// The ground shakes
								}
							}
						}
						else if (--gBoss.mWait <= 0)
						{
							endAttack();
						}
						break;
					}
				}
			}

			void updateThings()
			{
				const Vec2f character = getCharacter();
				const auto touches = [&character](const Thing& thing, float width, float height, float up)
				{
					return std::fabs(thing.mPosition.x - character.x) < width && std::fabs(thing.mPosition.y - up - character.y) < height;
				};
				for (Thing& thing : gThings)
				{
					++thing.mAge;
					const float ground = getGround(thing.mPosition.x);
					switch (thing.mWhat)
					{
						case Thing::What::BOMB:
							if (!thing.mLanded)
							{
								thing.mSpeed.y = std::min(thing.mSpeed.y + 0.19f, 7.0f);
								thing.mPosition += thing.mSpeed;
								thing.mAngle += thing.mSpeed.x * 0.06f;
								if (thing.mPosition.y > ground - 8.0f)
								{
									thing.mPosition.y = ground - 8.0f;
									thing.mLanded = (thing.mSpeed.y < 2.0f);
									thing.mSpeed.y *= -0.4f;
									thing.mSpeed.x *= 0.5f;
								}
							}
							if (thing.mAge > 100)
							{
								thing.mGone = true;
								playSound(SFX_EXPLOSION);
								for (int k = 0; k < 3; ++k)
									robotnikraid::spawnExplosion(roundToInt(thing.mPosition.x) + (k - 1) * 16, roundToInt(thing.mPosition.y) - ((k == 1) ? 14 : 0));
								if (touches(thing, 36.0f, 40.0f, 0.0f))
									hurt(thing.mPosition.x);
							}
							break;

						case Thing::What::SPIKES:
							thing.mSpeed.y += 0.2f;
							thing.mPosition += thing.mSpeed;
							thing.mAngle += thing.mSpeed.x * 0.07f;
							if (thing.mPosition.y > ground - 12.0f && thing.mSpeed.y > 0.0f)
							{
								thing.mPosition.y = ground - 12.0f;
								thing.mSpeed.y = -4.6f;
								playSound(SFX_BOUNCE);
							}
							if (thing.mAge < 420 && ((thing.mPosition.x < gLeft + 14.0f && thing.mSpeed.x < 0.0f) || (thing.mPosition.x > gRight - 14.0f && thing.mSpeed.x > 0.0f)))
							{
								if (thing.mKind++ == 0)
									thing.mSpeed.x *= -1.0f;		// Back once
							}
							if (touches(thing, 17.0f, 24.0f, 0.0f))
								hurt(thing.mPosition.x);
							thing.mGone = (thing.mPosition.x < gLeft - 40.0f || thing.mPosition.x > gRight + 40.0f);
							break;

						case Thing::What::FIRE:
							if (!thing.mLanded)
							{
								thing.mSpeed.y = std::min(thing.mSpeed.y + 0.3f, 6.0f);
								thing.mPosition += thing.mSpeed;
								if (thing.mPosition.y >= ground)
								{
									thing.mPosition.y = ground;
									thing.mLanded = true;
									thing.mAge = 0;
								}
							}
							else if (thing.mAge > 12 && thing.mAge < 118 && touches(thing, 15.0f, 24.0f, 12.0f) && (emu().readMemory8(0xffffb02b) & 0x10) == 0)		// Not through a fire shield
							{
								hurt(thing.mPosition.x);
							}
							thing.mGone = thing.mLanded && thing.mAge > 130;
							break;

						case Thing::What::WAVE:
							thing.mPosition.x += thing.mSpeed.x;
							thing.mPosition.y = getGround(thing.mPosition.x);
							if (touches(thing, 14.0f, 22.0f, 6.0f) && isOnGround())
								hurt(thing.mPosition.x);
							thing.mGone = (thing.mPosition.x < gLeft - 20.0f || thing.mPosition.x > gRight + 20.0f);
							break;

						case Thing::What::BADNIK:
							thing.mPosition.x = clamp(thing.mPosition.x + thing.mSpeed.x + std::sin((float)thing.mAge * 0.06f) * 0.6f, gLeft + 30.0f, gRight - 30.0f);
							thing.mPosition.y += 1.5f;
							if (thing.mPosition.y >= ground)
							{
								madeguests::drop(thing.mKind, roundToInt(thing.mPosition.x), roundToInt(ground));
								thing.mGone = true;
							}
							break;
					}
				}
				gThings.erase(std::remove_if(gThings.begin(), gThings.end(), [](const Thing& thing) { return thing.mGone; }), gThings.end());
			}

			void bounceOff(const Vec2f& from)
			{
				EmulatorInterface& emulatorInterface = emu();
				const float speedX = std::max(std::fabs((float)(int16)emulatorInterface.readMemory16(0xffffb018) / 256.0f), 2.0f);
				const float speedY = std::fabs((float)(int16)emulatorInterface.readMemory16(0xffffb01a) / 256.0f);
				const bool below = (getCharacter().y > from.y + 10.0f);
				emulatorInterface.writeMemory16(0xffffb018, (uint16)(int16)(((getCharacter().x < from.x) ? -speedX : speedX) * 256.0f));
				if (!isOnGround())
					emulatorInterface.writeMemory16(0xffffb01a, (uint16)(int16)((below ? std::max(speedY, 1.0f) : -std::max(speedY, 3.5f)) * 256.0f));
				else
					emulatorInterface.writeMemory16(0xffffb01c, (uint16)(int16)(((getCharacter().x < from.x) ? -speedX : speedX) * 256.0f));
			}

			bool gHasOwnSong = false;

			void changeTheMusic(bool toBoss)
			{
				static const uint8 SONGS[3] = { 0x18, 0x19, 0x2e };
				if (toBoss && gMusic < 0)
				{
					gMusic = changeMusic(SONGS[dice(3)]);
					gHasOwnSong = (gMachine >= 0 && bossmachines::playSong((bossmachines::Kind)gMachine));
				}
				else if (!toBoss && gMusic >= 0)
				{
					if (gHasOwnSong)
						AudioOut::instance().getAudioPlayer().stopAllSoundsByChannel(0);
					gHasOwnSong = false;
					changeMusic((uint8)gMusic);
					gMusic = -1;
				}
			}

			// The machines have their own idea of what the boss is; hits, ways in and out are the same for all of them
			bossmachines::Body gBody;

			// Nobody in it who could talk, or fly away
			const char* getLine(int line, const char* usual)
			{
				const char* text = (gMachine >= 0) ? bossmachines::getOtherLine((bossmachines::Kind)gMachine, line) : nullptr;
				return (nullptr != text) ? text : usual;
			}
			bool isSilent()  { return gMachine >= 0 && !bossmachines::hasPilot((bossmachines::Kind)gMachine) && nullptr == bossmachines::getOtherLine((bossmachines::Kind)gMachine, 0); }
			bool isAlone()  { return gMachine >= 0 && !bossmachines::hasPilot((bossmachines::Kind)gMachine); }
			bool hasOwnEntrance()  { return gMachine >= (int)bossmachines::Kind::LUMBERJACK; }

			void onBeaten()
			{
				++gBoss.mRound;
				if (gMachine >= 0)
					bossmachines::onBeaten();
				gThings.clear();
				madeguests::removeDropped();
				changeTheMusic(false);
				RMX_LOG_INFO("Act Machine: the boss is beaten, " << gName);
			}

			void takeHit(bool isFromAfar = false)
			{
				const bool wasAngry = isAngry();
				--gBoss.mHits;
				gBoss.mFlash = 36;
				if (gMachine >= 0)
					bossmachines::onHit(gBody);
				if (gBoss.mPhase == Phase::HOVERS)
					gBoss.mTicks = std::max(gBoss.mTicks, getRest() - 16);		// He doesn't wait for the next one
				playSound(SFX_HIT);
				if (!isFromAfar)
					bounceOff(gBoss.mPosition);
				static const char* const LINES[6] = { "OUCH! That was FRESHLY PAINTED!", "Not the FACE!", "Do you know what this COSTS?!", "Stop that! STOP it!", "Hey! No touching!", "I'll send you the BILL!" };
				if (gBoss.mHits <= 0)
				{
					onBeaten();
					enter(Phase::EXPLODES);
					tell(getLine(7, "NO! It had a WARRANTY!!"), 130);
				}
				else if (isAngry() && !wasAngry)
				{
					if (gMachine >= 0)
						bossmachines::onAngry();
					tell((gMachine >= 0) ? bossmachines::getAngryLine((bossmachines::Kind)gMachine) : "That's IT! Time for WEAPON NUMBER TWO!", 130);
				}
				else if (gBossSpeech.mFrames < 20)
				{
					{
					const int line = dice(6);
					tell(getLine(line, LINES[line]), 80);
				}
				}
			}

			void updateMobile()
			{
				Boss& boss = gBoss;
				++boss.mTicks;
				++boss.mAge;
				boss.mFlash = std::max(boss.mFlash - 1, 0);
				const Vec2f character = getCharacter();
				const float ground = getGround(clamp(boss.mPosition.x, gLeft, gRight));
				switch (boss.mPhase)
				{
					case Phase::ENTERS:
						flyTo(Vec2f((gLeft + gRight) * 0.5f + 60.0f, ground - HIGH - 4.0f + std::sin((float)boss.mAge * 0.06f) * 5.0f), 2.6f, 0.08f);
						boss.mFacingRight = (character.x > boss.mPosition.x);
						if (boss.mTicks == 50)
							tell((gMachine >= 0) ? bossmachines::getGreeting((bossmachines::Kind)gMachine) : "My machine builds BOSSES, too! HOHOHO!", 140);
						if (gMachine >= 0)
						{
							gBody.mPosition = boss.mPosition;
							gBody.mFacingRight = boss.mFacingRight;
							bossmachines::updateEntrance(gBody);
							if (hasOwnEntrance())
							{
								boss.mPosition = gBody.mPosition;
								boss.mFacingRight = gBody.mFacingRight;
							}
							if (boss.mTicks > 170 || (boss.mTicks > 130 && hasOwnEntrance()))
								enter(Phase::ATTACKS);
						}
						else if (boss.mTicks > 170)
						{
							startAttack();
						}
						break;

					case Phase::HOVERS:
					{
						// Low enough to be hit, and that's the time to do it
						const float side = ((boss.mRound & 1) != 0) ? 1.0f : -1.0f;
						const float goalX = (gLeft + gRight) * 0.5f + side * (gRight - gLeft) * 0.26f;
						flyTo(Vec2f(goalX, ground - LOW + std::sin((float)boss.mAge * 0.06f) * 7.0f), 2.1f, 0.07f);
						if (std::fabs(character.x - boss.mPosition.x) > 12.0f)
							boss.mFacingRight = (character.x > boss.mPosition.x);
						if (boss.mTicks > getRest())
							startAttack();
						break;
					}

					case Phase::ATTACKS:
						if (gMachine >= 0)
						{
							gBody.mIsAngry = isAngry();
							bossmachines::update(gBody);
							boss.mPosition = gBody.mPosition;
							boss.mFacingRight = gBody.mFacingRight;
							if (boss.mPhase != Phase::ATTACKS)		// Its own weapon has beaten it
								return;
							break;
						}
						updateWeapon();
						break;

					case Phase::EXPLODES:
						boss.mPosition.y += (boss.mTicks < 90) ? 0.25f : 0.0f;
						if (boss.mTicks % 7 == 1 && boss.mTicks < 130)
						{
							robotnikraid::spawnExplosion(roundToInt(boss.mPosition.x) + dice(56) - 28, roundToInt(boss.mPosition.y) + dice(48) - 26);
							playSound(SFX_EXPLOSION);
						}
						if (boss.mTicks > 150)
						{
							if (gMachine >= 0)
							{
								// Only the Egg Mobile is left of it
								for (int k = 0; k < 8; ++k)
									robotnikraid::spawnExplosion(roundToInt(boss.mPosition.x) + (k % 4) * 22 - 33, roundToInt(boss.mPosition.y) + (k / 4) * 28 - 10 - (k & 1) * 12);
								playSound(SFX_EXPLOSION);
							}
							enter(isAlone() ? Phase::GONE : Phase::FLEES);
							boss.mSpeed = Vec2f(0.0f, 2.0f);
							boss.mFacingRight = true;
							tell(getLine(8, "Back to the DRAWING BOARD!"), 120);
						}
						break;

					case Phase::FLEES:
						boss.mSpeed.y = std::max(boss.mSpeed.y - 0.07f, -2.4f);
						boss.mSpeed.x = std::min(boss.mSpeed.x + 0.09f, 5.0f);
						boss.mPosition += boss.mSpeed;
						if (boss.mTicks % 14 == 0 && boss.mTicks < 120)
							robotnikraid::spawnExplosion(roundToInt(boss.mPosition.x) - 20, roundToInt(boss.mPosition.y) + 6);
						if (boss.mTicks > 200)
							enter(Phase::GONE);
						break;

					default:
						break;
				}
				if (boss.mPhase != Phase::ENTERS && boss.mPhase != Phase::HOVERS && boss.mPhase != Phase::ATTACKS)
				{
					if (gMachine >= 0)
						bossmachines::updateRest();
					return;
				}
				if (gMachine >= 0)
				{
					if (!isAlive() || boss.mFlash > 0 || boss.mPhase == Phase::ENTERS)
						return;
					const bossmachines::Touch touch = bossmachines::getTouch(gBody);
					if (touch == bossmachines::Touch::NONE)
						return;
					// Spikes don't mind somebody who's only blinking, it takes real invincibility or a super form
					const bool isInvincible = (emu().readMemory8(0xffffb02b) & 0x02) != 0 || emu().readMemory8(0xfffffe19) != 0;
					if (isAttacking() && (touch == bossmachines::Touch::WEAK || isInvincible))
						takeHit();
					else
						hurt(boss.mPosition.x);
					return;
				}
				if (!isAlive() || boss.mFlash > 0 || std::fabs(character.x - boss.mPosition.x) > 36.0f || std::fabs(character.y - boss.mPosition.y) > 36.0f)
					return;
				if (isAttacking())
					takeHit();
				else if (boss.mPhase != Phase::ENTERS)
					hurt(boss.mPosition.x);
			}
		}


		void plan(uint32 seed, int level, Who who)
		{
			clear();
			gIsMecha = (who == Who::MECHA_SONIC || who == Who::DUEL);
			if (gIsMecha)
			{
				gName = "MECHA SONIC";
				mechaboss::plan(seed, who == Who::DUEL);
				return;
			}
			gState = (seed ^ 0x626f7373u) | 1;
			for (int k = 0; k < 5; ++k)
				dice(2);
			gLevel = std::max(level, 0);
			gWeapons[0] = (Weapon)dice(NUM_WEAPONS);
			gWeapons[1] = (Weapon)(((int)gWeapons[0] + 1 + dice(NUM_WEAPONS - 1)) % NUM_WEAPONS);
			static const char* const FIRST[NUM_WEAPONS] = { "BLAST", "SWING", "TOAST", "ZAP", "SPIKE", "SWARM", "CRASH", "STOMP" };
			static const char* const SECOND[NUM_WEAPONS] = { "BOMBER", "WRECKER", "GRILL", "BLASTER", "BOUNCER", "HATCHER", "DIVER", "SQUASHER" };
			static const Color TINTS[6] = { Color(1.0f, 1.0f, 1.0f), Color(1.0f, 0.75f, 0.7f), Color(0.75f, 0.95f, 1.0f), Color(0.8f, 1.0f, 0.75f), Color(1.0f, 0.95f, 0.6f), Color(0.9f, 0.75f, 1.0f) };
			gTint = TINTS[dice(6)];
			gMachine = (dice(100) < 85) ? dice((int)bossmachines::Kind::_NUM) : -1;
			while (who == Who::ROBOTNIK && gMachine >= 0 && !bossmachines::hasPilot((bossmachines::Kind)gMachine))
				gMachine = dice((int)bossmachines::Kind::_NUM);
			bossmachines::setVariant(dice(100));
			gName = (gMachine >= 0) ? std::string(bossmachines::getName((bossmachines::Kind)gMachine)) : String(0, "EGG %s %s %d", FIRST[(int)gWeapons[0]], SECOND[(int)gWeapons[1]], 2 + dice(98)).toStdString();
			preparePictures();
			if (gMachine >= 0)
				bossmachines::prepare((bossmachines::Kind)gMachine);
			robotnikraid::prepareRobotnik();
		}

		const std::string& getName()  { return gName; }

		void begin(int arenaFrom, int arenaTo)
		{
			gThings.clear();
			gBoss = Boss();
			if (gIsMecha)
			{
				mechaboss::begin((float)arenaFrom, (float)arenaTo);
				return;
			}
			gLeft = (float)arenaFrom + 8.0f;
			gRight = (float)arenaTo - 8.0f;
			gBoss.mMost = gBoss.mHits = getMostHits();
			gBoss.mPosition = Vec2f((float)emu().readMemory16(0xffffee80) + (float)VideoOut::instance().getScreenWidth() + 50.0f, getGround(gRight) - 190.0f);
			gBoss.mWait = 0;
			gBody = bossmachines::Body();
			gBody.mPosition = gBoss.mPosition;
			if (gMachine >= 0)
				bossmachines::begin((bossmachines::Kind)gMachine, gLeft, gRight);
			enter(Phase::ENTERS);
			changeTheMusic(true);
			RMX_LOG_INFO("Act Machine: boss " << gName << ", " << gBoss.mHits << " hits");
		}

		int getMostHits()			{ return (gMachine >= 0) ? bossmachines::getMostHits((bossmachines::Kind)gMachine, gLevel) : std::min(8 + gLevel, 12); }
		int getHitsLeft()			{ return gBoss.mHits; }
		void setHitsLeft(int hits)	{ gBoss.mHits = clamp(hits, 1, gBoss.mMost); }

		void hitFromAfar()
		{
			if (!gIsMecha && (gBoss.mPhase == Phase::ENTERS || gBoss.mPhase == Phase::HOVERS || gBoss.mPhase == Phase::ATTACKS))
				takeHit(true);
		}

		void hurtBy(float fromX)  { hurt(fromX); }
		bool isCharacterAttacking()  { return isAttacking(); }
		void bounceCharacter(const Vec2f& from)  { bounceOff(from); }

		void comment(const char* text, int frames)
		{
			if (gBossSpeech.mFrames < 20)
				tell(text, frames);
		}

		void drawProp(Prop prop, float x, float y, uint16 queue, const Color& color, float angle, const Vec2f& scale, bool flip, int age)
		{
			drawIt((prop == Prop::BOMB) ? BOMB : (prop == Prop::WAVE) ? WAVE : (Picture)(FLAME_1 + (age / 4) % 3), x, y, queue, color, angle, scale, flip);
		}

		void clear()
		{
			if (gMachine >= 0 && gBoss.mPhase != Phase::NONE)
				bossmachines::clear();
			if (!gThings.empty() || gBoss.mPhase != Phase::NONE)
				madeguests::removeDropped();
			if (gIsMecha)
				mechaboss::clear();
			gBoss = Boss();
			gBossSpeech = Speech();
			gThings.clear();
			gMusic = -1;		// The act gets loaded again, and has its own one then
		}

		bool isRunning()  { return gIsMecha ? mechaboss::isRunning() : (gBoss.mPhase != Phase::NONE && gBoss.mPhase != Phase::GONE); }
		bool isBeaten()   { return gIsMecha ? mechaboss::isBeaten() : (gBoss.mPhase == Phase::EXPLODES || gBoss.mPhase == Phase::FLEES || gBoss.mPhase == Phase::GONE); }

		void update()
		{
			if (!isRunning())
				return;
			if (gIsMecha)
			{
				mechaboss::update();
				return;
			}
			if (gBossSpeech.mFrames > 0)
			{
				--gBossSpeech.mFrames;
				++gBossSpeech.mAge;
			}
			robotnikraid::prepareRobotnik();
			updateMobile();
			updateThings();
		}

		void draw()
		{
			if (!isRunning())
				return;
			if (gIsMecha)
			{
				mechaboss::draw();
				return;
			}
			for (const Thing& thing : gThings)
			{
				switch (thing.mWhat)
				{
					case Thing::What::BOMB:
					{
						const bool red = (thing.mAge > 55 && (thing.mAge / 4) % 2 == 0);
						drawIt(BOMB, thing.mPosition.x, thing.mPosition.y, QUEUE, red ? Color(1.0f, 0.4f, 0.35f) : Color::WHITE, thing.mAngle);
						break;
					}
					case Thing::What::SPIKES:
						drawIt(SPIKE_BALL, thing.mPosition.x, thing.mPosition.y, QUEUE, Color::WHITE, thing.mAngle);
						break;
					case Thing::What::FIRE:
					{
						const float size = !thing.mLanded ? 0.45f : (0.45f + 0.75f * saturate((float)thing.mAge / 14.0f)) * saturate((float)(130 - thing.mAge) / 16.0f);
						drawIt((Picture)(FLAME_1 + (thing.mAge / 4) % 3), thing.mPosition.x, thing.mPosition.y + 2.0f, 0x9e10, Color::WHITE, 0.0f, Vec2f(size, size * (1.0f + 0.1f * std::sin((float)thing.mAge * 0.5f))));
						break;
					}
					case Thing::What::WAVE:
						drawIt(WAVE, thing.mPosition.x, thing.mPosition.y + 1.0f, QUEUE, Color(1.0f, 1.0f, 1.0f, 0.9f), 0.0f, Vec2f(1.0f, 0.9f + 0.15f * std::sin((float)thing.mAge * 0.7f)), thing.mSpeed.x < 0.0f);
						break;
					case Thing::What::BADNIK:
					{
						const Vec2i place = toScreen(thing.mPosition.x, thing.mPosition.y);
						const int height = madeguests::drawFalling(thing.mKind, place.x, place.y, QUEUE);
						visitjobs::drawPicture(visitjobs::PARACHUTE, thing.mPosition.x, thing.mPosition.y - (float)height, QUEUE - 1);
						break;
					}
				}
			}
			if (gBoss.mPhase == Phase::NONE)
				return;
			if (gBoss.mBall > 0.0f && gBoss.mPhase == Phase::ATTACKS)
			{
				const Vec2f ball = getBallPosition();
				for (int k = 1; k <= 6; ++k)
				{
					const Vec2f link = gBoss.mPosition + Vec2f(0.0f, 12.0f) + (ball - gBoss.mPosition - Vec2f(0.0f, 12.0f)) * ((float)k / 7.0f);
					drawIt(LINK, link.x, link.y, 0x9e10);
				}
				drawIt(WRECKING_BALL, ball.x, ball.y, QUEUE, Color::WHITE, gBoss.mSwing * 0.8f);
			}
			if (gBoss.mPhase == Phase::ATTACKS && gBoss.mWeapon == Weapon::RAY)
			{
				const int AIMS = isAngry() ? 48 : 62;
				const int part = gBoss.mTicks % (AIMS + 52);
				const Vec2f gun = gBoss.mPosition + Vec2f(gBoss.mFacingRight ? 24.0f : -24.0f, 12.0f);
				if (part < AIMS + 26)
				{
					const bool locked = (part >= AIMS);
					drawIt(SIGHT, gBoss.mAim.x, gBoss.mAim.y, 0xae15, locked ? (((part / 3) & 1) ? Color::WHITE : Color(1.0f, 0.1f, 0.1f)) : Color(1.0f, 0.75f, 0.1f, 0.85f), 0.0f, locked ? Vec2f(1.0f, 1.0f) : Vec2f(1.3f, 1.3f));
				}
				else if (part < AIMS + 40)
				{
					const Vec2f way = gBoss.mAim - gun;
					const float strength = 1.0f - (float)(part - AIMS - 26) / 14.0f;
					const int steps = clamp((int)(std::max(std::fabs(way.x), std::fabs(way.y)) / 5.0f), 1, 60);
					for (int k = 0; k <= steps; ++k)
					{
						const Vec2f point = gun + way * ((float)k / (float)steps);
						drawBar(point.x - 5.0f * strength, point.y - 5.0f * strength, 10.0f * strength, 10.0f * strength, Color(1.0f, 0.25f, 0.5f, 0.6f * strength), 0xae14);
						drawBar(point.x - 2.0f * strength, point.y - 2.0f * strength, 4.0f * strength, 4.0f * strength, Color(1.0f, 1.0f, 1.0f, strength), 0xae15);
					}
				}
			}
			if (gMachine >= 0)
				bossmachines::drawArena();
			const Vec2i place = toScreen(gBoss.mPosition.x, gBoss.mPosition.y);
			const bool isHurt = (gBoss.mFlash > 0 || gBoss.mPhase == Phase::EXPLODES || gBoss.mPhase == Phase::FLEES);
			const bool blinks = (gBoss.mFlash > 0 && (gBoss.mFlash / 2) % 2 == 0);
			const int face = isHurt ? 2 : (gBossSpeech.mFrames > 10) ? ((gBoss.mAge / 6) & 1) : ((gBoss.mAge / 20) & 1);
			if (gMachine >= 0 && gBoss.mPhase != Phase::FLEES && gBoss.mPhase != Phase::GONE)
			{
				gBody.mPosition = gBoss.mPosition;
				bossmachines::draw(gBody, face, blinks || (gBoss.mPhase == Phase::EXPLODES && (gBoss.mTicks / 4) % 3 == 0), 1.0f);
				return;
			}
			if (blinks)
			{
				RenderParts::instance().getSpriteManager().drawCustomSprite(gKeys[gBoss.mFacingRight ? WHITE_RIGHT : WHITE_LEFT], place, 0, 0, 0x9e12, Color::WHITE);
				return;
			}
			robotnikraid::drawRobotnik(face, place.x, place.y, gBoss.mFacingRight, 1.0f, Vec2f(1.0f, 1.0f), gTint);
		}

		void render(Drawer& drawer, int width, int height, int pictureTop)
		{
			if (!isRunning())
				return;
			if (gIsMecha)
			{
				mechaboss::render(drawer, width, height, pictureTop);
				return;
			}
			if (gMachine >= 0)
				bossmachines::render(drawer, width, height);
			// Its name and what's left of it, on the right
			const float shown = saturate((float)(gBoss.mAge - 20) / 20.0f);
			if (gBoss.mPhase != Phase::FLEES && shown > 0.0f)
			{
				const int barWidth = gBoss.mMost * 13 + 1;
				const int nameWidth = global::mOxyfontTiny.getWidth(gName);
				const int boxWidth = std::max(barWidth, nameWidth) + 10;
				// Some never leave their place on the right
				const bool isInTheMiddle = (gMachine == (int)bossmachines::Kind::LUMBERJACK || gMachine == (int)bossmachines::Kind::BALLS);
				const int right = isInTheMiddle ? (width / 2 + boxWidth / 2) : (width - 8 + roundToInt((1.0f - shown) * 160.0f));
				const int y = pictureTop + 8 - (isInTheMiddle ? roundToInt((1.0f - shown) * 60.0f) : 0);
				drawer.drawRect(Recti(right - boxWidth, y, boxWidth, 25), Color(0.0f, 0.0f, 0.0f, 0.55f));
				drawer.drawRect(Recti(right - boxWidth, y, boxWidth, 1), Color(1.0f, 0.75f, 0.2f, 0.9f));
				drawer.printText(global::mOxyfontTiny, Recti(right - 5, y + 2, 0, 10), gName, 3, Color(1.0f, 0.85f, 0.45f));
				for (int k = 0; k < gBoss.mMost; ++k)
				{
					const Recti rect(right - 5 - barWidth + k * 13, y + 14, 14, 7);
					const bool left = (k < gBoss.mHits);
					const bool justLost = (k == gBoss.mHits && gBoss.mFlash > 0 && (gBoss.mFlash / 3) % 2 == 0);
					drawer.drawRect(rect, Color(0.1f, 0.05f, 0.08f));
					drawer.drawRect(Recti(rect.x + 1, rect.y + 1, 12, 5), justLost ? Color::WHITE : !left ? Color(0.25f, 0.2f, 0.25f) : isAngry() ? Color(1.0f, 0.35f, 0.2f) : Color(0.95f, 0.75f, 0.2f));
					if (left)
						drawer.drawRect(Recti(rect.x + 1, rect.y + 1, 12, 2), Color(1.0f, 1.0f, 1.0f, 0.35f));
				}
			}
			if (gBossSpeech.mFrames > 0 && !isSilent())
			{
				const Vec2i place = toScreen(gBoss.mPosition.x, gBoss.mPosition.y);
				drawSpeech(drawer, width, height, gBossSpeech.mText, gBossSpeech.mAge, gBossSpeech.mFrames, Vec2i(place.x, place.y + pictureTop - 40));
			}
		}
	}
}

#endif
