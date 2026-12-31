/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's second try. In each act, he turns into something else, with other tricks
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSWawarioBossInside.h"
#include "sonic3air/data/N3DSBossLoot.h"

#include "oxygen/simulation/EmulatorInterface.h"


namespace n3ds
{
	namespace wawarioboss
	{
		namespace inside
		{
			namespace
			{
				namespace loot = bossloot;

				const int REST_OF_BUBBLE = 240;

				struct State
				{
					int mTicks = 0;
					int mBubbleBack = 0;		// Frames until the next one
					float mFireAt = 0.0f;
				};
				State gState;

				#define NO_HABIT { Habit::Kind::NONE, 0, 0 }

				const Form FORMS[] =
				{
					{ 0x0000, 0, 0, "CHILI WAWARIO",		"I ATE ALL THE CHILIS! ALL! OF! THEM!",			1.25f, 0xffa080, { { Habit::Kind::TRAIL, loot::FIRE0, 26 }, NO_HABIT } },
					{ 0x0001, 0, 0, "ADMIRAL WAWARIO",		"I PROMOTED MYSELF! FIRE EVERYTHING!",			1.40f, 0xccd8ff, { { Habit::Kind::RAIN, loot::BOMB, 100 }, NO_HABIT } },
					{ 0x0100, 0, 0, "BUBBLE WAWARIO",		"NOBODY POPS THE BUBBLE BOY!",					1.20f, 0xc0ffff, { { Habit::Kind::BUBBLE, 0, 0 }, { Habit::Kind::STRIKE, loot::WATER, 190 } } },
					{ 0x0101, 0, 0, "CAPTAIN SOGGY",		"THE TUB IS FULL! AND SO AM I!",				1.50f, 0xb4d8ff, { { Habit::Kind::STRIKE, loot::WATER, 130 }, { Habit::Kind::WIND, 0, 210 } } },
					{ 0x0200, 0, 0, "ROCK STAR WAWARIO",	"I'M A ROCK STAR! GET IT? ROCK!",				1.50f, 0xd8ccb4, { { Habit::Kind::ORBIT, loot::ROCK, 2 }, { Habit::Kind::RAIN, loot::ROCK, 150 } } },
					{ 0x0201, 0, 0, "UNICORN WAWARIO",		"LOOK MOM! I HAVE A HORN NOW!",					1.20f, 0xffd8ff, { { Habit::Kind::RAIN, loot::ROCK, 110 }, NO_HABIT } },
					{ 0x0300, 0, 0, "JACKPOT WAWARIO",		"I'M TINY AND I'M RICH!",						0.55f, 0xffe860, { { Habit::Kind::ROLL, loot::BUMPER0, 170 }, { Habit::Kind::RAIN, props::THROWN_COIN0, 100 } } },
					{ 0x0301, 0, 0, "VOLTAWARIO",			"THE SOCKET LICKED BACK!",						1.15f, 0xffff90, { { Habit::Kind::STRIKE, loot::BOLT0, 105 }, NO_HABIT } },
					{ 0x0400, 0, 0, "WAWARIO AND SON",		"THERE'S TWO OF ME NOW! HE DOES THE DISHES!",	0.60f, 0xe0ccff, { { Habit::Kind::TWIN, 0, 0 }, NO_HABIT } },
					{ 0x0401, 0x06fd00, 0x0705e9, "LASER WAWARIO",	"I'M OUT OF RED! NO WAIT, I'M NOT!",	1.30f, 0xffa0a0, { { Habit::Kind::SHOT, loot::MISSILE, 135 }, NO_HABIT } },
					{ 0x0401, 0, 0, "PRIZE WAWARIO",		"TWO COINS A TRY! I'M WORTH IT!",				1.50f, 0xffc8e8, { { Habit::Kind::RAIN, loot::SPIKE_BALL, 125 }, { Habit::Kind::ORBIT, props::THROWN_COIN0, 3 } } },
					{ 0x0500, 0, 0, "SNOWARIO",				"DO YOU WANT TO FIGHT A SNOWMAN?",				1.60f, 0xccecff, { { Habit::Kind::ROLL, loot::SNOW, 140 }, { Habit::Kind::ORBIT, loot::CRYSTAL, 2 } } },
					{ 0x0501, 0x071100, 0x071bcd, "SNOWARIO",		"DO YOU WANT TO FIGHT A SNOWMAN?",		1.60f, 0xccecff, { { Habit::Kind::ROLL, loot::SNOW, 140 }, { Habit::Kind::ORBIT, loot::CRYSTAL, 2 } } },
					{ 0x0501, 0, 0, "FROSTBITE WAWARIO",	"I'M COOL NOW! TOO COOL! HELP!",				0.60f, 0x9cdcff, { { Habit::Kind::RAIN, loot::CRYSTAL, 80 }, { Habit::Kind::WIND, 0, 170 } } },
					{ 0x0600, 0, 0, "MC WAWARIO",			"STOP! ...I FORGOT THE REST!",					1.40f, 0xffe4a0, { { Habit::Kind::TWIN, 0, 0 }, { Habit::Kind::RAIN, props::GEAR_NOTE1, 115 } } },
					{ 0x0601, 0x0738d0, 0x073fff, "KING OF THE ALLEY",	"300 POINTS! OUT OF 10!",			1.30f, 0xc0c0e0, { { Habit::Kind::ROLL, loot::IRON_BALL, 125 }, NO_HABIT } },
					{ 0x0601, 0x072000, 0x0738cf, "ASTRO WAWARIO",	"3! 2! 1! 1! 1! ...GO ALREADY!",		1.15f, 0xffe880, { { Habit::Kind::SHOT, loot::MISSILE, 120 }, { Habit::Kind::RAIN, loot::BOMB, 170 } } },
					{ 0x0601, 0, 0, "BIGGER ARMS",			"BIG ARMS? MEET BIG EVERYTHING!",				1.70f, 0xffc8a0, { { Habit::Kind::RAIN, loot::SPIKE_BALL, 125 }, NO_HABIT } },
					{ 0x0700, 0, 0, "TREE HUGGER",			"I HUGGED IT! THEN IT FELL OVER!",				1.55f, 0xc8ff9c, { { Habit::Kind::ROLL, loot::LOG, 130 }, NO_HABIT } },
					{ 0x0701, 0, 0, "TORNADO WAWARIO",		"TODAY'S WEATHER: ME! TOMORROW: ALSO ME!",		1.20f, 0xd0e8ff, { { Habit::Kind::WIND, 0, 140 }, { Habit::Kind::STRIKE, loot::BOLT0, 150 } } },
					{ 0x0800, 0, 0, "PHARAOH WAWARIO",		"BOW! NO, THE OTHER WAY! FURTHER DOWN!",		1.50f, 0xffe48c, { { Habit::Kind::ORBIT, props::THROWN_COIN0, 3 }, { Habit::Kind::RAIN, loot::ROCK, 140 } } },
					{ 0x0801, 0, 0, "PHARAOH WAWARIO",		"BOW! NO, THE OTHER WAY! FURTHER DOWN!",		1.50f, 0xffe48c, { { Habit::Kind::ORBIT, props::THROWN_COIN0, 3 }, { Habit::Kind::RAIN, loot::ROCK, 140 } } },
					{ 0x0900, 0, 0, "EXTRA SPICY WAWARIO",	"WHO TURNED ME UP TO 11?",						1.50f, 0xff9c70, { { Habit::Kind::RAIN, loot::FIREBALL, 110 }, { Habit::Kind::TRAIL, loot::FIRE0, 60 } } },
					{ 0x1600, 0, 0, "FONDUE WAWARIO",		"I'M DRIPPING! IT'S CHEESE! I THINK!",			1.20f, 0xffc060, { { Habit::Kind::SHOT, loot::FIREBALL, 125 }, NO_HABIT } },
					{ 0x1601, 0, 0, "BILLIONAIRE WAWARIO",	"MONEY! MONEY! MONEY! OW, MONEY!",				1.15f, 0xffe850, { { Habit::Kind::RAIN, props::THROWN_COIN0, 55 }, { Habit::Kind::ORBIT, props::THROWN_COIN0, 4 } } },
					{ 0x0a00, 0x07a200, 0x07a6a5, "BALL AND CHAIN",	"I'M THE BALL! YOU'RE THE CHAIN!",		0.60f, 0xe0e0ff, { { Habit::Kind::ROLL, loot::RED_BALL1, 140 }, { Habit::Kind::TWIN, 0, 0 } } },
					{ 0x0a00, 0x07a6a6, 0x07b287, "FATHER OF FOURTEEN",	"IT'S TAKE-YOUR-KIDS-TO-WORK DAY!",	0.70f, 0xffc0c0, { { Habit::Kind::ORBIT, loot::RED_BALL1, 4 }, NO_HABIT } },
					{ 0x0a00, 0, 0, "SUPER MEATBALL",		"FASTER! SHINIER! WITH SAUCE!",					1.15f, 0xffe860, { { Habit::Kind::SHOT, props::THROWN_COIN0, 130 }, { Habit::Kind::TWIN, 0, 0 } } },
					{ 0x0a01, 0, 0, "SUPER MEATBALL",		"FASTER! SHINIER! WITH SAUCE!",					1.15f, 0xffe860, { { Habit::Kind::STRIKE, loot::BOLT0, 150 }, { Habit::Kind::TWIN, 0, 0 } } },
					{ 0x0b00, 0, 0, "THIRD EYE WAWARIO",	"I SEE EVERYTHING! TWICE! IT'S BLURRY!",		1.40f, 0xffb0c0, { { Habit::Kind::ORBIT, loot::EYE, 3 }, { Habit::Kind::SHOT, loot::ORB, 150 } } },
					{ 0x0b01, 0, 0, "OIRAWAW",				"!SDRAWKCAB SI GNIHTYREVE",						1.40f, 0xd8c0ff, { { Habit::Kind::TWIN, 0, 0 }, { Habit::Kind::RAIN, loot::ASTEROID, 130 } } },
					{ 0xffff, 0, 0, "KING WAWARIO",			"LONG LIVE ME! LONGER THAN YOU!",				1.60f, 0xffdcff, { { Habit::Kind::RAIN, props::THROWN_COIN0, 95 }, { Habit::Kind::ORBIT, props::THROWN_GARLIC, 3 } } },
				};
				#undef NO_HABIT

				void puff(const Vec2f& position, const Vec2f& speed)	{ add(Thing::Kind::PUFF, position, speed); }

				void hang(uint8 picture, const Vec2f& position, float angle, float size, bool inFront, const Color& color = Color::WHITE)
				{
					gProps.push_back({ picture, position, angle, size, false, inFront, color });
				}

				bool isNear(const Vec2f& position, float reach)
				{
					const Vec2f character = getCharacter();
					return std::fabs(character.x - position.x) < reach + 8.0f && std::fabs(character.y - position.y) < reach + 14.0f;
				}
				float getReach(uint8 picture, float size)
				{
					const Vec2i area = bossloot::getSize(picture);
					return ((area.x > 0) ? (float)std::min(area.x, area.y) * 0.42f : 9.0f) * size;
				}

				// Nothing that rolls or flies should be bigger than the way around it
				float getFairSize(uint8 picture)
				{
					switch (picture)
					{
						case loot::SPIKE_BALL:	return 0.65f;
						case loot::SNOW:		return 1.4f;
						case loot::ASTEROID:	return 0.9f;
						default:				return 1.0f;
					}
				}
			}


			const Form* findForm(uint16 zoneAct, uint32 code)
			{
				for (const Form& form : FORMS)
				{
					if (form.mZoneAct == zoneAct && (form.mLast == 0 || (code >= form.mFirst && code <= form.mLast)))
						return &form;
				}
				// The robot and the Doomsday Zone have their own ideas about how that goes on
				return ((zoneAct >> 8) == 0x17 || (zoneAct >> 8) == 0x0c) ? nullptr : &FORMS[sizeof(FORMS) / sizeof(FORMS[0]) - 1];
			}

			void beginForm()
			{
				gState = State();
				gState.mFireAt = gFight.mPosition.x;
			}

			bool isInBubble()
			{
				return gForm != nullptr && gFight.mHasGrown && gForm->has(Habit::Kind::BUBBLE) && gState.mBubbleBack == 0 && gFight.mMove != Move::GROWS;
			}
			void popBubble()
			{
				gState.mBubbleBack = REST_OF_BUBBLE;
				playSound(0x5d);
				addStars(getMiddle(), 8);
				shout("MY BUBBLE! THAT WAS A RENTAL!", 70);
			}

			void updateForm()
			{
				Fight& fight = gFight;
				if (gForm == nullptr || !fight.mHasGrown || fight.mMove == Move::GROWS)
					return;
				++gState.mTicks;
				float left = 0.0f, right = 0.0f;
				getArena(left, right);
				const Vec2f character = getCharacter();
				const Vec2f middle = getMiddle();
				const bool isDown = (fight.mMove == Move::BONKS || fight.mMove == Move::STAGGERS || fight.mFlash > 0);		// That's the moment to get him
				for (const Habit& habit : gForm->mHabits)
				{
					const bool isTime = (habit.mEvery > 0 && !isDown && gState.mTicks % habit.mEvery == habit.mEvery - 1);
					switch (habit.mKind)
					{
						case Habit::Kind::RAIN:
						{
							if (!isTime)
								break;
							const size_t before = gThings.size();
							const float x = clamp(character.x + ((gState.mTicks / habit.mEvery) % 2 ? 0.0f : (roll() - 0.5f) * 200.0f), left, right);
							addDanger(Thing::Kind::FALLS, habit.mPicture, Vec2f(x, getCamera().y - 20.0f), Vec2f(0.0f, 1.5f), getFairSize(habit.mPicture));
							if (gThings.size() != before)
								gThings.back().mFloor = getFloor(x);
							break;
						}

						case Habit::Kind::ROLL:
						{
							if (!isTime)
								break;
							// From the side they aren't on
							const bool fromLeft = (character.x > (left + right) * 0.5f);
							const float x = fromLeft ? left - 10.0f : right + 10.0f;
							const size_t before = gThings.size();
							const float size = getFairSize(habit.mPicture);
							addDanger(Thing::Kind::ROLLS, habit.mPicture, Vec2f(x, getFloor(clamp(x, left, right)) - 60.0f), Vec2f((fromLeft ? 1.0f : -1.0f) * 3.0f, 0.0f), size);
							if (gThings.size() != before)
								gThings.back().mBursts = true;
							playSound(0x5f);
							break;
						}

						case Habit::Kind::STRIKE:
							if (isTime)
								addDanger(Thing::Kind::STRIKES, habit.mPicture, Vec2f(clamp(character.x, left, right), getFloor(character.x)), Vec2f(), 1.0f);
							break;

						case Habit::Kind::SHOT:
						{
							if (!isTime)
								break;
							const Vec2f way = character - middle;
							const float distance = std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f);
							const size_t before = gThings.size();
							addDanger(Thing::Kind::FLIES, habit.mPicture, middle, way * (2.2f / distance), getFairSize(habit.mPicture) * 0.9f);
							if (gThings.size() != before)
							{
								Thing& thing = gThings.back();
								thing.mHoming = 0.024f;
								thing.mStays = 190;
								thing.mBreaks = true;
								thing.mPointsAhead = (habit.mPicture == loot::MISSILE || habit.mPicture == loot::FIREBALL);
								thing.mSpin = 0.15f;
							}
							playSound(0x4d);
							break;
						}

						case Habit::Kind::ORBIT:
						{
							// They stay away while he's dizzy
							if (isDown || fight.mMove == Move::HOVERS || (fight.mMove == Move::ACTS && gLook.mIsHidden))
								break;
							const float size = getFairSize(habit.mPicture) * 0.8f;
							const float distance = 40.0f + 26.0f * fight.mSize;
							for (int k = 0; k < habit.mEvery; ++k)
							{
								const float angle = (float)gState.mTicks * 0.045f + (float)k * 6.2832f / (float)habit.mEvery;
								const Vec2f here = middle + Vec2f(std::cos(angle) * distance, std::sin(angle) * distance * 0.55f);
								const uint8 picture = (habit.mPicture == props::THROWN_COIN0 && ((gState.mTicks / 5 + k) & 1)) ? (uint8)props::THROWN_COIN1 : habit.mPicture;
								hang(picture, here, angle, size, std::sin(angle) > 0.0f);
								if (gState.mTicks > 40 && isNear(here, getReach(habit.mPicture, size)))
									hurt(here.x);
							}
							break;
						}

						case Habit::Kind::WIND:
						{
							const int ticks = gState.mTicks % (habit.mEvery * 2);
							const float side = (ticks < habit.mEvery) ? 1.0f : -1.0f;
							const int age = ticks % habit.mEvery;
							if (age < 60)
								break;							// It stops, and turns around
							if (EmulatorInterface::instance().readMemory8(0xffffb005) == 0x02)
							{
								const uint32 speed = isOnGround() ? 0xffffb01c : 0xffffb018;
								EmulatorInterface::instance().writeMemory16(speed, (uint16)((int16)EmulatorInterface::instance().readMemory16(speed) + (int)(side * 9.0f)));
							}
							if (age % 6 == 0)
								puff(Vec2f((side > 0.0f) ? left - 10.0f : right + 10.0f, getCamera().y + 50.0f + roll() * (getScreenHeight() - 90.0f)), Vec2f(side * 13.0f, 0.0f));
							break;
						}

						case Habit::Kind::TRAIL:
							if (!isDown && std::fabs(fight.mPosition.x - gState.mFireAt) > (float)habit.mEvery && std::fabs(fight.mPosition.y - getFloor(fight.mPosition.x)) < 6.0f)
							{
								addDanger(Thing::Kind::FIRE, habit.mPicture, Vec2f(gState.mFireAt, getFloor(gState.mFireAt)), Vec2f(), 0.6f);
								gState.mFireAt = fight.mPosition.x;
							}
							break;

						case Habit::Kind::BUBBLE:
						{
							gState.mBubbleBack = std::max(gState.mBubbleBack - 1, 0);
							if (gState.mBubbleBack == 0)
								hang(props::GEAR_BUBBLE, middle, std::sin((float)gState.mTicks * 0.06f) * 0.2f, (2.35f + 0.08f * std::sin((float)gState.mTicks * 0.15f)) * fight.mSize, true, Color(1.0f, 1.0f, 1.0f, 0.75f));
							else if (gState.mBubbleBack < 40)
								hang(props::GEAR_BUBBLE, middle, 0.0f, 2.35f * fight.mSize * (float)(40 - gState.mBubbleBack) / 40.0f, true, Color(1.0f, 1.0f, 1.0f, 0.4f));
							break;
						}

						case Habit::Kind::TWIN:
						{
							// He does the same thing on the other side, only the other way around
							if (isDown || fight.mMove == Move::CROWD || fight.mMove == Move::TUNNELS || fight.mMove == Move::HOVERS || (fight.mMove == Move::ACTS && gLook.mIsHidden))
								break;
							Vec2f here(left + right - fight.mPosition.x, fight.mPosition.y);
							if (std::fabs(here.x - fight.mPosition.x) < 30.0f * fight.mSize)
								break;
							gTwin = here;
							gHasTwin = true;
							const Vec2f belly = here + (middle - fight.mPosition);
							if (gState.mTicks > 50 && !isAttacking() && isNear(belly, 9.0f * fight.mSize))
								hurt(here.x);
							break;
						}

						default:
							break;
					}
				}
			}

			// He swallows whatever this act is known for, and it doesn't agree with him
			void updateGrowing()
			{
				Fight& fight = gFight;
				const uint8 meal = (gForm->mHabits[0].mPicture != 0) ? gForm->mHabits[0].mPicture : (gForm->mHabits[1].mPicture != 0) ? gForm->mHabits[1].mPicture : (uint8)props::THROWN_GARLIC;
				const int SWALLOWS = 62, BURSTS = 104, ENDS = 176;
				const int ticks = fight.mTicks;
				const Vec2f mouth = fight.mPosition + Vec2f(fight.mToRight ? 16.0f : -16.0f, -40.0f) * fight.mSize;
				if (ticks == 1)
				{
					faceThem();
					beginForm();
				}
				if (ticks < SWALLOWS)
				{
					for (int k = 0; k < 8; ++k)
					{
						const float way = saturate((float)(ticks - k * 5) / 26.0f);
						if (way <= 0.0f || way >= 1.0f)
							continue;
						const float angle = (float)k * 2.4f + way * 4.0f;
						const float distance = (1.0f - way) * 150.0f;
						hang(meal, mouth + Vec2f(std::cos(angle), std::sin(angle) * 0.7f) * distance, angle * 2.0f, 0.25f + 0.6f * (1.0f - way), true);
					}
					if (ticks % 5 == 4 && ticks < 60)
						playSound(0x5d);
				}
				else if (ticks == SWALLOWS)
				{
					shout("...UH OH.", 40);
					playSound(0x5f);
				}
				else if (ticks < BURSTS)
				{
					// It wants out again
					const float swells = (float)(ticks - SWALLOWS) / (float)(BURSTS - SWALLOWS);
					fight.mSize = 1.0f + 0.22f * swells * std::fabs(std::sin((float)ticks * 0.42f));
					fight.mShake = std::max(fight.mShake, (int)(swells * 6.0f));
					drawLight(getMiddle() + Vec2f((roll() - 0.5f) * 30.0f, (roll() - 0.5f) * 44.0f), 2.0f + 3.0f * swells, gForm->getTint());
				}
				else if (ticks == BURSTS)
				{
					fight.mHits += (gAct->mIsFinal || (gForm->mZoneAct & 0xff) != 0) ? 2 : 1;
					shout(gForm->mLine, 120);
					playSound(0xb4);
					playSound(0x82);
					gearsounds::play(Sound::ARRIVED);
					fight.mShake = 26;
					addStars(getMiddle(), 14);
				}
				if (ticks >= BURSTS)
				{
					const float way = saturate((float)(ticks - BURSTS) / 16.0f);
					const float bounce = 1.0f + 0.25f * std::sin(way * 9.4f) * (1.0f - way);
					fight.mSize = (1.0f + (gForm->mSize - 1.0f) * way) * bounce;
					// Two rings of light, one after the other
					for (int ring = 0; ring < 2; ++ring)
					{
						const int age = ticks - BURSTS - ring * 9;
						if (age < 0 || age > 26)
							continue;
						Color color = gForm->getTint();
						color.a = 1.0f - (float)age / 26.0f;
						for (int k = 0; k < 20; ++k)
						{
							const float angle = (float)k * 0.31416f;
							drawLight(getMiddle() + Vec2f(std::cos(angle), std::sin(angle)) * (12.0f + (float)age * 7.5f), 4.5f, color);
						}
					}
					for (int k = 0; k < 6 && ticks < BURSTS + 40; ++k)
					{
						const float age = (float)(ticks - BURSTS);
						const float angle = -0.5f - (float)k * 0.43f;
						hang(meal, getMiddle() + Vec2f(std::cos(angle) * age * 5.0f, std::sin(angle) * age * 5.0f + age * age * 0.12f), age * 0.3f, 0.7f, true);
					}
				}
				if (ticks > ENDS)
				{
					fight.mSize = gForm->mSize;
					enter(Move::RESTS);
				}
			}
		}
	}
}

#endif
