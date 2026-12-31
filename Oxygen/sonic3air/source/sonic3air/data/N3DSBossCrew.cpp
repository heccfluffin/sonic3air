/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Two of the Act Machine's bosses that work without Robotnik (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBossCrew.h"
#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "sonic3air/menu/N3DSSpyProps.h"

#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace bosscrew
	{
		namespace
		{
			using namespace pranktools;
			using bossmachines::Body;
			using bossmachines::Kind;
			using bossmachines::Touch;
			using romsprites::ArtLoad;

			const uint16 QUEUE_BURIED = 0x1f00;			// Behind the ground
			const uint16 QUEUE_BACK = 0x9e0f;
			const uint16 QUEUE_BODY = 0x9e12;
			const uint16 QUEUE_FRONT = 0x9e16;
			const float PI = 3.14159265f;

			enum class Variant : uint8 { USUAL, LITTLE, BOUNCY, DISGUISED, DISCO };

			// ----- Their pictures -----

			const int GUARDIAN_FRAMES = 25, ICEDUS_FRAMES = 15;
			uint64 gGuardian[GUARDIAN_FRAMES] = {};
			uint64 gIcedus[ICEDUS_FRAMES] = {};
			uint64 gIcedusWhite = 0;
			uint64 gMoustache = 0;

			void store(uint64 key, const Bitmap& bitmap, const Vec2i& origin)
			{
				SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(key);
				ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
				sprite.accessBitmap() = bitmap;
				sprite.mOffset = Vec2i(-origin.x, -origin.y);
				++item.mChangeCounter;
			}

			// The guardian's body, and the eight parts of him that move, one after another: where they are in each of his ten poses. From the ROM's
			// table at 0x07716e
			struct Limb
			{
				int8 mX, mY;
				uint8 mFrame;
				uint8 mTurned;
			};
			const int NUM_POSES = 10, NUM_LIMBS = 8;
			Limb gLimbs[NUM_LIMBS][NUM_POSES] = {};

			// ----- The fight -----

			enum class Move : uint8
			{
				COMES,
				ROCK, RISES, WAITS, TURNS, CROUCHES, JUMPS, LANDS, KNOCKED,		// The guardian
				GATHERS, SWOOPS, RAINS, RESTS									// Big Icedus
			};

			struct Bit			// Dust and stones
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
				bool mHurts = false;
			};

			struct Snowball
			{
				enum class State : uint8 { LIES, SHAKES, FLIES, CIRCLES, WAITS, FALLS };
				State mState = State::LIES;
				Vec2f mPosition;
				Vec2f mFrom;
				Vec2f mSpeed;
				int mTicks = 0;
				bool mIsBehind = false;
			};
			const int NUM_BALLS = 8;

			struct Fight
			{
				Move mMove = Move::COMES;
				int mTicks = 0;
				int mAge = 0;
				int mCount = 0;
				Vec2f mPosition;
				Vec2f mSpeed;
				bool mFacingRight = false;
				int mPose = 0;
				int mClang = 0;
				float mSide = 1.0f;
				float mTurn = 0.0f;
				float mArms = 0.0f;
				bool mIsBeaten = false;
				float mSunk = 0.0f;
				Snowball mBalls[NUM_BALLS];
			};

			Kind gKind = Kind::GUARDIAN;
			Variant gVariant = Variant::USUAL;
			int gRoll = 0;
			Fight gFight;
			std::vector<Bit> gBits;
			float gLeft = 0.0f, gRight = 0.0f;

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }
			Vec2f getCharacter()  { return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			float getGround(float x)  { return (float)madezone::getGround(roundToInt(clamp(x, gLeft, gRight))); }
			float getMiddle()  { return (gLeft + gRight) * 0.5f; }
			void shake()  { emu().writeMemory16(0xffffeecc, 0x0010); }

			Variant getVariant(Kind kind)
			{
				if (kind == Kind::GUARDIAN)
					return (gRoll < 55) ? Variant::USUAL : (gRoll < 70) ? Variant::LITTLE : (gRoll < 85) ? Variant::BOUNCY : Variant::DISGUISED;
				return (gRoll < 60) ? Variant::USUAL : (gRoll < 80) ? Variant::LITTLE : Variant::DISCO;
			}

			float getSize()		{ return (gVariant == Variant::LITTLE) ? 0.6f : 1.0f; }
			float getStanding()	{ return 59.0f * getSize(); }		// From his middle down to the ground
			float getLying()	{ return 12.0f * getSize(); }

			void enter(Move move)
			{
				gFight.mMove = move;
				gFight.mTicks = 0;
			}

			void addBits(const Vec2f& position, int count, float strength, bool hurts = false)
			{
				for (int k = 0; k < count && gBits.size() < 40; ++k)
				{
					Bit bit;
					bit.mPosition = position + Vec2f((roll() - 0.5f) * 60.0f * getSize(), 0.0f);
					bit.mSpeed = Vec2f((bit.mPosition.x - position.x) * 0.05f * strength, -(0.8f + roll()) * strength);
					bit.mHurts = hurts;
					gBits.push_back(bit);
				}
			}

			bool isNear(const Vec2f& position, float width, float height)
			{
				const Vec2f character = getCharacter();
				return std::fabs(position.x - character.x) < width && std::fabs(position.y - character.y) < height;
			}

			void updateBits()
			{
				for (Bit& bit : gBits)
				{
					++bit.mAge;
					bit.mSpeed.y += 0.16f;
					bit.mPosition += bit.mSpeed;
					if (bit.mHurts && !gFight.mIsBeaten && isNear(bit.mPosition, 14.0f, 20.0f))
						madeboss::hurtBy(bit.mPosition.x);
				}
				gBits.erase(std::remove_if(gBits.begin(), gBits.end(), [](const Bit& bit)  { return bit.mPosition.y > getGround(bit.mPosition.x) + 8.0f || bit.mAge > 160; }), gBits.end());
			}

			// ----- The guardian -----

			Vec2f getHead()  { return gFight.mPosition + Vec2f(gFight.mFacingRight ? 12.0f : -12.0f, -26.0f) * getSize(); }

			void land(bool isWhole)
			{
				Fight& fight = gFight;
				fight.mPosition.y = getGround(fight.mPosition.x) - (isWhole ? getStanding() : getLying());
				fight.mSpeed.y = 0.0f;
				playSound(isWhole ? 0x61 : 0x5f);
				if (gVariant != Variant::LITTLE)
					shake();
				addBits(Vec2f(fight.mPosition.x, getGround(fight.mPosition.x) - 4.0f), 6, 1.6f);
			}

			void updateGuardian(const Body& body)
			{
				Fight& fight = gFight;
				const Vec2f character = getCharacter();
				const float ground = getGround(fight.mPosition.x);
				const float GRAVITY = 0.375f;
				const bool isQuick = (body.mIsAngry || gVariant == Variant::LITTLE);
				fight.mClang = std::max(fight.mClang - 1, 0);
				switch (fight.mMove)
				{
					case Move::COMES:
						enter(Move::ROCK);
						break;

					case Move::ROCK:
						// Just a rock. Really
						fight.mPosition.y = ground - getLying();
						if ((fight.mTicks > 20 && std::fabs(character.x - fight.mPosition.x) < 128.0f) || fight.mTicks > 100)
						{
							fight.mFacingRight = (character.x > fight.mPosition.x);
							playSound(0x52);
							enter(Move::RISES);
						}
						break;

					case Move::RISES:
					{
						const float lasts = isQuick ? 36.0f : 56.0f;
						const float t = saturate((float)fight.mTicks / lasts);
						fight.mPosition.y = ground - getLying() - (getStanding() - getLying()) * t * (2.0f - t);
						if (fight.mTicks % 7 == 0)
							addBits(Vec2f(fight.mPosition.x, ground - 4.0f), 1, 1.0f);
						if (t >= 1.0f)
							enter(Move::WAITS);
						break;
					}

					case Move::WAITS:
						fight.mPose = 0;
						fight.mPosition.y = ground - getStanding();
						if (fight.mTicks > 14 && fight.mFacingRight != (character.x > fight.mPosition.x))
						{
							enter(Move::TURNS);
							break;
						}
						if (fight.mTicks > ((gVariant == Variant::BOUNCY) ? 16 : isQuick ? 38 : 64))
							enter(Move::CROUCHES);
						break;

					case Move::TURNS:
						fight.mPose = 9;
						if (fight.mTicks == 9)
							fight.mFacingRight = !fight.mFacingRight;
						if (fight.mTicks > 18)
							enter(Move::WAITS);
						break;

					case Move::CROUCHES:
					{
						// As in Sandopolis: down, and up with his arm
						static const int8 DOWN[8] = { 1, 2, 3, 4, 4, 5, 6, 7 };
						const int step = std::min(fight.mTicks / 4, 7);
						fight.mPose = DOWN[step];
						if (fight.mTicks >= 30)
						{
							const float jump = (gVariant == Variant::BOUNCY) ? 9.2f : 7.0f;
							const float seconds = jump * 2.0f / GRAVITY;
							const float distance = character.x - fight.mPosition.x;
							const float fastest = (gVariant == Variant::BOUNCY) ? 3.2f : isQuick ? 2.4f : 1.75f;
							fight.mSpeed = Vec2f(clamp(distance / seconds, -fastest, fastest), -jump);
							if (gVariant == Variant::BOUNCY)
								playSound(0xb1);
							enter(Move::JUMPS);
						}
						break;
					}

					case Move::JUMPS:
						fight.mPose = 8;
						fight.mSpeed.y += GRAVITY;
						fight.mPosition += fight.mSpeed;
						fight.mPosition.x = clamp(fight.mPosition.x, gLeft + 24.0f, gRight - 24.0f);
						if (fight.mSpeed.y > 0.0f && fight.mPosition.y >= ground - getStanding())
						{
							land(true);
							if (body.mIsAngry)
							{
								// Now with stones
								for (int k = 0; k < 4; ++k)
								{
									Bit bit;
									const float way = (k < 2) ? -1.0f : 1.0f;
									bit.mPosition = Vec2f(fight.mPosition.x + way * 20.0f, ground - 10.0f);
									bit.mSpeed = Vec2f(way * ((k & 1) ? 2.5f : 1.3f), (k & 1) ? -3.3f : -4.2f);
									bit.mHurts = true;
									gBits.push_back(bit);
								}
							}
							enter(Move::LANDS);
						}
						break;

					case Move::LANDS:
					{
						static const int8 UP[9] = { 7, 6, 5, 4, 3, 3, 2, 1, 0 };
						const int step = fight.mTicks / 4;
						fight.mPose = UP[std::min(step, 8)];
						if (step >= 9)
							enter(Move::WAITS);
						break;
					}

					case Move::KNOCKED:
					default:
						// Somebody has hit him on the head: he's a rock again, and slides away
						if (fight.mPosition.y < ground - getLying() || fight.mSpeed.y < 0.0f)
						{
							fight.mSpeed.y += GRAVITY;
							fight.mPosition += fight.mSpeed;
							if (fight.mSpeed.y > 0.0f && fight.mPosition.y >= ground - getLying())
								land(false);
						}
						else
						{
							fight.mPosition.y = ground - getLying();
							fight.mPosition.x += fight.mSpeed.x;
							fight.mSpeed.x = (fight.mSpeed.x > 0.0f) ? std::max(fight.mSpeed.x - 0.0625f, 0.0f) : std::min(fight.mSpeed.x + 0.0625f, 0.0f);
							if (fight.mTicks % 6 == 0)
								addBits(Vec2f(fight.mPosition.x, ground - 3.0f), 1, 0.8f);
							if (fight.mSpeed.x == 0.0f)
								enter(Move::ROCK);
						}
						fight.mPosition.x = clamp(fight.mPosition.x, gLeft + 24.0f, gRight - 24.0f);
						break;
				}
			}

			// ----- Big Icedus -----

			float getRadius()	{ return 42.0f * getSize(); }
			float getHigh()		{ return getGround(getMiddle()) - 126.0f; }
			float getSideX(float side)	{ return getMiddle() + side * (gRight - gLeft) * 0.30f; }

			Vec2f getCircle(int index, bool& outIsBehind)
			{
				const float angle = gFight.mTurn + (float)index * 2.0f * PI / (float)NUM_BALLS;
				const float squash = 0.62f + 0.38f * std::sin((float)gFight.mAge * 0.011f);
				outIsBehind = (std::sin(angle) < 0.0f);
				return gFight.mPosition + Vec2f(std::cos(angle), std::sin(angle) * squash) * getRadius();
			}

			float getPlaceOfBall(int index)	{ return gLeft + (gRight - gLeft) * ((float)index + 0.5f) / (float)NUM_BALLS; }

			void updateSnowballs()
			{
				Fight& fight = gFight;
				for (int k = 0; k < NUM_BALLS; ++k)
				{
					Snowball& ball = fight.mBalls[k];
					++ball.mTicks;
					switch (ball.mState)
					{
						case Snowball::State::SHAKES:
							ball.mPosition.y -= 0.25f;
							ball.mPosition.x += (fight.mAge & 1) ? 1.0f : -1.0f;
							if (ball.mTicks >= 56)
							{
								ball.mState = Snowball::State::FLIES;
								ball.mTicks = 0;
								ball.mFrom = ball.mPosition;
							}
							break;

						case Snowball::State::FLIES:
						{
							const float t = saturate((float)ball.mTicks / 34.0f);
							const Vec2f goal = getCircle(k, ball.mIsBehind);
							ball.mPosition = ball.mFrom + (goal - ball.mFrom) * (t * t * (3.0f - 2.0f * t));
							if (t >= 1.0f)
								ball.mState = Snowball::State::CIRCLES;
							break;
						}

						case Snowball::State::CIRCLES:
							ball.mPosition = getCircle(k, ball.mIsBehind);
							break;

						case Snowball::State::WAITS:
							// Up to where it falls from
							ball.mPosition += (ball.mFrom - ball.mPosition) * 0.12f;
							if (ball.mTicks >= 0)
							{
								ball.mState = Snowball::State::FALLS;
								ball.mSpeed = Vec2f(0.0f, 0.6f);
							}
							break;

						case Snowball::State::FALLS:
						{
							ball.mSpeed.y = std::min(ball.mSpeed.y + 0.17f, 5.0f);
							ball.mPosition += ball.mSpeed;
							const float ground = getGround(ball.mPosition.x) - 8.0f;
							if (ball.mPosition.y >= ground)
							{
								ball.mPosition.y = ground;
								playSound(0x5f);
								addBits(ball.mPosition, 2, 1.0f);
								if (gVariant == Variant::DISCO && ball.mSpeed.y > 2.5f)
								{
									ball.mSpeed.y *= -0.62f;		// It's got the beat
									break;
								}
								ball.mState = Snowball::State::LIES;
							}
							break;
						}

						default:
							break;
					}
					const bool isDanger = (ball.mState == Snowball::State::CIRCLES || (ball.mState == Snowball::State::FALLS && ball.mSpeed.y > 0.0f));
					if (isDanger && !fight.mIsBeaten && isNear(ball.mPosition, 15.0f, 21.0f))
						madeboss::hurtBy(ball.mPosition.x);
				}
			}

			void updateIcedus(const Body& body)
			{
				Fight& fight = gFight;
				const bool isQuick = (body.mIsAngry || gVariant != Variant::USUAL);
				fight.mTurn += (isQuick ? 0.115f : 0.098f) * ((gVariant == Variant::DISCO && (fight.mAge / 150) % 2 == 1) ? -1.0f : 1.0f);
				const float bob = std::sin((float)fight.mAge * 0.07f) * 3.0f;
				switch (fight.mMove)
				{
					case Move::COMES:
						enter(Move::GATHERS);
						break;

					case Move::GATHERS:
						fight.mArms = std::min(fight.mArms + 0.05f, 1.0f);
						fight.mPosition.x += (getSideX(fight.mSide) - fight.mPosition.x) * 0.05f;
						fight.mPosition.y += (getHigh() + bob - fight.mPosition.y) * 0.07f;
						if (fight.mTicks == 30)
						{
							playSound(0x74);
							for (Snowball& ball : fight.mBalls)
							{
								ball.mState = Snowball::State::SHAKES;
								ball.mTicks = 0;
							}
						}
						if (fight.mTicks > 138)
						{
							fight.mCount = body.mIsAngry ? 3 : 2;
							fight.mSpeed.x = getSideX(fight.mSide);		// Where it begins
							playSound(0xbf);
							enter(Move::SWOOPS);
						}
						break;

					case Move::SWOOPS:
					{
						const float lasts = isQuick ? 80.0f : 96.0f;
						const float t = saturate((float)fight.mTicks / lasts);
						fight.mPosition.x = fight.mSpeed.x + (getSideX(-fight.mSide) - fight.mSpeed.x) * t;
						fight.mPosition.y = getHigh() + 4.0f * t * (1.0f - t) * 92.0f;
						if (t >= 1.0f && fight.mTicks > (int)lasts + 16)
						{
							fight.mSide = -fight.mSide;
							fight.mSpeed.x = fight.mPosition.x;
							if (--fight.mCount > 0)
							{
								playSound(0xbf);
								enter(Move::SWOOPS);
							}
							else
							{
								// Off they go: up, and then down in a row
								playSound(0x67);
								const bool fromLeft = (getCharacter().x > getMiddle());
								for (int k = 0; k < NUM_BALLS; ++k)
								{
									Snowball& ball = fight.mBalls[k];
									ball.mState = Snowball::State::WAITS;
									ball.mTicks = -44 - (fromLeft ? k : (NUM_BALLS - 1 - k)) * (isQuick ? 11 : 15);
									ball.mFrom = Vec2f(getPlaceOfBall(k), getHigh() - 34.0f);
								}
								enter(Move::RAINS);
							}
						}
						break;
					}

					case Move::RAINS:
						fight.mPosition.y += (getHigh() + bob - fight.mPosition.y) * 0.07f;
						if (fight.mTicks > 100)
							enter(Move::RESTS);
						break;

					default:
						// Out of snow: that's the time
						fight.mArms = std::max(fight.mArms - 0.05f, 0.0f);
						fight.mPosition.x += (getSideX(fight.mSide * 0.5f) - fight.mPosition.x) * 0.03f;
						fight.mPosition.y += (getGround(fight.mPosition.x) - 62.0f + bob - fight.mPosition.y) * 0.05f;
						if (fight.mTicks > (body.mIsAngry ? 130 : 170))
						{
							bool areDown = true;
							for (const Snowball& ball : fight.mBalls)
								areDown = areDown && (ball.mState == Snowball::State::LIES);
							if (areDown)
								enter(Move::GATHERS);
						}
						break;
				}
				updateSnowballs();
			}

			void put(uint64 key, const Vec2f& position, uint16 queue, bool flip, const Color& color, const Vec2f& scale, float angle = 0.0f)
			{
				const Vec2i place(roundToInt(position.x) - (int)emu().readMemory16(0xffffee80), roundToInt(position.y) - (int)(int16)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, place, 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}
		}

		void setVariant(int roll)
		{
			gRoll = roll;
		}

		const char* getName(Kind kind)
		{
			switch (getVariant(kind))
			{
				case Variant::LITTLE:		return (kind == Kind::GUARDIAN) ? "THE GUARDIAN'S LITTLE BROTHER" : "NOT SO BIG ICEDUS";
				case Variant::BOUNCY:		return "THE GUARDIAN ON SPRINGS";
				case Variant::DISGUISED:	return "THE GUARDIAN IN DISGUISE";
				case Variant::DISCO:		return "DISCO ICEDUS";
				default:					return (kind == Kind::GUARDIAN) ? "THE GUARDIAN" : "BIG ICEDUS";
			}
		}

		void prepare(Kind kind)
		{
			gKind = kind;
			gVariant = getVariant(kind);
			uint64* keys = (kind == Kind::GUARDIAN) ? gGuardian : gIcedus;
			if (keys[0] == 0 || !SpriteCollection::instance().hasSprite(keys[0]))
			{
				romsprites::RomSprite sprite;
				if (kind == Kind::GUARDIAN)
				{
					sprite.mLoads[0] = { ArtLoad::Type::KOSINSKI_MODULED, 0x16cb5c, 0x76a0 };
					sprite.mPaletteLine1 = 0x077432;
					sprite.mParts[0].mMapping = 0x0774a6;
					sprite.mParts[0].mAttributes = 0xa3b5;
				}
				else
				{
					sprite.mLoads[0] = { ArtLoad::Type::PATTERN_LOADING_CUE, 0x5f, 0 };
					sprite.mPaletteLine1 = 0x0719da;
					sprite.mParts[0].mMapping = 0x363344;
					sprite.mParts[0].mAttributes = 0xa4a9;
				}
				const int count = (kind == Kind::GUARDIAN) ? GUARDIAN_FRAMES : ICEDUS_FRAMES;
				uint8 frames[GUARDIAN_FRAMES];
				for (int k = 0; k < count; ++k)
				{
					frames[k] = (uint8)k;
					keys[k] = rmx::getMurmur2_64(String(0, "n3ds_boss_crew_%d_%d", (int)kind, k));
				}
				gIcedusWhite = rmx::getMurmur2_64(String("n3ds_boss_crew_white"));
				romsprites::drawFrames(sprite, frames, count, [&](int index, Bitmap& bitmap, const Vec2i& origin)
				{
					store(keys[index], bitmap, origin);
					if (kind == Kind::ICEDUS && index == 0)
					{
						Bitmap white = bitmap;
						for (int k = 0; k < white.getPixelCount(); ++k)
						{
							if ((white.getData()[k] & 0xff000000) != 0)
								white.getData()[k] = 0xffffffff;
						}
						store(gIcedusWhite, white, origin);
					}
				});
			}
			if (kind == Kind::GUARDIAN)
			{
				const uint8* rom = emu().getRom();
				for (int k = 0; k < NUM_LIMBS; ++k)
				{
					const uint32 address = 0x07716e + ((rom[0x07716e + k * 2] << 8) | rom[0x07716f + k * 2]);
					for (int pose = 0; pose < NUM_POSES; ++pose)
					{
						const uint8* data = &rom[address + pose * 4];
						gLimbs[k][pose] = { (int8)data[0], (int8)data[1], data[2], data[3] };
					}
				}
				if (gVariant == Variant::DISGUISED)
				{
					namespace props = spygame::props;
					gMoustache = rmx::getMurmur2_64(String("n3ds_boss_crew_moustache"));
					const Vec2i size = props::getSize(props::MOUSTACHE);
					const Vec2i origin = props::getOrigin(props::MOUSTACHE);
					Bitmap bitmap;
					bitmap.create(size.x, size.y, 0);
					props::paint(bitmap, origin.x, origin.y, props::MOUSTACHE);
					store(gMoustache, bitmap, Vec2i(size.x / 2, size.y / 2));
				}
			}
		}

		void begin(Kind kind, float left, float right)
		{
			clear();
			gKind = kind;
			gVariant = getVariant(kind);
			gLeft = left;
			gRight = right;
			for (int k = 0; k < NUM_BALLS; ++k)
			{
				Snowball& ball = gFight.mBalls[k];
				ball.mPosition = Vec2f(getPlaceOfBall(k), getGround(getPlaceOfBall(k)) - 8.0f);
			}
			gFight.mPosition = (kind == Kind::GUARDIAN) ? Vec2f(getMiddle() + 70.0f, getGround(getMiddle()) - 260.0f) : Vec2f(getSideX(1.0f), getGround(getMiddle()) - 280.0f);
		}

		void clear()
		{
			gFight = Fight();
			gBits.clear();
		}

		void updateEntrance(Body& body)
		{
			Fight& fight = gFight;
			++fight.mAge;
			if (gKind == Kind::GUARDIAN)
			{
				// A rock falls down. That's all
				const float bottom = getGround(fight.mPosition.x) - getLying();
				if (fight.mAge > 40 && fight.mPosition.y < bottom)
				{
					fight.mSpeed.y += 0.375f;
					fight.mPosition.y += fight.mSpeed.y;
					if (fight.mPosition.y >= bottom)
						land(false);
				}
			}
			else
			{
				fight.mPosition.y = std::min(fight.mPosition.y + 1.25f, getHigh());
			}
			updateBits();
			body.mFacingRight = false;
			body.mPosition = fight.mPosition;
		}

		void update(Body& body)
		{
			++gFight.mAge;
			++gFight.mTicks;
			if (gKind == Kind::GUARDIAN)
				updateGuardian(body);
			else
				updateIcedus(body);
			updateBits();
			body.mPosition = gFight.mPosition;
			body.mFacingRight = gFight.mFacingRight;
		}

		void updateRest()
		{
			Fight& fight = gFight;
			++fight.mAge;
			++fight.mTicks;
			if (gKind == Kind::GUARDIAN)
			{
				// The ground takes him back
				fight.mSunk += 0.4f;
				if (fight.mTicks % 5 == 0)
					addBits(Vec2f(fight.mPosition.x, getGround(fight.mPosition.x) - 3.0f), 1, 1.0f);
			}
			else if (fight.mTicks == 60)
			{
				addBits(fight.mPosition, 10, 2.5f);
			}
			for (Snowball& ball : fight.mBalls)
				ball.mPosition.y += (getGround(ball.mPosition.x) + 10.0f - ball.mPosition.y) * 0.05f;
			updateBits();
		}

		Touch getTouch(const Body& body)
		{
			Fight& fight = gFight;
			if (fight.mIsBeaten || fight.mMove == Move::COMES)
				return Touch::NONE;
			const float size = getSize();
			if (gKind == Kind::ICEDUS)
				return isNear(fight.mPosition, 34.0f * size, 38.0f * size) ? Touch::WEAK : Touch::NONE;
			if (fight.mMove == Move::ROCK || fight.mMove == Move::KNOCKED || (fight.mMove == Move::RISES && fight.mTicks < 24))
				return Touch::NONE;
			// Only his head feels anything. Everything below it is made of stone
			const Vec2f character = getCharacter();
			if (isNear(getHead(), 26.0f * size + 4.0f, 22.0f * size + 6.0f) && character.y < fight.mPosition.y - 6.0f * size)
				return Touch::WEAK;
			if (std::fabs(character.x - fight.mPosition.x) < 28.0f * size && character.y > fight.mPosition.y - 30.0f * size && character.y < fight.mPosition.y + 56.0f * size)
			{
				if (fight.mMove == Move::JUMPS && fight.mSpeed.y > 0.0f)
					return Touch::DANGER;
				if (madeboss::isCharacterAttacking())
				{
					if (fight.mClang == 0)
					{
						playSound(0x42);
						fight.mClang = 16;
						madeboss::bounceCharacter(fight.mPosition);
					}
					return Touch::NONE;
				}
				// He's in the way
				const float way = (character.x < fight.mPosition.x) ? -1.0f : 1.0f;
				emu().writeMemory16(0xffffb010, (uint16)roundToInt(clamp(fight.mPosition.x + way * 28.0f * size, gLeft, gRight)));
			}
			(void)body;
			return Touch::NONE;
		}

		void onHit()
		{
			Fight& fight = gFight;
			if (gKind != Kind::GUARDIAN)
				return;
			playSound(0x59);
			const float way = (getCharacter().x < fight.mPosition.x) ? 1.0f : -1.0f;
			fight.mPosition.y += (getStanding() - getLying()) * 0.35f;
			fight.mSpeed = Vec2f(way * 2.75f, -2.0f);
			addBits(getHead(), 5, 2.0f);
			fight.mPose = 0;
			enter(Move::KNOCKED);
		}

		void onBeaten()
		{
			gFight.mIsBeaten = true;
			gFight.mTicks = 0;
			if (gKind == Kind::GUARDIAN)
				gFight.mPosition.y = getGround(gFight.mPosition.x) - getStanding();
		}

		void draw(bool isWhite)
		{
			const Fight& fight = gFight;
			const float size = getSize();
			const Vec2f scale(size, size);
			Color color = Color::WHITE;
			if (gVariant == Variant::DISCO)
			{
				const float t = (float)fight.mAge * 0.09f;
				color = Color(0.72f + 0.38f * std::sin(t), 0.72f + 0.38f * std::sin(t + 2.1f), 0.72f + 0.38f * std::sin(t + 4.2f));
			}
			if (gKind == Kind::GUARDIAN)
			{
				const bool flip = fight.mFacingRight;
				const Vec2f middle = fight.mPosition + Vec2f((fight.mIsBeaten && (fight.mAge & 1)) ? 1.0f : 0.0f, fight.mSunk);
				const bool isRock = (fight.mMove == Move::COMES || fight.mMove == Move::ROCK || fight.mMove == Move::KNOCKED) && !fight.mIsBeaten;
				const uint16 queue = (fight.mMove == Move::RISES || fight.mIsBeaten) ? QUEUE_BURIED : QUEUE_BODY;
				if (!isRock)
				{
					static const uint8 ORDER[8] = { 0, 6, 5, 4, 3, 2, 7, 1 };		// The last one is his arm, in front of him
					for (int k = 0; k < NUM_LIMBS; ++k)
					{
						const Limb& limb = gLimbs[ORDER[k]][fight.mPose];
						put(gGuardian[limb.mFrame % GUARDIAN_FRAMES], middle + Vec2f(flip ? -(float)limb.mX : (float)limb.mX, (float)limb.mY) * size, (uint16)(queue - 7 + k + ((k == 7) ? 2 : 0)), flip != (limb.mTurned != 0), color, scale);
					}
				}
				const bool showsHead = (fight.mMove != Move::RISES && !isRock);
				put(gGuardian[showsHead ? 1 : 0], middle, (uint16)(queue + 1), flip, color, scale);
				if (gVariant == Variant::DISGUISED && showsHead)
					put(gMoustache, middle + Vec2f(flip ? 17.0f : -17.0f, -23.0f), (uint16)(queue + 4), flip, Color::WHITE, Vec2f(1.0f, 1.0f));
				for (const Bit& bit : gBits)
					put(gGuardian[23], bit.mPosition, QUEUE_FRONT, false, Color::WHITE, bit.mHurts ? Vec2f(1.0f, 1.0f) : Vec2f(0.4f, 0.4f), (float)bit.mAge * 0.15f);
				return;
			}

			const bool isGone = (fight.mIsBeaten && fight.mTicks > 60);
			if (!isGone)
			{
				// His arms, as in Ice Cap
				static const int8 ARMS[3][3] = { { -14, -11, 10 }, { 14, -11, 2 }, { 0, 16, 4 } };
				for (int k = 0; k < 3; ++k)
				{
					const float reach = 0.4f + fight.mArms * 0.9f;
					const float dx = (float)ARMS[k][0] * (0.7f + reach), dy = (float)ARMS[k][1] * (0.6f + reach);
					put(gIcedus[ARMS[k][2]], fight.mPosition + Vec2f(dx, dy) * size, QUEUE_BACK, false, color, scale);
				}
				put(isWhite ? gIcedusWhite : gIcedus[0], fight.mPosition, QUEUE_BODY, false, color, scale);
			}
			else
			{
				static const int8 PIECES[4][2] = { { -12, -12 }, { 12, -12 }, { -12, 12 }, { 12, 12 } };
				const float t = (float)(fight.mTicks - 60);
				for (int k = 0; k < 4; ++k)
				{
					const Vec2f place((float)PIECES[k][0] * (1.0f + t * 0.12f), (float)PIECES[k][1] - t * 2.4f + t * t * 0.09f);
					put(gIcedus[11 + k], fight.mPosition + place * size, QUEUE_FRONT, false, color, scale, t * 0.05f * ((k & 1) ? 1.0f : -1.0f));
				}
			}
			for (const Snowball& ball : fight.mBalls)
			{
				const int frame = (ball.mState == Snowball::State::CIRCLES || ball.mState == Snowball::State::FALLS) ? (5 + (fight.mAge / 4) % 4) : 5;
				put(gIcedus[frame], ball.mPosition, ball.mIsBehind ? (uint16)(QUEUE_BACK - 1) : QUEUE_FRONT, false, color, Vec2f(1.0f, 1.0f) * ((gVariant == Variant::LITTLE) ? 0.8f : 1.0f));
			}
			for (const Bit& bit : gBits)
				put(gIcedus[8], bit.mPosition, QUEUE_FRONT, false, Color::WHITE, Vec2f(0.4f, 0.4f), 0.0f);
		}
	}
}

#endif
