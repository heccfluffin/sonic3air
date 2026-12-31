/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: One of the Act Machine's bosses, Wawario's circus (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSCircusBoss.h"
#include "sonic3air/data/N3DSCircusArt.h"
#include "sonic3air/data/N3DSMadeBoss.h"
#include "sonic3air/data/N3DSMadeZone.h"
#include "sonic3air/data/N3DSPrankTools.h"
#include "sonic3air/data/N3DSRobotnikRaid.h"
#include "sonic3air/data/N3DSWawario.h"
#include "sonic3air/audio/AudioOut.h"
#include "sonic3air/menu/N3DSSpyProps.h"

#include "oxygen/application/video/VideoOut.h"
#include "oxygen/platform/3ds/N3DSMusicLock.h"
#include "oxygen/rendering/parts/RenderParts.h"
#include "oxygen/rendering/sprite/ComponentSprite.h"
#include "oxygen/resources/SpriteCollection.h"
#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace circusboss
	{
		namespace
		{
			using namespace pranktools;
			using bossmachines::Body;
			using bossmachines::Touch;
			namespace props = spygame::props;

			const uint16 QUEUE_WALL = 0x9e08;
			const uint16 QUEUE_BACK = 0x9e0f;
			const uint16 QUEUE_HIM = 0x9e12;
			const uint16 QUEUE_FRONT = 0x9e14;

			const float WHEELS = 13.0f;				// From the ground to the middle of the wheels
			const float APART = 26.0f;				// From there to the middle of the bike
			const float PI = 3.14159265f;
			const float HOOP_HIGH = 104.0f;			// The middle of the ring
			const float LOOP = 17.0f;

			enum class Move : uint8 { COMES, STALLS, REVS, RIDES, FLIES, LASSO, THROWS, CAUGHT, PULLS, BURNS, CLIMBS };
			enum class Act : uint8 { RIDE, HOOP, LASSO, WALL };

			struct Fire				// A garlic bulb on its way down, and what's left of it on the ground
			{
				Vec2f mPosition;
				Vec2f mSpeed;
				int mAge = 0;
				int mBurns = 0;
				bool mIsBead = false;
			};

			struct Show
			{
				Move mMove = Move::COMES;
				Act mNext = Act::RIDE;
				int mTicks = 0;
				int mAge = 0;
				int mRound = 0;
				int mRest = 0;			// How long the engine is off
				int mAgain = 0;			// So many times the same once more
				float mSide = 1.0f;		// Where he is
				float mWay = 0.0f;		// Along the walls and the ceiling
				float mSpeed = 0.0f;
				float mArena = 0.0f;
				float mHoop = 0.0f;		// How far it's down
				float mRamp = 0.0f;
				float mWheel = 0.0f;
				float mAngle = 0.0f;	// Clockwise
				float mShakes = 0.0f;
				Vec2f mBike;			// The middle of its wheels
				bool mFacesRight = false;
				bool mDizzy = false;
				bool mIsHolding = false;
				bool mIsBeaten = false;
				Vec2f mLoop;
				Vec2f mLoopSpeed;
				float mTurn = 0.0f;
				Vec2f mHim;				// Without his bike, in the end
				Vec2f mHimSpeed;
				int mFlash = 0;
			};

			Show gShow;
			std::vector<Fire> gFires;
			float gLeft = 0.0f, gRight = 0.0f;
			uint64 gKeys[(int)Piece::_NUM] = {};

			EmulatorInterface& emu()  { return EmulatorInterface::instance(); }
			Vec2f getCharacter()  { return Vec2f((float)emu().readMemory16(0xffffb010), (float)emu().readMemory16(0xffffb014)); }
			bool isAlive()  { return emu().readMemory8(0xffffb005) == 0x02; }
			float getGround(float x)  { return (float)madezone::getGround(roundToInt(clamp(x, gLeft, gRight))); }
			float getMiddle()  { return (gLeft + gRight) * 0.5f; }
			float getTop()  { return (float)(int16)emu().readMemory16(0xffffee84); }
			float getHome(float side)  { return (side > 0.0f) ? (gRight - 72.0f) : (gLeft + 72.0f); }

			void enter(Move move)
			{
				gShow.mMove = move;
				gShow.mTicks = 0;
			}

			void stall(int frames, bool dizzy = false)
			{
				enter(Move::STALLS);
				gShow.mRest = frames;
				gShow.mDizzy = dizzy;
				gShow.mAngle = 0.0f;
			}

			// Whoever is in the lasso
			void hold(bool begins)
			{
				EmulatorInterface& memory = emu();
				gShow.mIsHolding = begins;
				memory.writeMemory8(0xffffb02e, begins ? 0x81 : 0);
				memory.writeMemory8(0xffffee0a, begins ? 1 : 0);			// The camera doesn't go around with them
				if (!begins)
					return;
				for (uint32 address = 0xffffb018; address <= 0xffffb01c; address += 2)
					memory.writeMemory16(address, 0);
				memory.writeMemory8(0xffffb020, 0x02);
				memory.writeMemory8(0xffffb02a, (memory.readMemory8(0xffffb02a) | 0x02) & ~0x08);
				memory.writeMemory8(0xffffb03d, 0);
			}

			void addFire(const Vec2f& position, const Vec2f& speed, bool isBead)
			{
				if (gFires.size() >= 24)
					return;
				Fire fire;
				fire.mPosition = position;
				fire.mSpeed = speed;
				fire.mIsBead = isBead;
				gFires.push_back(fire);
			}

			void updateFires()
			{
				const Vec2f character = getCharacter();
				for (Fire& fire : gFires)
				{
					++fire.mAge;
					if (fire.mBurns > 0)
					{
						--fire.mBurns;
					}
					else
					{
						fire.mSpeed.y = std::min(fire.mSpeed.y + 0.14f, 5.0f);
						fire.mPosition += fire.mSpeed;
						const float ground = getGround(fire.mPosition.x) - 9.0f;
						if (fire.mPosition.y >= ground)
						{
							fire.mPosition.y = ground;
							fire.mBurns = fire.mIsBead ? 14 : 70;
							if (!fire.mIsBead)
								playSound(0x5f);
						}
					}
					const float reach = fire.mIsBead ? 11.0f : 15.0f;
					const bool isOut = (fire.mBurns > 0 && fire.mBurns < 12);
					const bool isFireproof = (emu().readMemory8(0xffffb02b) & 0x10) != 0;
					if (!isOut && !isFireproof && !gShow.mIsHolding && !gShow.mIsBeaten && std::fabs(character.x - fire.mPosition.x) < reach && std::fabs(character.y - fire.mPosition.y) < reach + 7.0f)
						madeboss::hurtBy(fire.mPosition.x);
				}
				gFires.erase(std::remove_if(gFires.begin(), gFires.end(), [](const Fire& fire)  { return fire.mBurns == 1 || fire.mAge > 400; }), gFires.end());
			}

			// ----- Where the parts of it are -----

			Vec2f getPlace(float x, float y)		// Away from the middle of the wheels, as if it was looking to the left
			{
				const float dx = gShow.mFacesRight ? -x : x;
				const float c = std::cos(gShow.mAngle), s = std::sin(gShow.mAngle);
				return gShow.mBike + Vec2f(dx * c - y * s, dx * s + y * c);
			}
			Vec2f getHand(bool isForward)  { return isForward ? getPlace(16.0f, -60.0f) : getPlace(48.0f, -92.0f); }

			void stand(float x)
			{
				gShow.mBike = Vec2f(x, getGround(x) - WHEELS);
			}

			void roll(float speed)
			{
				gShow.mWheel += speed / 12.5f;
			}

			// ----- The show -----

			void startNext(const Body& body)
			{
				Show& show = gShow;
				static const Act CALM[6] = { Act::RIDE, Act::LASSO, Act::HOOP, Act::RIDE, Act::WALL, Act::LASSO };
				static const Act ANGRY[6] = { Act::HOOP, Act::LASSO, Act::WALL, Act::RIDE, Act::LASSO, Act::HOOP };
				show.mNext = (body.mIsAngry ? ANGRY : CALM)[show.mRound % 6];
				++show.mRound;
				show.mAgain = (body.mIsAngry && (show.mNext == Act::RIDE || show.mNext == Act::HOOP)) ? 1 : 0;
				show.mFacesRight = (show.mSide < 0.0f);
				if (show.mNext == Act::LASSO)
				{
					enter(Move::LASSO);
					playSound(0x43);
					madeboss::comment("YEE-HAW! I MEAN... WA-HAW!", 80);
					return;
				}
				static const char* const LINES[3] = { "BEEP BEEP! NO BRAKES!", "DRUMROLL, PLEASE! BRRRRRR!", "LOOK, MAMA! NO GRAVITY!" };
				madeboss::comment(LINES[(show.mNext == Act::WALL) ? 2 : (int)show.mNext], 80);
				enter(Move::REVS);
			}

			void arrive(const Body& body)
			{
				Show& show = gShow;
				show.mSide = -show.mSide;
				show.mAngle = 0.0f;
				stand(getHome(show.mSide));
				playSound(0x36);
				if (show.mAgain > 0)
				{
					--show.mAgain;
					show.mFacesRight = (show.mSide < 0.0f);
					enter(Move::REVS);
					show.mTicks = 14;
					return;
				}
				stall(body.mIsAngry ? 62 : 84);
			}

			void updateLasso(const Body& body)
			{
				Show& show = gShow;
				const Vec2f character = getCharacter();
				const float way = show.mFacesRight ? 1.0f : -1.0f;
				switch (show.mMove)
				{
					case Move::LASSO:
					{
						// Around and around, above his head
						show.mTurn += body.mIsAngry ? 0.30f : 0.24f;
						const Vec2f hand = getHand(false);
						show.mLoop = hand + Vec2f(std::cos(show.mTurn) * 34.0f, std::sin(show.mTurn) * 9.0f - 12.0f);
						if (show.mTicks % 20 == 10)
							playSound(0x4e);
						if (show.mTicks > (body.mIsAngry ? 52 : 72))
						{
							const Vec2f from = getHand(true);
							Vec2f goal = character - from;
							goal.y = clamp(goal.y, -60.0f, 60.0f);
							const float length = std::max(std::sqrt(goal.x * goal.x + goal.y * goal.y), 1.0f);
							if (goal.x * way < 20.0f)
								goal = Vec2f(way, 0.25f);
							else
								goal = goal * (1.0f / length);
							show.mLoop = from;
							show.mLoopSpeed = goal * (body.mIsAngry ? 7.6f : 6.4f);
							playSound(0x43);
							enter(Move::THROWS);
						}
						break;
					}

					case Move::THROWS:
						show.mLoop += show.mLoopSpeed;
						show.mLoopSpeed.y += 0.035f;
						if (isAlive() && isFree() && !isUntouchable() && std::fabs(character.x - show.mLoop.x) < LOOP && std::fabs(character.y - show.mLoop.y) < LOOP + 4.0f)
						{
							if ((emu().readMemory8(0xffffb02b) & 0x02) == 0 && emu().readMemory8(0xfffffe19) == 0)
							{
								hold(true);
								playSound(0x4a);
								madeboss::comment("GOTCHA, LITTLE PONY!", 80);
								const Vec2f hand = getHand(false);
								show.mTurn = std::atan2(show.mLoop.y - hand.y, show.mLoop.x - hand.x);
								show.mSpeed = std::max(std::sqrt((show.mLoop.x - hand.x) * (show.mLoop.x - hand.x) + (show.mLoop.y - hand.y) * (show.mLoop.y - hand.y)), 40.0f);
								enter(Move::CAUGHT);
								break;
							}
						}
						if (show.mLoop.y > getGround(show.mLoop.x) - 7.0f || show.mTicks > 62 || show.mLoop.x < gLeft - 10.0f || show.mLoop.x > gRight + 10.0f)
						{
							show.mLoop.y = std::min(show.mLoop.y, getGround(show.mLoop.x) - 6.0f);
							playSound(0x5f);
							madeboss::comment("WA? WHO TIED MY ROPE TO THE FLOOR?", 90);
							enter(Move::PULLS);
						}
						break;

					case Move::CAUGHT:
					{
						// Around his head, faster and faster, and off they go
						const Vec2f hand = getHand(false);
						const float length = std::max(show.mSpeed - (float)show.mTicks * 3.0f, 58.0f);
						show.mTurn += way * std::min(0.05f + (float)show.mTicks * 0.0045f, 0.31f);
						show.mLoop = hand + Vec2f(std::cos(show.mTurn) * length, std::sin(show.mTurn) * length * 0.55f);
						show.mLoop.y = std::min(show.mLoop.y, getGround(show.mLoop.x) - 22.0f);
						show.mLoop.x = clamp(show.mLoop.x, gLeft + 4.0f, gRight - 4.0f);
						if (emu().readMemory8(0xffffb005) != 0x02)
						{
							hold(false);
							stall(60);
							break;
						}
						emu().writeMemory16(0xffffb010, (uint16)roundToInt(show.mLoop.x));
						emu().writeMemory16(0xffffb014, (uint16)roundToInt(show.mLoop.y));
						if (show.mTicks % 14 == 7)
							playSound(0x4e);
						if (show.mTicks > 78 && std::cos(show.mTurn) * way < -0.2f && std::sin(show.mTurn) < 0.3f)
						{
							hold(false);
							madeboss::hurtBy(show.mLoop.x - way * 10.0f);
							push(way * 5.5f, -4.5f, true);
							playSound(0x43);
							madeboss::comment("AND STAY OUT OF MY TENT!", 80);
							stall(body.mIsAngry ? 50 : 70);
						}
						break;
					}

					case Move::PULLS:
						// It's stuck. He pulls and pulls...
						show.mShakes = 1.5f;
						if (show.mTicks % 16 == 0)
							playSound(0x4a);
						if (show.mTicks > 46)
						{
							playSound(0x42);
							enter(Move::BURNS);
						}
						break;

					default:
					{
						// ... until it comes back, right at him
						const Vec2f goal = getPlace(34.0f, -34.0f);
						const Vec2f distance = goal - show.mLoop;
						const float length = std::sqrt(distance.x * distance.x + distance.y * distance.y);
						if (length > 13.0f)
						{
							show.mLoop += distance * (12.0f / length);
							break;
						}
						playSound(0x48);
						madeboss::comment("HOT! HOT! HOT! MY GOOD PANTS!", 100);
						for (int k = 0; k < 6; ++k)
							addFire(goal + Vec2f(0.0f, -10.0f), Vec2f((pranktools::roll() - 0.5f) * 4.0f, -2.0f - pranktools::roll() * 2.0f), true);
						stall(body.mIsAngry ? 96 : 124, true);
						break;
					}
				}
			}

			void updateWall(const Body& body)
			{
				Show& show = gShow;
				// One way: up the wall, along the ceiling, and down again on the other side. The wheels are always on something
				const float side = show.mSide;
				const float ground = getGround(getHome(side)) - WHEELS;
				const float ceiling = std::max(getTop() + 42.0f, ground - 190.0f);
				const float wall = (side > 0.0f) ? (gRight - WHEELS - 2.0f) : (gLeft + WHEELS + 2.0f);
				const float other = (side > 0.0f) ? (gLeft + WHEELS + 2.0f) : (gRight - WHEELS - 2.0f);
				const float high = ground - ceiling, wide = std::fabs(other - wall);
				const float BEND = 34.0f;
				show.mSpeed = std::min(show.mSpeed + 0.12f, body.mIsAngry ? 6.2f : 5.0f);
				const float before = show.mWay;
				show.mWay += show.mSpeed;
				roll(show.mSpeed);
				float way = show.mWay;
				float turned = 0.0f;
				Vec2f place;
				const float start = std::fabs(wall - getHome(side)) + BEND;
				// Turned like a clock's hand or against it, whichever side he starts from
				if (way < start)
				{
					place = Vec2f(getHome(side) + side * std::min(way, start - BEND), ground);
					turned = saturate((way - start + BEND * 1.6f) / (BEND * 1.6f)) * 0.5f;
				}
				else if (way < start + high)
				{
					place = Vec2f(wall, ground - (way - start));
					turned = 0.5f + saturate((way - start - high + BEND) / BEND) * 0.25f;
				}
				else if (way < start + high + wide)
				{
					const float along = way - start - high;
					place = Vec2f(wall - side * along, ceiling);
					turned = 0.75f + saturate(along / BEND) * 0.25f + saturate((along - wide + BEND) / BEND) * 0.25f;
				}
				else
				{
					const float along = way - start - high - wide;
					place = Vec2f(other, std::min(ceiling + along, ground));
					turned = 1.25f + saturate(along / BEND) * 0.25f;
					if (ceiling + along >= ground)
					{
						arrive(body);
						playSound(0x5f);
						emu().writeMemory16(0xffffeecc, 0x0010);
						return;
					}
				}
				show.mFacesRight = (side > 0.0f);
				show.mAngle = -side * turned * PI;
				show.mBike = place;
				// From up there he throws his lunch
				const float along = way - start - high, last = before - start - high;
				const int count = body.mIsAngry ? 6 : 4;
				for (int k = 0; k < count; ++k)
				{
					const float where = wide * ((float)k + 0.7f) / ((float)count + 0.4f);
					if (last < where && along >= where)
					{
						if (k == 0)
							madeboss::comment("WHO ORDERED HOT GARLIC?", 90);
						addFire(place + Vec2f(0.0f, 40.0f), Vec2f(-side * 0.8f, 0.5f), false);
						playSound(0x51);
					}
				}
			}

			void updateRiding(const Body& body)
			{
				Show& show = gShow;
				const float way = -show.mSide;
				const float fastest = body.mIsAngry ? 6.4f : 5.2f;
				switch (show.mMove)
				{
					case Move::REVS:
					{
						// With a lot of noise, and up on one wheel
						const bool needsRamp = (show.mNext == Act::HOOP);
						const int last = needsRamp ? 64 : 46;
						roll(4.0f);
						show.mShakes = 1.0f;
						if (show.mTicks % 9 == 1)
							playSound(0xab);
						show.mAngle = (show.mFacesRight ? -1.0f : 1.0f) * saturate((float)(show.mTicks - last + 16) / 16.0f) * 0.30f;
						if (show.mTicks % 5 == 0)
							addFire(getPlace(40.0f, 2.0f), Vec2f(-way * (1.0f + pranktools::roll()), -0.8f), true);
						if (show.mTicks >= last)
						{
							playSound(0xb6);
							show.mSpeed = 1.5f;
							show.mWay = 0.0f;
							show.mAngle = 0.0f;
							if (show.mNext == Act::WALL)
								show.mFacesRight = (show.mSide > 0.0f);
							enter((show.mNext == Act::WALL) ? Move::CLIMBS : (show.mNext == Act::HOOP) ? Move::FLIES : Move::RIDES);
						}
						break;
					}

					case Move::RIDES:
					{
						show.mSpeed = std::min(show.mSpeed + 0.16f, fastest);
						roll(show.mSpeed);
						stand(show.mBike.x + way * show.mSpeed);
						show.mAngle = (show.mFacesRight ? -1.0f : 1.0f) * std::max(0.30f - (float)show.mTicks * 0.012f, 0.0f);
						const float goal = getHome(-show.mSide);
						if ((goal - show.mBike.x) * way <= 0.0f)
							arrive(body);
						break;
					}

					default:
					{
						// Over the ramp, and through the ring
						const float from = getHome(show.mSide), to = getHome(-show.mSide);
						const float seconds = body.mIsAngry ? 78.0f : 92.0f;
						const float t = (float)show.mTicks / seconds;
						const float x = from + (to - from) * t;
						const float up = std::sin(saturate((t - 0.10f) / 0.84f) * PI);
						const float before = show.mBike.y;
						show.mBike = Vec2f(x, getGround(x) - WHEELS - up * (HOOP_HIGH - 24.0f));
						roll(5.0f);
						const float slope = std::atan2(show.mBike.y - before, std::fabs(to - from) / seconds);
						show.mAngle += ((show.mFacesRight ? 1.0f : -1.0f) * slope * 0.7f - show.mAngle) * 0.25f;
						if (show.mTicks == (int)(seconds * 0.5f))
						{
							playSound(0x43);
							// The ring loses some of its fire
							const int count = body.mIsAngry ? 5 : 3;
							for (int k = 0; k < count; ++k)
								addFire(Vec2f(getMiddle(), getGround(getMiddle()) - HOOP_HIGH + 30.0f), Vec2f(((float)k - (float)(count - 1) * 0.5f) * 1.25f, -1.5f), true);
						}
						if (t >= 1.0f)
						{
							playSound(0x5f);
							arrive(body);
						}
						break;
					}
				}
			}
		}

		void prepare()
		{
			if (gKeys[0] == 0 || !SpriteCollection::instance().hasSprite(gKeys[0]))
			{
				static const Vec2i ORIGINS[(int)Piece::_NUM] = { Vec2i(43, 43), Vec2i(14, 14), Vec2i(29, 60), Vec2i(29, 60), Vec2i(29, 60), Vec2i(29, 60), Vec2i(12, 31), Vec2i(26, 21), Vec2i(50, 4), Vec2i(31, 30), Vec2i(15, 23), Vec2i(15, 23), Vec2i(15, 23), Vec2i(11, 14), Vec2i(11, 14) };
				for (int k = 0; k < (int)Piece::_NUM; ++k)
				{
					gKeys[k] = rmx::getMurmur2_64(String(0, "n3ds_circus_%d", k));
					SpriteCollection::Item& item = SpriteCollection::instance().getOrCreateComponentSprite(gKeys[k]);
					ComponentSprite& sprite = *static_cast<ComponentSprite*>(item.mSprite);
					paintPiece(sprite.accessBitmap(), (Piece)k);
					sprite.mOffset = Vec2i(-ORIGINS[k].x, -ORIGINS[k].y);
					++item.mChangeCounter;
				}
			}
			static const props::Prop POSES[7] = { props::WAWARIO_RIDE0, props::WAWARIO_RIDE1, props::WAWARIO_RIDE2, props::WAWARIO_RIDE3, props::WAWARIO_FLAP0, props::WAWARIO_FLAP1, props::WAWARIO_OUCH };
			for (props::Prop pose : POSES)
				wawarioprank::getPicture(pose);
			AudioOut::instance().prepareWawarioMiniBossMusic();
		}

		void begin(float left, float right)
		{
			clear();
			gLeft = left;
			gRight = right;
			gShow.mSide = 1.0f;
			stand(gRight + 160.0f);
			gShow.mBike.x = gRight + 160.0f;
		}

		void clear()
		{
			if (gShow.mIsHolding)
				hold(false);
			gFires.clear();
			gShow = Show();
		}

		void updateEntrance(Body& body)
		{
			// The tent is there first, and in he jumps from the right
			Show& show = gShow;
			++show.mAge;
			show.mArena = saturate((float)(show.mAge - 10) / 50.0f);
			if (show.mAge == 12)
				playSound(0x52);
			if (show.mAge == 40 || show.mAge == 52 || show.mAge == 64)
				playSound(0xab);
			if (show.mAge == 72)
				playSound(0xb6);
			const float t = saturate((float)(show.mAge - 72) / 46.0f);
			const float home = getHome(1.0f);
			show.mBike.x = home + (1.0f - t) * 170.0f;
			show.mBike.y = getGround(home) - WHEELS - std::sin(t * PI) * 84.0f - (1.0f - t) * 40.0f;
			show.mAngle = (t < 1.0f) ? (0.25f - t * 0.45f) : 0.0f;
			roll(4.0f);
			if (show.mAge == 118)
			{
				playSound(0x5f);
				emu().writeMemory16(0xffffeecc, 0x0010);
			}
			show.mFacesRight = false;
			body.mFacingRight = false;
			body.mPosition = getPlace(8.0f, -30.0f);
			enter(Move::COMES);
		}

		void update(Body& body)
		{
			Show& show = gShow;
			++show.mAge;
			++show.mTicks;
			show.mArena = 1.0f;
			show.mShakes = std::max(show.mShakes - 0.25f, 0.0f);
			show.mFlash = std::max(show.mFlash - 1, 0);
			const bool needsHoop = (show.mNext == Act::HOOP && (show.mMove == Move::REVS || show.mMove == Move::FLIES));
			show.mHoop += clamp((needsHoop ? 1.0f : 0.0f) - show.mHoop, -0.03f, 0.03f);
			show.mRamp += clamp((needsHoop ? 1.0f : 0.0f) - show.mRamp, -0.05f, 0.05f);
			switch (show.mMove)
			{
				case Move::COMES:
					stand(getHome(1.0f));
					stall(50);
					break;

				case Move::STALLS:
					// He kicks it, and it doesn't care: that's the time to hit him
					if (show.mTicks % 22 == 11 && !show.mDizzy)
					{
						playSound(0x5d);
						show.mShakes = 2.0f;
						if (show.mTicks == 11 && show.mRound == 3)
							madeboss::comment("COME ON, BESSIE! START!", 80);
					}
					if (show.mDizzy && show.mTicks % 9 == 0)
						addFire(getPlace(34.0f, -30.0f), Vec2f((pranktools::roll() - 0.5f) * 2.0f, -1.5f), true);
					show.mFacesRight = (show.mSide < 0.0f);
					show.mAngle = 0.0f;
					if (show.mTicks >= show.mRest)
					{
						show.mDizzy = false;
						startNext(body);
					}
					break;

				case Move::REVS:
				case Move::RIDES:
				case Move::FLIES:
					updateRiding(body);
					break;

				case Move::CLIMBS:
					updateWall(body);
					break;

				default:
					updateLasso(body);
					break;
			}
			updateFires();
			body.mPosition = getPlace(8.0f, -30.0f);
			body.mFacingRight = show.mFacesRight;
		}

		void updateRest()
		{
			// He flies one way, and his bike goes its own
			Show& show = gShow;
			++show.mAge;
			++show.mTicks;
			show.mArena = std::max(show.mArena - ((show.mTicks > 110) ? 0.03f : 0.0f), 0.0f);
			show.mHoop = std::max(show.mHoop - 0.03f, 0.0f);
			show.mRamp = std::max(show.mRamp - 0.05f, 0.0f);
			updateFires();
			if (show.mTicks < 50)
			{
				show.mAngle += show.mFacesRight ? -0.13f : 0.13f;		// The front wheel first, until it stands on its head
				show.mShakes = 2.0f;
				roll(6.0f);
				if (show.mTicks % 8 == 1)
					playSound(0xab);
				return;
			}
			if (show.mTicks == 50)
			{
				playSound(0xb6);
				show.mHim = getPlace(20.0f, -20.0f);
				show.mHimSpeed = Vec2f((show.mHim.x < getMiddle()) ? 1.6f : -1.6f, -7.0f);
				show.mSpeed = 0.0f;
				show.mAngle = 0.0f;
				stand(show.mBike.x);
			}
			show.mHimSpeed.y += 0.17f;
			show.mHim += show.mHimSpeed;
			const float ground = getGround(show.mHim.x) - 26.0f;
			if (show.mHim.y > ground && show.mHimSpeed.y > 0.0f)
			{
				show.mHim.y = ground;
				show.mHimSpeed.y *= -0.55f;
				playSound(0x5f);
			}
			// It comes back for him, and takes him along
			show.mSpeed = std::min(show.mSpeed + 0.1f, 6.5f);
			show.mBike.x += (show.mFacesRight ? 1.0f : -1.0f) * show.mSpeed;
			show.mBike.y = getGround(show.mBike.x) - WHEELS;
			roll(show.mSpeed);
			if ((show.mBike.x < gLeft + 30.0f && !show.mFacesRight) || (show.mBike.x > gRight - 30.0f && show.mFacesRight))
			{
				if (show.mTicks < 105)
				{
					show.mFacesRight = !show.mFacesRight;
					show.mSpeed = 2.0f;
					playSound(0x36);
				}
			}
			if (show.mTicks > 90 && std::fabs(show.mBike.x - show.mHim.x) < 30.0f)
				show.mHimSpeed = Vec2f((show.mFacesRight ? 1.0f : -1.0f) * 6.5f, -6.5f);
		}

		Touch getTouch(const Body& body)
		{
			const Show& show = gShow;
			if (show.mMove == Move::COMES || show.mMove == Move::CLIMBS || show.mIsHolding || show.mIsBeaten)
				return Touch::NONE;
			const Vec2f character = getCharacter();
			const float front = show.mFacesRight ? 1.0f : -1.0f;
			const float dx = (character.x - show.mBike.x) * front, dy = character.y - show.mBike.y;
			const bool isMoving = (show.mMove == Move::RIDES || show.mMove == Move::FLIES);
			// Whoever comes from above or from behind gets him; the front wheel is no good idea while it's turning
			if (dx > -46.0f && dx < 14.0f && dy > -84.0f && dy < -12.0f)
				return Touch::WEAK;
			if (dx > -40.0f && dx < 42.0f && dy >= -40.0f && dy < 16.0f)
				return isMoving ? Touch::DANGER : Touch::WEAK;
			(void)body;
			return Touch::NONE;
		}

		void onHit()
		{
			Show& show = gShow;
			show.mFlash = 36;
			show.mShakes = 4.0f;
			if (show.mMove == Move::STALLS)
				show.mTicks = std::max(show.mTicks, show.mRest - 24);
			else if (show.mMove == Move::LASSO || show.mMove == Move::THROWS || show.mMove == Move::PULLS || show.mMove == Move::BURNS)
				stall(40);
		}

		void onBeaten()
		{
			if (gShow.mIsHolding)
				hold(false);
			gShow.mIsBeaten = true;
			gShow.mMove = Move::STALLS;
			gShow.mTicks = 0;
			gShow.mAngle = 0.0f;
			stand(clamp(gShow.mBike.x, gLeft + 40.0f, gRight - 40.0f));
			gFires.clear();
		}

		namespace
		{
			void put(uint64 key, const Vec2f& position, uint16 queue, bool flip = false, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				const Vec2i place(roundToInt(position.x) - (int)emu().readMemory16(0xffffee80), roundToInt(position.y) - (int)(int16)emu().readMemory16(0xffffee84));
				RenderParts::instance().getSpriteManager().drawCustomSprite(key, place, 0, 0x40 | (flip ? 0x01 : 0x00), queue, color, angle, scale);
			}
			void put(Piece piece, const Vec2f& position, uint16 queue, bool flip = false, const Color& color = Color::WHITE, float angle = 0.0f, const Vec2f& scale = Vec2f(1.0f, 1.0f))
			{
				put(gKeys[(int)piece], position, queue, flip, color, angle, scale);
			}

			void drawRope(const Vec2f& from, const Vec2f& to, float sag, uint16 queue)
			{
				const float length = std::sqrt((to.x - from.x) * (to.x - from.x) + (to.y - from.y) * (to.y - from.y));
				const int count = clamp(roundToInt(length / 13.0f), 2, 22);
				for (int k = 0; k <= count; ++k)
				{
					const float t = (float)k / (float)count;
					const Vec2f place(from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t + std::sin(t * PI) * sag);
					put(((k + gShow.mAge / 4) & 1) ? Piece::BEAD0 : Piece::BEAD1, place, queue, false, Color::WHITE, 0.0f, Vec2f(0.75f, 0.75f));
				}
			}

			void drawLoop(const Vec2f& middle, float wide, float high)
			{
				// The far half goes behind whoever is in it
				for (int k = 0; k < 10; ++k)
				{
					const float angle = ((float)k + (float)gShow.mAge * 0.05f) * PI / 5.0f;
					const Vec2f place = middle + Vec2f(std::cos(angle) * wide, std::sin(angle) * high);
					put(((k + gShow.mAge / 4) & 1) ? Piece::BEAD0 : Piece::BEAD1, place, (std::sin(angle) < 0.0f) ? QUEUE_BACK : (uint16)(QUEUE_FRONT + 2));
				}
			}
		}

		void draw(bool isWhite)
		{
			const Show& show = gShow;
			const bool isApart = (show.mIsBeaten && show.mTicks >= 50);
			const float shake = (show.mShakes > 0.0f) ? (((show.mAge & 1) != 0) ? show.mShakes : -show.mShakes) * 0.5f : 0.0f;
			const Color color = isWhite ? Color(1.0f, 1.0f, 1.0f, 0.45f) : Color::WHITE;
			const bool flip = show.mFacesRight;
			const Vec2f shaken(0.0f, shake);
			put(Piece::WHEEL, getPlace(-APART, 0.0f), QUEUE_HIM - 1, flip, Color::WHITE, show.mWheel * (flip ? 1.0f : -1.0f));
			put(Piece::WHEEL, getPlace(APART, 0.0f), QUEUE_HIM - 1, flip, Color::WHITE, show.mWheel * (flip ? 1.0f : -1.0f));
			put(Piece::BIKE, getPlace(0.0f, 0.0f) + shaken, QUEUE_HIM + 1, flip, color, show.mAngle);
			if (isApart)
			{
				put(wawarioprank::getPicture(((show.mTicks / 5) & 1) ? props::WAWARIO_FLAP0 : props::WAWARIO_FLAP1), show.mHim + Vec2f(0.0f, 26.0f), QUEUE_FRONT, show.mHimSpeed.x > 0.0f);
				return;
			}
			const bool isUp = (show.mIsBeaten || show.mFlash > 0 || show.mDizzy || (show.mMove == Move::FLIES && (show.mTicks / 8) % 4 != 3));
			const bool swings = (show.mMove == Move::LASSO || show.mMove == Move::CAUGHT);
			const props::Prop pose = isUp ? props::WAWARIO_RIDE3 : swings ? props::WAWARIO_RIDE1 : (show.mMove == Move::THROWS || show.mMove == Move::PULLS || show.mMove == Move::BURNS) ? props::WAWARIO_RIDE2 : props::WAWARIO_RIDE0;
			const float bounce = (show.mMove == Move::PULLS) ? ((show.mTicks % 16 < 8) ? 3.0f : 0.0f) : 0.0f;
			put(wawarioprank::getPicture(pose), getPlace(25.0f + bounce, -14.0f) + shaken, QUEUE_HIM, flip, color, show.mAngle);
			switch (show.mMove)
			{
				case Move::LASSO:
					drawRope(getHand(false), show.mLoop, 0.0f, QUEUE_FRONT);
					drawLoop(show.mLoop, 20.0f, 7.0f);
					break;
				case Move::THROWS:
				case Move::PULLS:
				case Move::BURNS:
					drawRope(getHand(true), show.mLoop, (show.mMove == Move::THROWS) ? 8.0f : 0.0f, QUEUE_FRONT);
					drawLoop(show.mLoop, LOOP, (show.mMove == Move::THROWS) ? 11.0f : 5.0f);
					break;
				case Move::CAUGHT:
					drawRope(getHand(false), show.mLoop, 0.0f, QUEUE_FRONT);
					drawLoop(show.mLoop, 17.0f, 7.0f);
					break;
				default:
					break;
			}
			if (show.mDizzy)
			{
				for (int k = 0; k < 4; ++k)		// Little fires around his head
				{
					const float angle = (float)show.mAge * 0.12f + (float)k * PI * 0.5f;
					put(Piece::BEAD0, getPlace(14.0f, -78.0f) + Vec2f(std::cos(angle) * 22.0f, std::sin(angle) * 6.0f), (std::sin(angle) < 0.0f) ? (uint16)(QUEUE_HIM - 1) : QUEUE_FRONT);
				}
			}
		}

		void drawArena()
		{
			const Show& show = gShow;
			if (show.mArena > 0.0f)
			{
				const Color color(1.0f, 1.0f, 1.0f, show.mArena);
				const float ground = getGround(getMiddle());
				const float top = std::max(getTop() + 6.0f, ground - 212.0f) - (1.0f - show.mArena) * 50.0f;
				for (float x = getMiddle() - 288.0f; x <= getMiddle() + 289.0f; x += 96.0f)
					put(Piece::FLAGS, Vec2f(x, top), QUEUE_WALL, false, color);
				for (float x = getMiddle() - 240.0f; x <= getMiddle() + 241.0f; x += 48.0f)
					put(Piece::CURB, Vec2f(x, ((x > gLeft - 20.0f && x < gRight + 20.0f) ? getGround(x) : ground) + (1.0f - show.mArena) * 22.0f), QUEUE_WALL, false, color);
			}
			if (show.mHoop > 0.0f)
			{
				const Vec2f middle(getMiddle(), getGround(getMiddle()) - HOOP_HIGH - (1.0f - show.mHoop) * 150.0f);
				const int frame = (show.mAge / 5) & 1;
				put(frame ? Piece::HOOP_BACK1 : Piece::HOOP_BACK0, middle, QUEUE_BACK, false, Color::WHITE, 0.0f, Vec2f(1.15f, 1.15f));
				put(frame ? Piece::HOOP_FRONT1 : Piece::HOOP_FRONT0, middle, QUEUE_FRONT + 1, false, Color::WHITE, 0.0f, Vec2f(1.15f, 1.15f));
				drawBar(middle.x - 1.0f, middle.y - 400.0f, 2.0f, 358.0f, Color(0.3f, 0.18f, 0.05f), QUEUE_BACK - 1);
			}
			if (show.mRamp > 0.0f)
			{
				// Both ends have one: up here, and down there
				for (int k = 0; k < 2; ++k)
				{
					const float x = (k == 0) ? (gLeft + 110.0f) : (gRight - 110.0f);
					put(Piece::RAMP, Vec2f(x, getGround(x) + (1.0f - show.mRamp) * 30.0f), QUEUE_BACK - 1, k == 0);
				}
			}
			for (const Fire& fire : gFires)
			{
				const float size = (fire.mBurns > 0) ? saturate((float)fire.mBurns / 12.0f) : 1.0f;
				if (fire.mIsBead)
					put(((fire.mAge / 4) & 1) ? Piece::BEAD0 : Piece::BEAD1, fire.mPosition, QUEUE_FRONT, false, Color::WHITE, 0.0f, Vec2f(size, size));
				else
					put((Piece)((int)Piece::GARLIC0 + (fire.mAge / 4) % 3), fire.mPosition, QUEUE_FRONT, false, Color::WHITE, 0.0f, Vec2f(size, size));
			}
		}
	}
}

#endif
