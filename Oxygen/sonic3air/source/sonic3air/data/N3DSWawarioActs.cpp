/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario as a boss, with a fight of its own for each boss he has beaten up. Whatever that one could do, he does as well, only by hand, and far too fast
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

				const float PI = 3.14159f;

				struct Stage
				{
					float mLeft = 0.0f, mRight = 0.0f, mMiddle = 0.0f, mTop = 0.0f, mFloor = 0.0f;
					Vec2f mThem;
					int mMood = 0;
					float mHaste = 1.0f;
				};
				Stage getStage()
				{
					Stage stage;
					getArena(stage.mLeft, stage.mRight);
					stage.mMiddle = (stage.mLeft + stage.mRight) * 0.5f;
					stage.mTop = getCamera().y;
					stage.mFloor = getFloor(gFight.mPosition.x);
					stage.mThem = getCharacter();
					stage.mMood = getMood();
					stage.mHaste = getHaste();
					return stage;
				}

				void look(uint8 picture, float angle = 0.0f, bool turns = true)
				{
					gLook.mPicture = picture;
					gLook.mAngle = angle;
					gLook.mTurns = turns;
				}
				void lookRunning(bool rams = false)
				{
					static const props::Prop STEPS[4] = { props::WAWARIO_RUN0, props::WAWARIO_RUN1, props::WAWARIO_RUN2, props::WAWARIO_RUN1 };
					look(rams ? (uint8)(((gFight.mTicks / 2) & 1) ? props::WAWARIO_RAM0 : props::WAWARIO_RAM1) : (uint8)STEPS[(gFight.mTicks / 2) & 3]);
					gLook.mHasTrail = rams;
				}

				// Beside him: to where he looks, and up
				Vec2f at(float ahead, float up)		{ return gFight.mPosition + Vec2f(gFight.mToRight ? ahead : -ahead, -up) * gFight.mSize; }
				float getWay()						{ return gFight.mToRight ? 1.0f : -1.0f; }

				void put(uint8 picture, const Vec2f& position, float angle = 0.0f, float size = 1.0f, bool inFront = true, bool flipped = false, const Color& color = Color::WHITE)
				{
					gProps.push_back({ picture, position, angle, size * gFight.mSize, flipped, inFront, color });
				}

				bool touches(const Vec2f& position, float wide, float high)
				{
					const Vec2f character = getCharacter();
					if (std::fabs(character.x - position.x) > wide * gFight.mSize + 8.0f || std::fabs(character.y - position.y) > high * gFight.mSize + 14.0f)
						return false;
					hurt(position.x);
					return true;
				}

				void go(int part)
				{
					gFight.mPart = part;
					gFight.mPartTicks = 0;
				}
				void finish(const char* line, bool dizzy = true)
				{
					shout(line, 80);
					gFight.mIsMirrored = false;
					enter(dizzy ? Move::BONKS : Move::RESTS);
				}
				bool begins(const char* line, int ticks = 70)
				{
					if (gFight.mTicks != 1)
						return false;
					shout(line, ticks);
					faceThem();
					return true;
				}

				Thing& fling(uint8 picture, const Vec2f& position, const Vec2f& speed, float size = 1.0f, float gravity = 0.0f)
				{
					static Thing nothing;
					const size_t before = gThings.size();
					addDanger(Thing::Kind::FLIES, picture, position, speed, size);
					if (gThings.size() == before)
						return nothing;
					gThings.back().mGravity = gravity;
					return gThings.back();
				}
				Vec2f getThrow(const Vec2f& from, const Vec2f& to, float frames, float gravity)
				{
					return Vec2f((to.x - from.x) / frames, (to.y - from.y) / frames - gravity * frames * 0.5f);
				}
				Vec2f getAim(const Vec2f& from, const Vec2f& to, float speed)
				{
					const Vec2f way = to - from;
					return way * (speed / std::max(std::sqrt(way.x * way.x + way.y * way.y), 1.0f));
				}
				void strike(uint8 picture, float x, int late = 0)
				{
					addDanger(Thing::Kind::STRIKES, picture, Vec2f(x, getFloor(x)), Vec2f(), 1.0f);
					if (!gThings.empty())
						gThings.back().mAge = -late;
				}
				void drop(uint8 picture, float x, float size = 1.0f)
				{
					float left = 0.0f, right = 0.0f;
					getArena(left, right);
					x = clamp(x, left, right);
					const size_t before = gThings.size();
					addDanger(Thing::Kind::FALLS, picture, Vec2f(x, getCamera().y - 20.0f), Vec2f(0.0f, 1.5f), size);
					if (gThings.size() != before)
						gThings.back().mFloor = getFloor(x);
				}
				void thud(int shake)
				{
					playSound(0xb4);
					gFight.mShake = std::max(gFight.mShake, shake);
				}

				// Runs there, and says when he's arrived
				bool runTo(float x, float speed)
				{
					const float left = x - gFight.mPosition.x;
					if (std::fabs(left) > 4.0f)
						gFight.mToRight = (left > 0.0f);
					moveOnFloor(clamp(left, -speed, speed));
					return std::fabs(left) <= speed;
				}

				// A light that hurts, from his eyes to where it ends
				void shine(const Vec2f& from, float angle, float length, bool hurts, const Color& color)
				{
					const Vec2f direction(std::cos(angle), std::sin(angle));
					const Vec2f camera = getCamera();
					for (float way = 0.0f; way < length; way += 4.0f)
					{
						const Vec2f here = from + direction * way;
						if (here.x < camera.x - 8.0f || here.x > camera.x + getScreenWidth() + 8.0f || here.y > getFloor(here.x) + 6.0f)
							break;
						const float size = hurts ? 6.0f + (float)((gFight.mTicks + (int)way / 4) & 1) * 2.0f : 1.5f;
						drawLight(here, size, color);
						if (hurts && gFight.mTicks > 0 && std::fabs(getCharacter().x - here.x) < 8.0f && std::fabs(getCharacter().y - here.y) < 14.0f)
							hurt(from.x);
					}
				}


				// ----- Angel Island 1: the flamethrower ship came in from the sides, high and low

				void doBurpJet()
				{
					// Forty chilis behind him, one direction in front of him
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("40 CHILIS! WAWA JET, TAKE OFF!"))
						fight.mRounds = 2 + stage.mMood;
					if (fight.mPart == 0)
					{
						moveOnFloor(0.0f);
						look(((fight.mTicks / 5) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_GRAB1);
						if (fight.mTicks % 9 == 0)
							playSound(0x33);
						if (fight.mPartTicks > 44)
							go(1);
						return;
					}
					if (fight.mPartTicks == 1)
					{
						// Out on one side, in on any side
						if (fight.mPart > 1)
							fight.mToRight = !fight.mToRight;
						fight.mTarget.y = stage.mFloor - (((fight.mPart + fight.mTurn) & 1) ? 6.0f : 62.0f);
						if (fight.mPart > 1)
							fight.mPosition = Vec2f(fight.mToRight ? stage.mLeft - 130.0f : stage.mRight + 130.0f, fight.mTarget.y);
						playSound(0x43);
					}
					look(props::WAWARIO_ROCKET, getWay() * PI * 0.5f, false);
					gLook.mHasTrail = true;
					gLook.mIsDangerous = true;
					fight.mPosition.x += getWay() * 8.8f * stage.mHaste;
					fight.mPosition.y += clamp(fight.mTarget.y - fight.mPosition.y, -6.0f, 6.0f);
					for (int k = 0; k < 4; ++k)
					{
						const Vec2f flame = getMiddle() - Vec2f(getWay() * (38.0f + 17.0f * (float)k), std::sin((float)fight.mTicks * 0.8f + (float)k) * 3.0f);
						put((uint8)(loot::FIRE0 + (fight.mTicks / 2 + k) % 3), flame, -getWay() * PI * 0.5f, 1.15f - 0.2f * (float)k);
						touches(flame, 9.0f, 4.0f);
					}
					if (fight.mTicks % 6 == 0)
						playSound(0x4e);
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight + 150.0f) : (fight.mPosition.x < stage.mLeft - 150.0f))
					{
						if (--fight.mRounds > 0)
						{
							go(fight.mPart + 1);
							return;
						}
						fight.mToRight = !fight.mToRight;
						fight.mPosition = Vec2f(fight.mToRight ? stage.mLeft : stage.mRight, stage.mFloor);
						finish("...MY TUMMY'S OUT OF FUEL. BURP.");
					}
				}


				// ----- Angel Island 2: three shots from behind the waterfall, and the airship that dropped bombs

				void doCannon()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I BROUGHT MY OWN CANNON!"))
					{
						fight.mWay = (stage.mThem.x > stage.mMiddle) ? stage.mLeft + 34.0f : stage.mRight - 34.0f;
						fight.mRounds = 3 + stage.mMood;
					}
					const bool toRight = (fight.mWay < stage.mMiddle);
					const float way = toRight ? 1.0f : -1.0f;
					const float comes = saturate((float)(fight.mTicks - 24) / 26.0f);
					const Vec2f cannon(fight.mWay - way * 110.0f * (1.0f - comes), stage.mFloor - 14.0f);
					// Its mouth sits on the ball at the front, and turns around it: up for the garlic, almost level for him
					const float level = (fight.mPart >= 2) ? saturate((float)((fight.mPart == 2) ? fight.mPartTicks : 60) / 24.0f) : 0.0f;
					const float up = 0.70f - 0.52f * level;
					const Vec2f barrel(way * std::cos(up), -std::sin(up));
					const Vec2f ball = cannon + Vec2f(way * 23.0f, 0.0f);
					const Vec2f muzzle = ball + barrel * 40.0f;
					static float recoil = 0.0f;
					recoil *= 0.85f;
					switch (fight.mPart)
					{
						case 0:
							lookRunning();
							runTo(fight.mWay - way * 26.0f, 7.0f);
							if (fight.mTicks > 54)
							{
								fight.mToRight = toRight;
								go(1);
							}
							break;

						case 1:
						{
							// Garlic first, then something heavier
							fight.mToRight = toRight;
							const int beat = 34 - stage.mMood * 6;
							look((fight.mPartTicks % beat < beat - 8) ? props::WAWARIO_CROSS : props::WAWARIO_LAUGH1);
							if (fight.mPartTicks % beat == 0)
							{
								thud(8);
								recoil = 10.0f;
								addPuffs(muzzle, 4);
								Thing& thing = fling(props::THROWN_GARLIC, muzzle, getThrow(muzzle, stage.mThem, 40.0f, 0.12f), 1.5f, 0.12f);
								thing.mBounces = 1;
								if (--fight.mRounds <= 0)
									go(2);
							}
							break;
						}

						case 2:
							// There's only one ball left
							if (fight.mPartTicks == 1)
								shout("OUT OF GARLIC! ONE WAWARIO LEFT!", 60);
							gLook.mIsSafe = true;
							look(props::WAWARIO_INHALE);
							gLook.mIsHidden = (fight.mPartTicks > 26);
							fight.mPosition += Vec2f(clamp(cannon.x + way * 30.0f - fight.mPosition.x, -3.0f, 3.0f), -std::sin(std::min((float)fight.mPartTicks / 26.0f, 1.0f) * PI) * 2.0f);
							if (fight.mPartTicks % 6 == 0)
								gearsounds::play(Sound::AIM);
							if (fight.mPartTicks > 58)
							{
								thud(24);
								shout("WAAAAAAAA!!", 40);
								recoil = 16.0f;
								addPuffs(muzzle, 6);
								fight.mPosition = muzzle + Vec2f(0.0f, 30.0f);
								fight.mTarget = getAim(muzzle, stage.mThem, 12.5f * stage.mHaste);
								fight.mTarget.y = std::min(fight.mTarget.y, 2.0f);
								fight.mRounds = 2 + stage.mMood;
								go(3);
							}
							break;

						default:
							// Back and forth, he's rubber on the inside
							look(props::WAWARIO_ROCKET, std::atan2(fight.mTarget.y, fight.mTarget.x) + PI * 0.5f, false);
							gLook.mHasTrail = true;
							gLook.mIsDangerous = true;
							fight.mPosition += fight.mTarget;
							if (fight.mPosition.y > stage.mFloor && fight.mTarget.y > 0.0f)
								fight.mTarget.y = -3.4f;
							fight.mTarget.y += 0.10f;
							if ((fight.mPosition.x > stage.mRight && fight.mTarget.x > 0.0f) || (fight.mPosition.x < stage.mLeft && fight.mTarget.x < 0.0f))
							{
								fight.mTarget.x = -fight.mTarget.x;
								playSound(0x5d);
								addStars(getMiddle(), 5);
								fight.mShake = 12;
								if (--fight.mRounds <= 0)
								{
									finish("DID I WIN? WHICH ONE OF YOU IS YOU?");
									return;
								}
							}
							break;
					}
					// Several of them make a barrel. What's put first is in front
					for (int k = 0; k < 3; ++k)
						put(loot::CANNON_MOUTH, ball + barrel * (33.0f - 6.0f * (float)k) - Vec2f(way * recoil, 0.0f), -way * up, 1.4f - 0.1f * (float)k, (fight.mPart != 3), toRight);
					put(loot::CANNON, cannon - Vec2f(way * recoil, 0.0f), 0.0f, 1.3f, (fight.mPart != 3), toRight);
				}

				void doBombRun()
				{
					// He flies by flapping his arms. Nobody had the heart to tell him
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I'M A BOMBER! TWEET TWEET! BOMBS AWAY!"))
						fight.mRounds = 2 + stage.mMood;
					look((uint8)(((fight.mTicks / 3) & 1) ? props::WAWARIO_FLAP0 : props::WAWARIO_FLAP1));
					const float height = std::min((float)fight.mTicks * 3.0f, 108.0f) + std::sin((float)fight.mTicks * 0.2f) * 6.0f;
					if (fight.mTicks > 26)
						fight.mPosition.x += getWay() * 5.2f * stage.mHaste;
					fight.mPosition.y = stage.mFloor - height;
					if (fight.mTicks % (19 - stage.mMood * 3) == 0 && fight.mTicks > 26)
					{
						Thing& thing = fling((fight.mTicks % 2) ? loot::BOMB : loot::PARACHUTE, fight.mPosition, Vec2f(getWay() * 1.5f, 0.5f), 1.0f, (fight.mTicks % 2) ? 0.2f : 0.03f);
						thing.mBursts = true;
						playSound(0x4e);
					}
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight) : (fight.mPosition.x < stage.mLeft))
					{
						fight.mToRight = !fight.mToRight;
						if (--fight.mRounds <= 0)
							go(1);
					}
					if (fight.mPart == 1 && fight.mPartTicks > 24)
					{
						shout("WAIT. PEOPLE CAN'T FLY.", 60);
						fight.mSpeed = Vec2f(0.0f, 2.0f);
						enter(Move::SLAMS);
					}
				}


				// ----- Hydrocity 1: the big fan in the pipe

				void doGeysers()
				{
					// Down the drain, and up again, somewhere
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I'M GOING DOWN THE DRAIN! GLUG GLUG!"))
						fight.mRounds = 3 + stage.mMood;
					if (fight.mPart == 0)
					{
						look(props::WAWARIO_SPIN0 + (fight.mTicks & 3), 0.0f, false);
						fight.mPosition.y = stage.mFloor + (float)fight.mPartTicks * 2.4f;
						if (fight.mPartTicks % 6 == 0)
							addPuffs(Vec2f(fight.mPosition.x, stage.mFloor), 2);
						if (fight.mPartTicks > 30)
							go(1);
						return;
					}
					gLook.mIsHidden = gLook.mIsSafe = true;
					const int beat = 74 - stage.mMood * 10;
					if (fight.mPart == 1)
					{
						if (fight.mPartTicks == 1)
						{
							// He's in one of them. The others are only wet
							const float gap = 82.0f;
							const float first = stage.mThem.x + (roll() - 0.5f) * 30.0f;
							const int his = dice(3) - 1;
							for (int k = -1; k <= 1; ++k)
							{
								const float x = first + (float)k * gap;
								if (x > stage.mLeft - 10.0f && x < stage.mRight + 10.0f)
									strike(loot::WATER, x);
							}
							fight.mPosition.x = clamp(first + (float)his * gap, stage.mLeft, stage.mRight);
							fight.mPosition.y = getFloor(fight.mPosition.x) + 60.0f;
							playSound(0x5f);
						}
						if (fight.mPartTicks > 40)
						{
							gLook.mIsHidden = gLook.mIsSafe = false;
							const float share = saturate((float)(fight.mPartTicks - 40) / (float)(beat - 40));
							fight.mPosition.y = getFloor(fight.mPosition.x) + 40.0f - std::sin(share * PI) * 170.0f;
							look(props::WAWARIO_ZAP, 0.0f, false);
							if (fight.mPartTicks == 41)
							{
								thud(10);
								static const char* const LINES[4] = { "WAWAAA!", "I'M A FOUNTAIN!", "PTOOO!", "IT'S IN MY NOSE!" };
								shoutAny(LINES, 40);
							}
						}
						if (fight.mPartTicks >= beat)
							go((--fight.mRounds > 0) ? 1 : 2);
						return;
					}
					fight.mPosition.y = stage.mFloor;
					gLook.mIsHidden = gLook.mIsSafe = false;
					finish("WHO LET THE WATER IN? OH. ME.");
				}


				// ----- Hydrocity 2: rides on a column of water, and drops things

				void doRubberDuck()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("CAPTAIN WAWA! MAN THE DUCKY!"))
						fight.mTarget.x = 0.0f;
					const int length = 250 + stage.mMood * 50;
					const float rises = saturate((float)(fight.mTicks - 26) / 40.0f) * saturate((float)(length - fight.mTicks) / 16.0f);
					const float height = 100.0f * rises + std::sin((float)fight.mTicks * 0.11f) * 7.0f * rises;
					if (fight.mTicks > 40 && fight.mTicks < length - 30)
					{
						const float wanted = clamp((stage.mThem.x - fight.mPosition.x) * 0.06f, -3.6f, 3.6f) * stage.mHaste;
						fight.mTarget.x += clamp(wanted - fight.mTarget.x, -0.11f, 0.11f);
						fight.mPosition.x = clamp(fight.mPosition.x + fight.mTarget.x, stage.mLeft, stage.mRight);
						if (fight.mTicks % (44 - stage.mMood * 9) == 0)
						{
							// Little ones
							Thing& thing = fling(props::GEAR_DUCK, fight.mPosition, Vec2f((roll() - 0.5f) * 3.0f + fight.mTarget.x * 0.5f, -1.0f), 0.45f, 0.15f);
							thing.mBounces = 2;
							thing.mBreaks = true;
							gearsounds::play(Sound::SQUEAK);
						}
					}
					fight.mToRight = (fight.mTarget.x > 0.0f);
					const float floor = getFloor(fight.mPosition.x);
					fight.mPosition.y = floor - height - 6.0f;
					look((uint8)(((fight.mTicks / 8) & 1) ? props::WAWARIO_SURF0 : props::WAWARIO_SURF1));
					if (fight.mTicks > 26)
					{
						put(loot::WATER, Vec2f(fight.mPosition.x, floor - height + 64.0f + (float)((fight.mTicks * 3) % 16)), 0.0f, 1.0f, false);
						put(loot::SPLASH0 + ((fight.mTicks / 4) & 1), Vec2f(fight.mPosition.x, floor - height + 2.0f), 0.0f, 1.5f, true);
						put((uint8)(loot::SPLASH0 + ((fight.mTicks / 5) & 1)), Vec2f(fight.mPosition.x, floor - 8.0f), 0.0f, 1.0f, false);
						if (height > 20.0f)
							touches(Vec2f(fight.mPosition.x, floor - height * 0.4f), 15.0f, height * 0.36f);
						if (fight.mTicks % 10 == 0)
							playSound(0x5f);
					}
					put(props::GEAR_DUCK, at(3.0f, 14.0f), std::sin((float)fight.mTicks * 0.13f) * 0.12f, 1.0f, true, !fight.mToRight);
					if (fight.mTicks >= length)
					{
						// Somebody pulled the plug
						fight.mPosition.y = floor;
						thud(12);
						playSound(0x5d);
						finish("...WHO TURNED OFF THE WATER?");
					}
				}

				void doBigWave()
				{
					// All of the bathtub at once
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("SURF'S UP! COWAWAWABUNGA!"))
						fight.mRounds = 2 + (stage.mMood + 1) / 2;
					if (fight.mPart == 0)
					{
						lookRunning();
						const float side = (fight.mPosition.x < stage.mMiddle) ? stage.mLeft - 70.0f : stage.mRight + 70.0f;
						if (runTo(side, 8.0f) && fight.mPartTicks > 40)
						{
							fight.mToRight = (side < stage.mMiddle);
							go(1);
						}
						return;
					}
					const float hop = 22.0f + std::fabs(std::sin((float)fight.mTicks * 0.08f)) * 16.0f;
					fight.mPosition.x += getWay() * (5.4f + 0.7f * (float)stage.mMood) * stage.mHaste;
					fight.mPosition.y = stage.mFloor - hop;
					look((uint8)(((fight.mTicks / 6) & 1) ? props::WAWARIO_SURF0 : props::WAWARIO_SURF1), std::sin((float)fight.mTicks * 0.2f) * 0.1f);
					for (int k = -1; k <= 1; ++k)
						put((uint8)(loot::SPLASH0 + (((fight.mTicks / 4) + k) & 1)), Vec2f(fight.mPosition.x + (float)k * 40.0f, stage.mFloor - 14.0f + std::fabs((float)k) * 6.0f), 0.0f, 1.4f);
					touches(Vec2f(fight.mPosition.x, stage.mFloor - 10.0f), 52.0f, 4.0f);
					if (fight.mTicks % 8 == 0)
						playSound(0x5f);
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight + 80.0f) : (fight.mPosition.x < stage.mLeft - 80.0f))
					{
						fight.mToRight = !fight.mToRight;
						if (--fight.mRounds <= 0)
						{
							fight.mPosition = Vec2f(fight.mToRight ? stage.mLeft : stage.mRight, stage.mFloor);
							finish("I SWALLOWED A FISH. IT'S MINE NOW.");
						}
					}
				}


				// ----- Marble Garden 1: it drilled into the ceiling, and that came down

				void doHeadbutts()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("KNOCK KNOCK, CEILING!"))
						fight.mRounds = 3 + stage.mMood * 2;
					const int beat = 34 - stage.mMood * 5;
					if (fight.mPart == 0)
					{
						const int now = fight.mPartTicks % beat;
						const float share = (float)now / (float)beat;
						const float height = std::sin(share * PI) * (stage.mFloor - stage.mTop - 62.0f * fight.mSize);
						fight.mPosition.x = clamp(fight.mPosition.x + clamp((stage.mThem.x - fight.mPosition.x) * 0.05f, -3.4f, 3.4f), stage.mLeft, stage.mRight);
						fight.mPosition.y = getFloor(fight.mPosition.x) - height;
						faceThem();
						look(props::WAWARIO_ROCKET);
						gLook.mHasTrail = true;
						if (now == beat / 2)
						{
							thud(14);
							static const char* const LINES[3] = { "BONK!", "HARDER!", "I LIKE THIS GAME!" };
							shoutAny(LINES, 24);
							for (int k = 0; k < 2 + stage.mMood; ++k)
								drop(loot::ROCK, stage.mLeft + roll() * (stage.mRight - stage.mLeft), 1.0f + roll() * 0.3f);
							drop(loot::ROCK, stage.mThem.x, 1.1f);
							if (--fight.mRounds <= 0)
								go(1);
						}
						return;
					}
					// And now it's got him
					fight.mPosition.y = stage.mTop + 58.0f * fight.mSize + std::min((float)fight.mPartTicks, 6.0f);
					look(props::WAWARIO_HANG, std::sin((float)fight.mPartTicks * 0.5f) * 0.14f);
					if (fight.mPartTicks == 8)
						shout("I'M STUCK! PULL MY LEGS! NOT LIKE THAT!", 100);
					if (fight.mPartTicks > 110 - stage.mMood * 20)
					{
						for (int k = 0; k < 3; ++k)
							drop(loot::ROCK, fight.mPosition.x + (float)(k - 1) * 70.0f, 1.1f);
						fight.mSpeed = Vec2f(0.0f, 2.0f);
						fight.mRounds = 1;
						enter(Move::SLAMS);
					}
				}


				// ----- Marble Garden 2: the big drill, up in the air

				void doDrillHat()
				{
					// From any side, always through the middle of somebody
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("LOOK AT MY NEW HAT! IT SPINS!"))
						fight.mRounds = 3 + stage.mMood;
					if (fight.mPart == 0)
					{
						// Leaves upwards
						look(props::WAWARIO_ROCKET);
						fight.mPosition.y -= std::min((float)fight.mPartTicks * 0.8f, 13.0f);
						if (fight.mPosition.y < stage.mTop - 80.0f && fight.mPartTicks > 40)
							go(1);
					}
					else
					{
						const int warns = 34 - stage.mMood * 5;
						if (fight.mPartTicks == 1)
						{
							static const float ANGLES[6] = { 0.0f, PI, PI * 0.5f, PI * 0.25f, PI * 0.75f, -PI * 0.5f };
							fight.mWay = ANGLES[dice((gFight.mIsMidAir) ? 6 : 5)];
							playSound(0x5f);
						}
						const Vec2f direction(std::cos(fight.mWay), std::sin(fight.mWay));
						if (fight.mPartTicks <= warns)
						{
							if (fight.mPartTicks < warns - 8)
								fight.mTarget = stage.mThem;
							gLook.mIsHidden = gLook.mIsSafe = true;
							if ((fight.mPartTicks / 3) & 1)
							{
								for (int k = -9; k <= 9; ++k)
									drawLight(fight.mTarget + direction * (float)k * 26.0f, 2.0f, Color(1.0f, 0.3f, 0.2f, 0.75f));
							}
							fight.mPosition = fight.mTarget - direction * 300.0f + Vec2f(0.0f, 34.0f);
							return;
						}
						fight.mPosition += direction * 14.0f * stage.mHaste;
						fight.mToRight = (direction.x >= 0.0f);
						look(props::WAWARIO_ROCKET, fight.mWay + PI * 0.5f, false);
						gLook.mHasTrail = true;
						gLook.mIsDangerous = true;
						if (fight.mPartTicks % 5 == 0)
							playSound(0x5f);
						if (!gFight.mIsMidAir && fight.mPosition.y > stage.mFloor + 8.0f && direction.y > 0.2f)
						{
							// That was the floor
							thud(16);
							addPuffs(Vec2f(fight.mPosition.x, stage.mFloor), 6);
							for (int k = 0; k < 2 + stage.mMood; ++k)
								fling(loot::ROCK, Vec2f(fight.mPosition.x, stage.mFloor - 14.0f), Vec2f((roll() - 0.5f) * 8.0f, -5.0f - roll() * 3.0f), 1.0f, 0.25f);
							fight.mPosition.y = stage.mFloor;
							if (--fight.mRounds <= 0)
							{
								finish("THE HAT WON'T COME OUT! THE HAT WON'T--");
								return;
							}
							go(0);
						}
						else if (fight.mPartTicks > warns + 46)
						{
							if (--fight.mRounds <= 0)
							{
								fight.mPosition = Vec2f(stage.mMiddle, gFight.mIsMidAir ? stage.mFloor - 30.0f : stage.mFloor);
								finish("EVERYTHING'S SPINNING. EVEN MY HAT.");
								return;
							}
							go(1);
						}
					}
					const float angle = gLook.mAngle;
					put((uint8)(loot::DRILL0 + (gFight.mTicks / 2) % 3), getMiddle() + Vec2f(std::sin(angle), -std::cos(angle)) * 56.0f * fight.mSize, angle, 1.7f);
				}

				// The arms go around so fast that there's a disc of them
				void drawRotor(float tilt)
				{
					Fight& fight = gFight;
					look(props::WAWARIO_WHIRL0 + (fight.mTicks / 2) % 3, tilt, false);
					const Vec2f hub = fight.mPosition + Vec2f(std::sin(tilt) * 60.0f, -std::cos(tilt) * 60.0f) * fight.mSize;
					fight.mBlurUntil = fight.mTicks + 1;
					for (int k = 0; k < 40; ++k)
					{
						// Each hand draws a thin arc behind it, a third of the way around. The far side goes behind him
						const float angle = (float)fight.mTicks * 0.55f - (float)(k % 20) * PI / 30.0f + (float)(k / 20) * PI;
						const Vec2f reach = Vec2f(std::cos(angle) * 80.0f, std::sin(angle) * 15.0f) * fight.mSize;
						const Vec2f place = hub + Vec2f(reach.x * std::cos(tilt) - reach.y * std::sin(tilt), reach.x * std::sin(tilt) + reach.y * std::cos(tilt));
						const Vec2f size = Vec2f(3.0f + std::fabs(std::sin(angle)) * 8.0f, 2.0f) * fight.mSize;
						drawGlow(place - size * 0.5f, size, Color(1.0f, 1.0f, 1.0f, 0.9f - (float)(k % 20) * 0.04f), (std::sin(angle) > 0.0f) ? 1 : -6);
					}
					if (fight.mTicks % 7 == 0)
						playSound(0x5f);
				}

				void doHelicopter()
				{
					// Turns the other way than the hat
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("WAWACOPTER! BRRRRRRR!"))
						fight.mRounds = 1 + stage.mMood;
					if (fight.mPart == 0)
					{
						// Up and after them, with garlic on board
						const float height = std::min((float)fight.mPartTicks * 2.6f, 104.0f);
						const float pull = clamp((stage.mThem.x - fight.mPosition.x) * 0.05f, -3.4f, 3.4f) * stage.mHaste;
						fight.mPosition.x = clamp(fight.mPosition.x + pull, stage.mLeft, stage.mRight);
						fight.mPosition.y = stage.mFloor - height + std::sin((float)fight.mTicks * 0.15f) * 8.0f;
						drawRotor(pull * 0.06f);
						put((uint8)(loot::DRILL0 + (gFight.mTicks / 2) % 3), at(0.0f, 86.0f), 0.0f, 1.7f);
						if (fight.mPartTicks > 45 && fight.mPartTicks % (24 - stage.mMood * 5) == 0)
						{
							Thing& thing = fling(props::THROWN_GARLIC, getMiddle(), getAim(getMiddle(), stage.mThem, 3.8f * stage.mHaste));
							thing.mSpin = 0.2f;
						}
						if (fight.mPartTicks > 110)
						{
							fight.mToRight = (fight.mPosition.x < stage.mMiddle);
							go(1);
						}
						return;
					}
					if (fight.mPart == 1)
					{
						// To the edge, nose down, and then right through where they are
						const float edge = fight.mToRight ? stage.mLeft + 14.0f : stage.mRight - 14.0f;
						const float low = std::min(stage.mThem.y + 40.0f, stage.mFloor - 4.0f);
						if (fight.mPartTicks < 34)
						{
							if (fight.mPartTicks == 1)
								shout("CHOP CHOP CHOP CHOP!", 60);
							fight.mPosition.x += clamp(edge - fight.mPosition.x, -9.0f, 9.0f);
							fight.mPosition.y += clamp(low - fight.mPosition.y, -3.2f, 3.2f);
							drawRotor(getWay() * (float)std::min(fight.mPartTicks, 20) * -0.012f);
							return;
						}
						fight.mPosition.x += getWay() * (8.0f + (float)stage.mMood * 1.2f) * stage.mHaste;
						fight.mPosition.y += clamp(low - fight.mPosition.y, -0.8f, 0.8f);
						drawRotor(getWay() * 0.42f);
						gLook.mIsDangerous = gLook.mHasTrail = true;
						if (fight.mToRight ? (fight.mPosition.x > stage.mRight) : (fight.mPosition.x < stage.mLeft))
						{
							fight.mPosition.x = fight.mToRight ? stage.mRight : stage.mLeft;
							fight.mToRight = !fight.mToRight;
							if (--fight.mRounds > 0)
								go(1);
							else
								go(2);
						}
						return;
					}
					if (fight.mPart == 2)
					{
						// High up above them...
						fight.mPosition.x = clamp(fight.mPosition.x + clamp((stage.mThem.x - fight.mPosition.x) * 0.14f, -9.0f, 9.0f), stage.mLeft, stage.mRight);
						fight.mPosition.y += clamp(stage.mFloor - 116.0f - fight.mPosition.y, -7.0f, 7.0f);
						drawRotor(0.0f);
						if (fight.mPartTicks > 32)
							go(3);
						return;
					}
					// ...and point first
					look(props::WAWARIO_ROCKET, PI, false);
					gLook.mIsDangerous = gLook.mHasTrail = true;
					put((uint8)(loot::DRILL0 + (gFight.mTicks / 2) % 3), getMiddle() + Vec2f(0.0f, 56.0f) * fight.mSize, PI, 1.7f);
					fight.mPosition.y += (fight.mPartTicks < 16) ? -1.5f : 13.0f;
					if (fight.mPosition.y > stage.mFloor)
					{
						fight.mPosition.y = stage.mFloor;
						thud(16);
						if (!gFight.mIsMidAir)
						{
							add(Thing::Kind::WAVE, fight.mPosition, Vec2f(-3.2f, 0.0f));
							add(Thing::Kind::WAVE, fight.mPosition, Vec2f(3.2f, 0.0f));
						}
						finish(gFight.mIsMidAir ? "HEY! WHO STOLE THE FLOOR?!" : "I DUG MYSELF A BED!");
					}
				}


				// ----- Carnival Night 1: a spinning top on a bouncing ball. He's all of that by himself, and there's a slot machine, too

				void doSlots()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("LET'S SEE WHAT I WON!"))
						fight.mWay = (float)dice(3);
					moveOnFloor(0.0f);
					static const uint8 SYMBOLS[3] = { props::THROWN_GARLIC, props::THROWN_COIN0, loot::BUMPER0 };
					const int won = (int)fight.mWay;
					if (fight.mTicks < 104)
					{
						look(props::WAWARIO_POINT);
						const Vec2f box = fight.mPosition + Vec2f(0.0f, -104.0f * fight.mSize);
						drawFrame(box - Vec2f(56.0f, 20.0f), Vec2f(112.0f, 40.0f));
						for (int k = 0; k < 3; ++k)
						{
							const bool turns = (fight.mTicks < 40 + k * 20);
							const int symbol = turns ? (fight.mTicks / 3 + k) % 3 : won;
							put(SYMBOLS[symbol], box + Vec2f((float)(k - 1) * 34.0f, turns ? (float)((fight.mTicks * 3 + k * 7) % 12) - 6.0f : 0.0f), 0.0f, (SYMBOLS[symbol] == loot::BUMPER0) ? 0.7f : 1.2f);
							if (fight.mTicks == 40 + k * 20)
								playSound(0x33);
						}
						if (fight.mTicks % 6 == 0 && fight.mTicks < 80)
							playSound(0xaa);
						return;
					}
					if (fight.mTicks == 104)
					{
						shout((won == 0) ? "JACKPOT! GARLIC FOR EVERYONE!" : (won == 1) ? "MONEY!! NO! COME BACK! THAT'S MINE!" : "MULTIBALL! WAWAWA!", 90);
						playSound(0xb9);
					}
					look((uint8)(((fight.mTicks / 7) & 1) ? props::WAWARIO_LAUGH0 : props::WAWARIO_LAUGH1), 0.0f, false);
					const int now = fight.mTicks - 104;
					if (now % 7 == 0 && now < 70 + stage.mMood * 21)
					{
						const float x = stage.mLeft + roll() * (stage.mRight - stage.mLeft);
						if (won == 0)
							drop(props::THROWN_GARLIC, (now % 21 == 0) ? stage.mThem.x : x, 1.3f);
						else if (won == 1)
							add(Thing::Kind::COIN, Vec2f(x, stage.mTop - 10.0f), Vec2f((roll() - 0.5f) * 2.0f, 1.0f));
						else if (now % 28 == 0)
						{
							Thing& thing = fling(loot::BUMPER0, getMiddle(), Vec2f((roll() < 0.5f ? -1.0f : 1.0f) * (3.0f + roll() * 2.0f), -4.0f), 0.8f, 0.16f);
							thing.mBounces = 7;
							thing.mSpin = 0.1f;
						}
					}
					if (won == 1 && fight.mTicks > 116)
						lookRunning(), runTo(stage.mMiddle + std::sin((float)fight.mTicks * 0.06f) * 130.0f, 6.0f);
					if (now > 120 + stage.mMood * 20)
						finish("THE HOUSE ALWAYS WINS! ...I'M THE HOUSE!", false);
				}

				void doSpinningTop()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("TWO BALLS! AND I'M ON BOTH!"))
						fight.mTarget = Vec2f(getWay() * 3.4f, 0.0f);
					const int length = 220 + stage.mMood * 40;
					// One under each foot, and they don't agree on where to go
					fight.mTarget.x += clamp((stage.mThem.x - fight.mPosition.x) * 0.002f, -0.12f, 0.12f) * stage.mHaste;
					fight.mTarget.x = clamp(fight.mTarget.x, -5.4f, 5.4f);
					fight.mPosition.x += fight.mTarget.x;
					if ((fight.mPosition.x < stage.mLeft && fight.mTarget.x < 0.0f) || (fight.mPosition.x > stage.mRight && fight.mTarget.x > 0.0f))
					{
						fight.mTarget.x = -fight.mTarget.x;
						playSound(0xaa);
						fight.mShake = 8;
					}
					const float hop = std::fabs(std::sin((float)fight.mTicks * 0.075f)) * 74.0f;
					fight.mPosition.y = getFloor(fight.mPosition.x) - hop - 30.0f;
					look(props::WAWARIO_WHIRL0 + (fight.mTicks / 3) % 3, std::sin((float)fight.mTicks * 0.2f) * 0.12f, false);
					for (int k = -1; k <= 1; k += 2)
					{
						const Vec2f ball = fight.mPosition + Vec2f((float)k * 18.0f, 14.0f) * fight.mSize;
						put(loot::BUMPER0, ball, (float)fight.mTicks * 0.1f * (float)k, 0.95f, false);
						touches(ball, 15.0f, 10.0f);
					}
					if (hop < 4.0f && fight.mTicks % 6 == 0)
						playSound(0xaa);
					if (fight.mTicks > length && hop < 14.0f)
					{
						fight.mPosition.y = getFloor(fight.mPosition.x);
						for (int k = -1; k <= 1; k += 2)
							fling(loot::BUMPER0, fight.mPosition - Vec2f(0.0f, 18.0f), Vec2f((float)k * 5.0f, -3.0f), 0.95f, 0.2f).mBounces = 3;
						finish("I LOST MY BALLS! BOTH OF THEM!");
					}
				}


				// ----- Carnival Night 2: electricity, and a magnet

				void doStatic()
				{
					// All that carpet
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("RUB RUB RUB! FEEL MY SOCKS!"))
						fight.mRounds = 3 + stage.mMood;
					const int charge = 56 - stage.mMood * 8;
					if (fight.mTicks < charge)
					{
						lookRunning();
						faceThem();
						moveOnFloor(((fight.mTicks / 4) & 1) ? 3.0f : -3.0f);
						if (fight.mTicks % 8 == 0)
						{
							playSound(0x45);
							addStars(fight.mPosition, 2);
						}
						return;
					}
					const int now = fight.mTicks - charge;
					const int beat = 40 - stage.mMood * 6;
					moveOnFloor(0.0f);
					look(props::WAWARIO_ZAP, 0.0f, false);
					gLook.mColor = ((fight.mTicks / 3) & 1) ? Color(1.0f, 1.0f, 0.55f) : Color::WHITE;
					gLook.mIsDangerous = true;
					for (int k = 0; k < 2; ++k)
						put((uint8)(loot::BOLT0 + ((fight.mTicks / 3 + k) & 1)), at(k ? 60.0f : -60.0f, 110.0f), k ? 0.7f : -0.7f, 0.55f);
					if (now % beat == 1)
					{
						if (--fight.mRounds < 0)
						{
							shout("I CAN TASTE COLORS! THEY'RE GARLIC!", 90);
							addPuffs(getMiddle(), 6);
							thud(8);
							enter(Move::BONKS);
							return;
						}
						shout("ZAP!", 24);
						// Where they are, and where they'd like to run
						strike(loot::BOLT0, stage.mThem.x);
						const float offset = (roll() < 0.5f) ? -76.0f : 76.0f;
						strike(loot::BOLT0, clamp(stage.mThem.x + offset, stage.mLeft, stage.mRight), 10);
						if (stage.mMood > 0)
							strike(loot::BOLT0, clamp(stage.mThem.x - offset * 1.5f, stage.mLeft, stage.mRight), 18);
					}
				}

				void doMagnet()
				{
					// Pulls everything over here, and then there's his other hand
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("COME TO WAWA! AND BRING YOUR MONEY!"))
						fight.mRounds = 2 + stage.mMood;
					faceThem();
					moveOnFloor(0.0f);
					const float distance = std::fabs(stage.mThem.x - fight.mPosition.x);
					if (fight.mPart == 0)
					{
						look(props::WAWARIO_HOLD);
						put(props::GEAR_MAGNET, at(66.0f, 50.0f), 0.0f, 1.1f + 0.1f * std::sin((float)fight.mTicks * 0.7f), true, !fight.mToRight);
						EmulatorInterface& emulator = EmulatorInterface::instance();
						if (fight.mTicks > 20 && emulator.readMemory8(0xffffb005) == 0x02)
						{
							const int pull = ((stage.mThem.x < fight.mPosition.x) ? 1 : -1) * (13 + stage.mMood * 2);
							const uint32 speed = isOnGround() ? 0xffffb01c : 0xffffb018;
							emulator.writeMemory16(speed, (uint16)((int16)emulator.readMemory16(speed) + pull));
						}
						for (int k = 0; k < 3; ++k)
						{
							const float way = std::fmod((float)(fight.mTicks * 5 + k * 40), 120.0f);
							drawLight(at(96.0f + 120.0f - way, 50.0f + std::sin(way * 0.1f + (float)k) * 16.0f), 3.0f, Color(1.0f, 0.4f, 0.35f, 0.7f));
						}
						if (fight.mTicks % 14 == 0)
							playSound(0x5f);
						if (fight.mTicks % (50 - stage.mMood * 8) == 0)
							fling(loot::SPIKE_BALL, Vec2f(fight.mToRight ? stage.mRight + 40.0f : stage.mLeft - 40.0f, fight.mPosition.y - 16.0f - roll() * 60.0f), Vec2f(-getWay() * 4.2f * stage.mHaste, 0.0f), 0.65f).mSpin = 0.1f;
						if (distance < 70.0f && fight.mPartTicks > 40)
							go(1);
						else if (fight.mPartTicks > 190)
							finish("...MY WATCH IS STUCK TO IT.");
						return;
					}
					look((fight.mPartTicks < 12) ? props::WAWARIO_UPPER0 : props::WAWARIO_UPPER1);
					if (fight.mPartTicks == 1)
						shout("GOTCHA! PAWNCH!", 40);
					if (fight.mPartTicks == 12)
						playSound(0xb4);
					if (fight.mPartTicks >= 12 && fight.mPartTicks < 24)
						touches(at(34.0f, 50.0f), 26.0f, 34.0f);
					if (fight.mPartTicks > 46)
					{
						if (--fight.mRounds > 0)
							go(0);
						else
							finish("I PUNCHED THE MAGNET. OW.");
					}
				}


				// ----- Flying Battery: missiles, a claw and a light that hurts

				void doMissiles()
				{
					// He's drawn a face on every single one
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("GO, MY CHILDREN! FLY! EXPLODE!"))
						fight.mRounds = 4 + stage.mMood * 2;
					faceThem();
					moveOnFloor(0.0f);
					const int beat = 34 - stage.mMood * 6;
					const int now = fight.mTicks % beat;
					look((now < beat - 10) ? props::WAWARIO_CARRY0 : props::WAWARIO_SLAM1);
					if (now < beat - 10 && fight.mRounds > 0)
						put(loot::MISSILE, at(0.0f, 96.0f), 0.0f, 1.0f, true, !fight.mToRight);
					if (now == beat - 10 && fight.mRounds > 0)
					{
						--fight.mRounds;
						playSound(0x4e);
						Thing& thing = fling(loot::MISSILE, at(30.0f, 70.0f), Vec2f(getWay() * 2.5f, -1.0f - roll() * 2.5f), 1.0f);
						thing.mHoming = 0.13f * stage.mHaste;
						thing.mBreaks = thing.mPointsAhead = true;
						thing.mStays = 170;
					}
					if (fight.mRounds <= 0 && fight.mTicks % 60 == 0)
						finish("THEY GROW UP SO FAST. SNIFF.");
				}

				void doClaw()
				{
					// Hangs from his own machine and swings, with a grip like a washing-up glove
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I'M THE PRIZE! TRY AND WIN ME!"))
						fight.mRounds = 2 + stage.mMood;
					const Vec2f hook(stage.mMiddle, stage.mTop - 26.0f);
					const float length = stage.mFloor - hook.y - 104.0f * fight.mSize;
					if (fight.mPart == 0)
					{
						look(props::WAWARIO_ROCKET);
						fight.mPosition += Vec2f(clamp(hook.x - fight.mPosition.x, -7.0f, 7.0f), -5.0f);
						gLook.mIsSafe = true;
						if (fight.mPartTicks > 34)
							go(1);
						return;
					}
					// The further out, the later it comes back
					const float swing = std::sin((float)fight.mPartTicks * 0.052f * stage.mHaste) * std::min((float)fight.mPartTicks / 60.0f, 1.0f) * 1.12f;
					const Vec2f direction(std::sin(swing), std::cos(swing));
					for (float way = 0.0f; way < length; way += 13.0f)
						put(loot::LINK, hook + direction * way, -swing, 1.0f / fight.mSize, false);
					const Vec2f grip = hook + direction * length;
					put(loot::CLAW, grip - direction * 14.0f, -swing, 1.3f, false);
					fight.mPosition = grip + Vec2f(direction.x * 60.0f, direction.y * 60.0f + 34.0f) * fight.mSize;
					look(props::WAWARIO_HANG, -swing, false);
					gLook.mHasTrail = (std::fabs(swing) < 0.7f);
					if (fight.mPartTicks % 60 == 30)
						playSound(0x5f);
					if (fight.mPartTicks % (46 - stage.mMood * 8) == 0)
						fling(loot::SPIKE_BALL, getMiddle(), Vec2f(direction.x * 2.0f, 1.0f), 0.65f, 0.18f).mBounces = 1;
					if (fight.mPartTicks > 230 + stage.mMood * 40)
					{
						fight.mSpeed = Vec2f(0.0f, 3.0f);
						shout("MY FINGERS ARE SWEATYYYY!", 60);
						fight.mRounds = 1;
						enter(Move::SLAMS);
					}
				}

				void doLaserEyes()
				{
					// He stared at that lamp for too long
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I STARED INTO THE LASER! NOW IT'S IN ME!"))
						fight.mRounds = 2 + stage.mMood;
					const int warns = 40 - stage.mMood * 6;
					const int length = warns + 74;
					moveOnFloor(0.0f);
					const int now = (fight.mTicks - 1) % length;
					if (now == 0)
						faceThem();
					look((now < warns) ? props::WAWARIO_FLEX : props::WAWARIO_SHOUT1);
					const Vec2f eyes = at(12.0f, 56.0f);
					const float share = saturate((float)(now - warns) / 70.0f);
					// Every other time it comes from above
					const bool comesDown = (((fight.mTicks - 1) / length) & 1) != 0;
					const float from = comesDown ? -0.7f : 0.95f, to = comesDown ? 0.95f : -0.35f;
					const float turned = from + (to - from) * share;
					const float angle = fight.mToRight ? turned : PI - turned;
					shine(eyes, angle, 460.0f, now >= warns, (now >= warns) ? Color(1.0f, 0.25f, 0.2f, 0.9f) : Color(1.0f, 0.6f, 0.5f, 0.7f));
					if (now == warns)
						thud(8);
					if (now > warns && now % 6 == 0)
						playSound(0x4e);
					if (now == length - 1 && --fight.mRounds <= 0)
						finish("I CAN SMELL MY EYES!");
				}


				// ----- Ice Cap 1: a ball that bounces and lets it snow

				void doSnowball()
				{
					// It started small. He's inside, somewhere
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("A SNOWBALL! AND I'M ITS BRAIN!"))
					{
						fight.mWay = 0.5f;
						fight.mRounds = 3 + stage.mMood;
						fight.mTarget = Vec2f(getWay() * 3.0f, 0.0f);
					}
					const float radius = 26.0f * fight.mWay;
					if (fight.mPart == 0)
					{
						fight.mWay = std::min(fight.mWay + 0.006f, 1.9f);
						fight.mTarget.x += getWay() * 0.09f;
						fight.mTarget.x = clamp(fight.mTarget.x, -6.6f * stage.mHaste, 6.6f * stage.mHaste);
						fight.mPosition.x += fight.mTarget.x;
						fight.mTarget.y += 0.24f;
						fight.mPosition.y += fight.mTarget.y;
						const float floor = getFloor(fight.mPosition.x);
						if (fight.mPosition.y > floor)
						{
							fight.mPosition.y = floor;
							fight.mTarget.y = -3.0f - 1.6f * roll();
							playSound(0x5d);
							fight.mShake = std::max(fight.mShake, (int)(fight.mWay * 5.0f));
						}
						const Vec2f ball = fight.mPosition - Vec2f(0.0f, radius);
						put(props::GEAR_SNOWBALL, ball, (float)fight.mTicks * 0.09f * getWay() * 1.4f, fight.mWay / fight.mSize, false);
						look(props::WAWARIO_ZAP, (float)fight.mTicks * 0.126f * getWay(), false);
						fight.mPosition.y = ball.y + 34.0f * fight.mSize;		// He turns with it
						gLook.mIsDangerous = true;
						touches(ball, radius * 0.72f / fight.mSize, radius * 0.7f / fight.mSize);
						if (fight.mToRight ? (fight.mPosition.x > stage.mRight - radius * 0.5f) : (fight.mPosition.x < stage.mLeft + radius * 0.5f))
						{
							fight.mToRight = !fight.mToRight;
							thud((int)(fight.mWay * 10.0f));
							addPuffs(ball, 4);
							for (int k = 0; k < 1 + stage.mMood; ++k)
								drop(loot::SNOW, stage.mLeft + roll() * (stage.mRight - stage.mLeft), 1.0f);
							if (--fight.mRounds <= 0)
							{
								// It didn't survive that one
								for (int k = 0; k < 7; ++k)
									fling(loot::SNOW, ball, Vec2f(((float)k - 3.0f) * 1.5f, -3.0f - 2.5f * roll()), 1.0f, 0.2f).mBreaks = true;
								fight.mPosition.y = getFloor(fight.mPosition.x);
								finish("BRAIN FREEZE! I DIDN'T KNOW I HAD ONE!");
								return;
							}
						}
						fight.mPosition.y -= 34.0f * fight.mSize - radius;		// And back to where the ball stands
					}
				}

				void doSnowballFight()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("SNOWBALL FIGHT! NO TEACHERS!"))
						fight.mRounds = 9 + stage.mMood * 5;
					faceThem();
					moveOnFloor(clamp(((stage.mThem.x > stage.mMiddle) ? stage.mLeft + 30.0f : stage.mRight - 30.0f) - fight.mPosition.x, -5.0f, 5.0f));
					if (fight.mTicks < 36)
					{
						look(((fight.mTicks / 5) & 1) ? props::WAWARIO_SLAM1 : props::WAWARIO_GRAB1);
						return;
					}
					const int beat = 11 - stage.mMood * 2;
					look(((fight.mTicks / beat) & 1) ? props::WAWARIO_JUGGLE0 : props::WAWARIO_JUGGLE1);
					if (fight.mTicks % beat == 0 && fight.mRounds > 0)
					{
						--fight.mRounds;
						playSound(0x5f);
						const Vec2f hand = at(36.0f, 74.0f);
						const Vec2f aim = stage.mThem + Vec2f((roll() - 0.5f) * 120.0f, 0.0f);
						fling(loot::SNOW, hand, getThrow(hand, aim, 44.0f - 4.0f * (float)stage.mMood, 0.16f), 1.0f, 0.16f).mBreaks = true;
					}
					if (fight.mRounds == 0 && fight.mTicks % 40 == 0)
						finish("MY HAND FELL ASLEEP. IN THE SNOW.");
				}


				// ----- Ice Cap 2: blows until everything's frozen, him first

				void doIceSkates()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("LADIES AND GENTLEMEN: ME! ON ICE!"))
					{
						fight.mRounds = 3 + stage.mMood;
						fight.mTarget.x = 0.0f;
					}
					const float way = getWay();
					if (fight.mPart == 0)
					{
						fight.mTarget.x = clamp(fight.mTarget.x + way * 0.32f, -9.0f * stage.mHaste, 9.0f * stage.mHaste);
						moveOnFloor(fight.mTarget.x);
						look(props::WAWARIO_SKATE0);
						gLook.mHasTrail = true;
						if (fight.mTicks % 5 == 0)
						{
							addPuffs(fight.mPosition, 1);
							playSound(0x5f);
						}
						const bool passed = (fight.mPosition.x - stage.mMiddle) * way > 0.0f;
						if (passed && fight.mRounds % 2 == 0)
						{
							go(1);		// The big jump
							fight.mTarget.y = -7.4f;
							playSound(0x62);
							shout("DOUBLE WAWA AXEL!", 50);
							return;
						}
						if (fight.mToRight ? (fight.mPosition.x > stage.mRight) : (fight.mPosition.x < stage.mLeft))
						{
							fight.mToRight = !fight.mToRight;
							fight.mTarget.x *= 0.2f;
							if (--fight.mRounds <= 0)
								go(2);
						}
						return;
					}
					if (fight.mPart == 1)
					{
						look(props::WAWARIO_WHIRL0 + (fight.mTicks / 2) % 3, 0.0f, false);
						gLook.mIsDangerous = true;
						fight.mTarget.y += 0.26f;
						fight.mPosition += Vec2f(fight.mTarget.x * 0.45f, fight.mTarget.y);
						fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
						if (fight.mPartTicks % (10 - stage.mMood * 2) == 0)
						{
							const float angle = (float)fight.mPartTicks * 0.35f;
							Thing& thing = fling(loot::ICE, getMiddle(), Vec2f(std::cos(angle), std::sin(angle)) * 4.4f, 1.0f);
							thing.mPointsAhead = true;
							playSound(0x4e);
						}
						if (fight.mTarget.y > 0.0f && fight.mPosition.y > getFloor(fight.mPosition.x))
						{
							fight.mPosition.y = getFloor(fight.mPosition.x);
							thud(10);
							if (--fight.mRounds <= 0)
								go(2);
							else
								go(0);
						}
						return;
					}
					// A bow. He's earned it
					look(props::WAWARIO_SKATE1);
					moveOnFloor(way * std::max(5.0f - (float)fight.mPartTicks * 0.1f, 0.0f));
					fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
					if (fight.mPartTicks == 1)
						shout("TEN POINTS! TEN! ELEVEN!", 60);
					if (fight.mPartTicks > 50)
						finish("THERE'S ICE WHERE NO ICE SHOULD BE!");
				}

				void doIceBreath()
				{
					// Mint garlic
					Fight& fight = gFight;
					const Stage stage = getStage();
					begins("MINT GARLIC! SO FRESH!");
					moveOnFloor(0.0f);
					if (fight.mTicks < 44)
					{
						faceThem();
						look(((fight.mTicks / 6) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_GRAB1);
						return;
					}
					look(props::WAWARIO_BREATH);
					const int now = fight.mTicks - 44;
					const Vec2f mouth = at(26.0f, 44.0f);
					if (now % 4 == 0)
					{
						Thing& thing = fling(loot::ICE, mouth, Vec2f(getWay() * (5.0f + roll() * 2.5f), (roll() - 0.62f) * 5.4f) * stage.mHaste, 0.9f, 0.06f);
						thing.mPointsAhead = true;
						thing.mStays = 60;
						add(Thing::Kind::PUFF, mouth, Vec2f(getWay() * 7.0f, (roll() - 0.5f) * 4.0f));
						playSound(0x4e);
					}
					if (now % 24 == 0)
						drop(loot::CRYSTAL, stage.mThem.x, 1.0f);
					if (now > 90 + stage.mMood * 24)
						finish("MY MOUSTACHE BROKE OFF! ...IT'S BACK.");
				}


				// ----- Launch Base 1: twin hammers

				void drawHammers(float turn, float reach)
				{
					// They turn with him: nearer to us, further away
					for (int k = 0; k < 2; ++k)
					{
						const float angle = turn + (float)k * PI;
						const Vec2f hand = gFight.mPosition + Vec2f(std::cos(angle) * reach, -60.0f) * gFight.mSize;
						put(props::GEAR_HAMMER, hand, std::cos(angle) * PI * 0.5f, 1.0f, std::sin(angle) > 0.0f);
						if (std::fabs(std::cos(angle)) > 0.35f)
							touches(hand + Vec2f(std::cos(angle) * 38.0f, 0.0f) * gFight.mSize, 16.0f, 12.0f);
					}
				}

				void doHammerWhirl()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("TWIN HAMMERS! THIS ONE'S BERT, THAT ONE'S BERTA!"))
						fight.mTarget = Vec2f();
					const int length = 190 + stage.mMood * 40;
					const float pace = std::min((float)fight.mTicks / 50.0f, 1.0f);
					fight.mWay += 0.10f + 0.36f * pace;
					look(props::WAWARIO_WHIRL0 + ((int)(fight.mWay * 0.955f) % 3), 0.0f, false);
					if (fight.mTicks > 44)
					{
						const float wanted = clamp((stage.mThem.x - fight.mPosition.x) * 0.06f, -4.2f, 4.2f) * stage.mHaste;
						fight.mTarget.x += clamp(wanted - fight.mTarget.x, -0.13f, 0.13f);
						moveOnFloor(fight.mTarget.x);
						fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
						if (stage.mMood > 0)
							fight.mPosition.y -= std::fabs(std::sin((float)fight.mTicks * 0.05f)) * 30.0f;
					}
					drawHammers(fight.mWay, 60.0f);
					if (fight.mTicks % 7 == 0)
						playSound(0x5f);
					if (fight.mTicks > length)
					{
						// They let go of him
						for (int k = -1; k <= 1; k += 2)
						{
							Thing& thing = fling(props::GEAR_HAMMER, getMiddle(), Vec2f((float)k * 6.0f, -4.0f), 1.0f, 0.2f);
							thing.mSpin = 0.3f;
						}
						finish("BERT! BERTA! COME BACK!");
					}
				}

				void doHammerTime()
				{
					// Left, right, left, right, and forward all the while
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("HAMMER TIME! DON'T TOUCH THIS!"))
						fight.mRounds = 5 + stage.mMood * 2;
					const int beat = 24 - stage.mMood * 4;
					const int now = fight.mTicks % beat;
					const float swing = (now < beat / 2) ? -0.5f : -0.5f + 2.3f * saturate((float)(now - beat / 2) / 5.0f);
					if (now == 0)
						faceThem();
					if (now < beat / 2)
						moveOnFloor(getWay() * 3.6f * stage.mHaste);
					look((now < beat / 2) ? props::WAWARIO_SLAM0 : props::WAWARIO_SLAM1);
					put(props::GEAR_HAMMER, (now < beat / 2) ? at(0.0f, 88.0f) : at(24.0f, 50.0f), swing * getWay(), 1.2f);
					if (now == beat / 2 + 4)
					{
						const Vec2f head = at(64.0f, 10.0f);
						thud(12);
						addPuffs(head, 4);
						touches(head, 24.0f, 22.0f);
						if (fight.mRounds % 2 == 0)
							add(Thing::Kind::WAVE, head, Vec2f(getWay() * 3.8f, 0.0f));
						if (--fight.mRounds <= 0)
							finish("THE HAMMER'S STUCK. SO AM I.");
					}
				}


				// ----- Launch Base 2: a ball on each side of the ship, then the Big Arms

				void doJuggling()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I CAN JUGGLE! WAIT, THEY HAVE SPIKES!"))
						fight.mRounds = 5 + stage.mMood * 2;
					const int number = 3;
					faceThem();
					moveOnFloor(clamp((stage.mThem.x - fight.mPosition.x) * 0.02f, -1.6f, 1.6f));
					look(((fight.mTicks / 9) & 1) ? props::WAWARIO_JUGGLE0 : props::WAWARIO_JUGGLE1);
					const int beat = 40 - stage.mMood * 6;
					const float SIZE = 0.62f;
					for (int k = 0; k < number; ++k)
					{
						// High over his cap from one hand to the other, and then straight back in front of the belly
						const float phase = std::fmod((float)fight.mTicks * 0.017f * stage.mHaste + (float)k / (float)number, 1.0f);
						const bool isUp = (phase < 0.74f);
						const float way = isUp ? phase / 0.74f : (1.0f - phase) / 0.26f;
						const Vec2f ball = fight.mPosition + Vec2f(-46.0f + 92.0f * way, isUp ? -48.0f - std::sin(way * PI) * 92.0f : -48.0f + std::sin(way * PI) * 10.0f) * fight.mSize;
						const float comes = saturate((float)fight.mTicks / 20.0f);
						put(loot::SPIKE_BALL, ball, (float)fight.mTicks * 0.15f, SIZE * comes);
						// Only up there and at his hands: what's in front of the belly is none of anybody's business
						if (isUp && comes >= 1.0f)
							touches(ball, 11.0f, 11.0f);
					}
					if (fight.mTicks > 40 && fight.mTicks % beat == 0)
					{
						if (--fight.mRounds < 0)
						{
							finish("CATCHING THEM: BAD IDEA!");
							return;
						}
						playSound(0x5f);
						const Vec2f from = at(46.0f, 60.0f);
						Thing& thing = fling(loot::SPIKE_BALL, from, getThrow(from, stage.mThem, 46.0f, 0.18f), SIZE, 0.18f);
						thing.mBounces = 1;
						thing.mSpin = 0.2f;
					}
				}

				// The ship had a rack of iron balls, which fell down, rolled off and burst at the wall. He's found the rack
				void doBowling()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("BOWLING NIGHT! YOU'RE THE PIN!"))
					{
						fight.mRounds = 3 + stage.mMood;
						fight.mWay = (stage.mThem.x > stage.mMiddle) ? stage.mLeft + 6.0f : stage.mRight - 6.0f;
						fight.mCombo = 0;
					}
					const bool toRight = (fight.mWay < stage.mMiddle);
					if (fight.mPart == 0)
					{
						// To his lane, and a ball falls into his hand there
						if (!runTo(fight.mWay, 6.0f))
						{
							lookRunning();
							return;
						}
						fight.mToRight = toRight;
						go(1);
						return;
					}
					const Vec2f hand = at(46.0f, 48.0f), low = at(48.0f, 18.0f);
					const float angle = (float)fight.mTicks * 0.05f;
					if (fight.mPart == 1)
					{
						const int WAIT = 30 - stage.mMood * 5;
						look(props::WAWARIO_BOWL0);
						const float falls = saturate((float)fight.mPartTicks / 14.0f);
						put(loot::IRON_BALL, Vec2f(hand.x, hand.y - (1.0f - falls * falls) * 150.0f), 0.0f);
						if (fight.mPartTicks == 14)
							playSound(0x5d);
						if (fight.mPartTicks >= WAIT)
							go((fight.mRounds == 1) ? 4 : 2);
						return;
					}
					if (fight.mPart == 2)
					{
						// Three steps, and off it goes
						if (fight.mPartTicks < 14)
						{
							look(props::WAWARIO_BOWL0);
							moveOnFloor(getWay() * 3.4f);
							put(loot::IRON_BALL, hand);
							touches(hand, 14.0f, 14.0f);
							return;
						}
						look(props::WAWARIO_BOWL1);
						if (fight.mPartTicks == 14)
						{
							const int kind = fight.mCombo++ % 3;
							static const char* const LINES[3] = { "STRIIIIKE! ...NOT YET?", "THE BOUNCY ONE!", "THE SLOW ONE! IT GETS WORSE!" };
							shout(LINES[kind], 60);
							playSound(0x4d);
							thud(6);
							const float speed = ((kind == 0) ? 4.8f : (kind == 1) ? 3.9f : 0.9f) * stage.mHaste;
							const size_t before = gThings.size();
							addDanger(Thing::Kind::ROLLS, loot::IRON_BALL, low, Vec2f(getWay() * speed, (kind == 1) ? -5.6f : 0.0f), 1.0f);
							if (gThings.size() != before)
							{
								gThings.back().mBursts = true;
								gThings.back().mSpin = (kind == 2) ? getWay() * 0.0625f : 0.0f;		// As in the ship: faster and faster
							}
						}
						if (fight.mPartTicks > 58 - stage.mMood * 8)
						{
							--fight.mRounds;
							go(3);
						}
						return;
					}
					if (fight.mPart == 3)
					{
						runTo(fight.mWay, 5.0f);
						lookRunning();
						if (std::fabs(fight.mWay - fight.mPosition.x) < 6.0f)
						{
							fight.mToRight = toRight;
							go(1);
						}
						return;
					}
					// The last one doesn't come off his fingers
					if (fight.mPart == 4)
					{
						look(props::WAWARIO_BOWL0, std::sin((float)fight.mTicks * 1.5f) * 0.05f);
						put(loot::IRON_BALL, hand);
						if (fight.mPartTicks == 1)
							shout("MY FINGERS... THEY'RE STUCK...", 60);
						if (fight.mPartTicks > 34)
						{
							shout("WAWAWAWAWAAAAAA!!", 70);
							playSound(0x4d);
							go(5);
						}
						return;
					}
					const float speed = std::min(2.0f + (float)fight.mPartTicks * 0.16f, 7.6f) * stage.mHaste;
					moveOnFloor(getWay() * speed);
					gLook.mIsDangerous = true;
					gLook.mHasTrail = true;
					look(props::WAWARIO_CURL, getWay() * angle * 6.0f, false);
					const float turn = getWay() * angle * 6.0f;
					const Vec2f ball = getMiddle() + Vec2f(std::cos(turn), std::sin(turn)) * (24.0f * fight.mSize);
					put(loot::IRON_BALL, ball, turn);
					touches(ball, 13.0f, 13.0f);
					if (fight.mTicks % 4 == 0)
						addPuffs(fight.mPosition, 1);
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight - 8.0f) : (fight.mPosition.x < stage.mLeft + 8.0f))
					{
						thud(16);
						playSound(0x6e);
						addStars(ball, 8);
						finish("STRIKE! I HIT ME!");
					}
				}

				void doRocketFist()
				{
					// It's on a chain. It wasn't always
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("BIG ARM? BIGGER ARM!!"))
						fight.mRounds = 3 + stage.mMood;
					moveOnFloor(0.0f);
					const int warns = 30 - stage.mMood * 5;
					if (fight.mPart == 0)
					{
						faceThem();
						look(props::WAWARIO_HAY0);
						put(props::GEAR_BIGFIST, at(-46.0f, 66.0f), 0.0f, 1.2f, true, !fight.mToRight);
						if (fight.mPartTicks > warns)
						{
							fight.mWay = 0.0f;
							fight.mTarget = getAim(at(40.0f, 48.0f), stage.mThem, 1.0f);
							playSound(0xb4);
							shout("PAWNCH!", 30);
							go(1);
						}
						return;
					}
					look(props::WAWARIO_HAY1);
					const float reach = std::sin(std::min((float)fight.mPartTicks / 44.0f, 1.0f) * PI) * (330.0f + 40.0f * (float)stage.mMood);
					const Vec2f hand = at(40.0f, 48.0f);
					for (float way = 0.0f; way < reach; way += 13.0f)
						put(loot::LINK, hand + fight.mTarget * way, std::atan2(fight.mTarget.y, fight.mTarget.x) + PI * 0.5f, 1.0f / fight.mSize);
					const Vec2f fist = hand + fight.mTarget * reach;
					const float angle = std::atan2(fight.mTarget.y, fight.mTarget.x);
					put(props::GEAR_BIGFIST, fist, fight.mToRight ? angle : angle - PI, 1.2f, true, !fight.mToRight);
					touches(fist, 24.0f, 18.0f);
					if (fight.mPartTicks == 22)
						fight.mShake = 10;
					if (fight.mPartTicks > 48)
					{
						if (--fight.mRounds > 0)
							go(0);
						else
							finish("NOW MY ARM'S TOO LONG! HELP!");
					}
				}

				void doPileDriver()
				{
					// Grabs, goes up, comes down. That's all of the plan
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("HUGS! FREE HUGS!"))
						fight.mRounds = 2 + stage.mMood;
					if (fight.mPart == 0)
					{
						faceThem();
						look(((fight.mTicks / 5) & 1) ? props::WAWARIO_ZOMBIE0 : props::WAWARIO_ZOMBIE1);
						moveOnFloor(getWay() * std::min((float)fight.mPartTicks * 0.16f, 6.4f) * stage.mHaste);
						if (std::fabs(stage.mThem.x - fight.mPosition.x) < 46.0f || fight.mPartTicks > 90)
						{
							go(1);
							fight.mTarget = Vec2f(getWay() * 2.4f, -9.0f);
							playSound(0x62);
						}
						return;
					}
					look((fight.mTarget.y < 0.0f) ? props::WAWARIO_ROCKET : props::WAWARIO_STOMP);
					gLook.mIsDangerous = (fight.mTarget.y > 0.0f);
					gLook.mHasTrail = true;
					fight.mTarget.y += (fight.mTarget.y > 0.0f) ? 0.9f : 0.42f;
					fight.mPosition += fight.mTarget;
					fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
					const float floor = getFloor(fight.mPosition.x);
					if (fight.mTarget.y > 0.0f && fight.mPosition.y > floor)
					{
						fight.mPosition.y = floor;
						thud(18);
						addPuffs(fight.mPosition, 6);
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(-3.4f, 0.0f));
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(3.4f, 0.0f));
						if (--fight.mRounds > 0)
							go(0);
						else
							finish("NOBODY WANTS MY HUGS!");
					}
				}


				// ----- Mushroom Hill 1: the lumberjack and his tree

				void doTreeTower()
				{
					// He's on top of it, and he's cutting it down
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("THIS TREE'S IN MY WAY! I'M ON IT!"))
						fight.mRounds = 3 + stage.mMood / 2;
					const float slab = 34.0f;
					if (fight.mPart == 0)
					{
						look(props::WAWARIO_SLAM0);
						if (runTo(clamp(fight.mPosition.x, stage.mLeft + 40.0f, stage.mRight - 40.0f), 5.0f) && fight.mPartTicks > 26)
							go(1);
						faceThem();
						return;
					}
					// It grows as fast as he does
					const float grows = saturate((float)fight.mPartTicks / 30.0f);
					const int left = fight.mRounds;
					const int beat = 42 - stage.mMood * 8;
					const int now = (fight.mPart == 1) ? 0 : fight.mPartTicks % beat;
					const float sinks = (fight.mPart == 2 && now < 8) ? slab * (1.0f - (float)now / 8.0f) : 0.0f;
					const float height = ((fight.mPart == 1) ? grows : 1.0f) * slab * (float)left + ((fight.mPart == 2 && fight.mPartTicks >= beat) ? sinks : 0.0f);
					faceThem();
					fight.mPosition.y = stage.mFloor - height;
					for (int k = 0; k < left; ++k)
					{
						const Vec2f piece(fight.mPosition.x, stage.mFloor - height + slab * ((float)k + 0.5f));
						if (piece.y < stage.mFloor + 8.0f)
						{
							put(loot::LOG, piece, 0.0f, 1.0f / fight.mSize, false, (k & 1) != 0);
							touches(piece, 20.0f / fight.mSize, 8.0f / fight.mSize);
						}
					}
					const bool chops = (fight.mPart == 2 && now >= beat - 9);
					look(chops ? props::WAWARIO_SLAM1 : props::WAWARIO_SLAM0);
					put(loot::AXE, chops ? at(24.0f, 46.0f) : at(-2.0f, 86.0f), (chops ? 3.4f : 1.2f) * getWay(), 1.0f, true, fight.mToRight ? false : true);
					if (fight.mPart == 1)
					{
						if (fight.mPartTicks % 7 == 0)
							playSound(0x5d);
						if (fight.mPartTicks > 34)
							go(2);
						return;
					}
					if (now == beat - 1)
					{
						// The lowest one goes, and it goes far
						playSound(0xb4);
						fight.mShake = 8;
						Thing& thing = fling(loot::LOG, Vec2f(fight.mPosition.x, stage.mFloor - 14.0f), Vec2f(getWay() * 5.6f * stage.mHaste, 0.0f), 1.0f);
						thing.mStays = 200;
						thing.mSpin = 0.25f * getWay();
						if (stage.mMood > 0)
							fling(loot::LOG, Vec2f(fight.mPosition.x, stage.mFloor - 14.0f), Vec2f(getWay() * -5.0f, 0.0f), 1.0f).mSpin = -0.25f * getWay();
						if (--fight.mRounds <= 0)
						{
							fight.mPosition.y = stage.mFloor;
							finish("TIMBERRR! ...OH. THAT WAS ME.");
						}
					}
				}

				void doAxeThrow()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("IT COMES BACK! IT ALWAYS COMES BACK!"))
						fight.mRounds = 3 + stage.mMood;
					faceThem();
					moveOnFloor(clamp((stage.mThem.x - fight.mPosition.x) * 0.01f, -1.0f, 1.0f));
					const int beat = 62 - stage.mMood * 10;
					const int now = fight.mTicks % beat;
					look((now < 24) ? props::WAWARIO_HAY0 : (now < 40) ? props::WAWARIO_HAY1 : props::WAWARIO_POINT);
					if (now < 24)
						put(loot::AXE, at(-52.0f, 70.0f), 0.8f * getWay(), 1.0f, true, !fight.mToRight);
					if (now == 24)
					{
						playSound(0x5f);
						Thing& thing = fling(loot::AXE, at(40.0f, 50.0f), Vec2f(getWay() * 7.4f * stage.mHaste, ((fight.mRounds & 1) ? 0.45f : -0.5f)), 1.0f);
						thing.mTurnsBack = true;
						thing.mSpin = 0.42f * getWay();
						thing.mStays = 150;
						if (--fight.mRounds <= 0)
							go(1);
					}
					if (fight.mPart == 1 && fight.mPartTicks > 80)
						finish("...IT CAME BACK. RIGHT INTO MY BUTT.");
				}


				// ----- Mushroom Hill 2: the weather machine

				void doPoppins()
				{
					// With the umbrella, and with a cloud he's trained himself
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("TODAY'S WEATHER: BAD! FOR YOU!"))
						fight.mTarget = Vec2f(stage.mThem.x, stage.mTop + 34.0f);
					const int length = 270 + stage.mMood * 40;
					const float rises = saturate((float)fight.mTicks / 50.0f) * saturate((float)(length - fight.mTicks) / 40.0f);
					fight.mPosition.x = clamp(stage.mMiddle + std::sin((float)fight.mTicks * 0.024f * stage.mHaste) * (stage.mRight - stage.mLeft) * 0.42f, stage.mLeft, stage.mRight);
					fight.mPosition.y = stage.mFloor - rises * 74.0f - std::sin((float)fight.mTicks * 0.09f) * 9.0f * rises;
					fight.mToRight = std::cos((float)fight.mTicks * 0.024f * stage.mHaste) > 0.0f;
					look(props::WAWARIO_HANG, std::cos((float)fight.mTicks * 0.05f) * 0.18f);
					put(loot::DISH, at(0.0f, 98.0f), std::cos((float)fight.mTicks * 0.05f) * 0.18f - 2.4f, 1.5f);
					// It's a good boy
					fight.mTarget.x += clamp((stage.mThem.x - fight.mTarget.x) * 0.05f, -2.6f, 2.6f) * stage.mHaste;
					const Vec2f cloud(fight.mTarget.x, fight.mTarget.y + std::sin((float)fight.mTicks * 0.13f) * 3.0f);
					const int beat = 58 - stage.mMood * 9;
					const int now = fight.mTicks % beat;
					put(props::GEAR_CLOUD, cloud, 0.0f, ((now > beat - 14) ? 1.12f : 1.0f) / fight.mSize, true, false, (now > beat - 14 && (now & 2)) ? Color(1.6f, 1.6f, 1.2f) : Color::WHITE);
					if (now == beat - 14 && fight.mTicks > 60 && fight.mTicks < length - 30)
						strike(loot::BOLT0, fight.mTarget.x, -14);
					for (int k = 0; k < 5; ++k)
					{
						// And rain, which is only wet
						const float way = std::fmod((float)(fight.mTicks * 7 + k * 53), stage.mFloor - cloud.y);
						drawRain(Vec2f(cloud.x - 26.0f + (float)k * 13.0f, cloud.y + way));
					}
					if (fight.mTicks > length)
						finish("AND NOW: SPORTS. I LOST.");
				}

				void doWindyRun()
				{
					// He's the wind, he says. There are leaves in it, and trunks
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("STORM WARNING! IT'S ME! I'M THE STORM!"))
						fight.mRounds = 3 + stage.mMood;
					const int beat = 74 - stage.mMood * 10;
					const int now = fight.mPartTicks % beat;
					look(props::WAWARIO_SPIN0 + (fight.mTicks & 3), 0.0f, false);
					gLook.mHasTrail = true;
					gLook.mIsDangerous = true;
					const float side = fight.mToRight ? stage.mRight : stage.mLeft;
					if (now < 26)
						moveOnFloor(0.0f);
					else
						moveOnFloor(clamp(side - fight.mPosition.x, -8.6f, 8.6f) * stage.mHaste);
					// It pushes whoever's in the way
					EmulatorInterface& emulator = EmulatorInterface::instance();
					if (emulator.readMemory8(0xffffb005) == 0x02 && now >= 26)
					{
						const uint32 speed = isOnGround() ? 0xffffb01c : 0xffffb018;
						emulator.writeMemory16(speed, (uint16)((int16)emulator.readMemory16(speed) + (int)(getWay() * 14.0f)));
					}
					if (now % 9 == 0)
					{
						playSound(0x5f);
						add(Thing::Kind::PUFF, Vec2f(fight.mToRight ? stage.mLeft : stage.mRight, stage.mFloor - roll() * 110.0f), Vec2f(getWay() * 13.0f, 0.0f));
					}
					if (now == 40)
						addDanger(Thing::Kind::ROLLS, loot::LOG, Vec2f(fight.mToRight ? stage.mLeft - 60.0f : stage.mRight + 60.0f, stage.mFloor - 70.0f), Vec2f(getWay() * 6.0f, 0.0f), 1.0f);
					if (now == beat - 1)
					{
						fight.mToRight = !fight.mToRight;
						if (--fight.mRounds <= 0)
							finish("THE STORM'S OVER. THE STORM'S DIZZY.");
					}
				}


				// ----- Sandopolis 2: the golem, and all those ghosts

				void doMummy()
				{
					// Toilet paper. Eleven rolls. He walks like one, too, until he remembers that he's fast
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I AM THE MUMMY! WHERE'S MY MUMMY?"))
						fight.mRounds = 3 + stage.mMood;
					const int beat = 92 - stage.mMood * 14;
					const int now = fight.mPartTicks % beat;
					if (now < 6)
						faceThem();
					look(((fight.mTicks / ((now < beat - 26) ? 14 : 2)) & 1) ? props::WAWARIO_ZOMBIE0 : props::WAWARIO_ZOMBIE1);
					gLook.mColor = Color(1.25f, 1.2f, 1.05f);
					// The strips: around his belly, and one that's come loose
					for (int k = 0; k < 4; ++k)
						drawStrip(fight.mPosition + Vec2f(-17.0f, -16.0f - 11.0f * (float)k + ((k & 1) ? 2.0f : 0.0f)) * fight.mSize, 34.0f * fight.mSize, 4.0f * fight.mSize);
					for (int k = 0; k < 6; ++k)
						drawStrip(at(-20.0f - 7.0f * (float)k, 26.0f + std::sin((float)fight.mTicks * 0.25f + (float)k * 0.8f) * 4.0f), 7.0f, 4.0f);
					if (now < beat - 26)
						moveOnFloor(getWay() * 0.7f);
					else
					{
						moveOnFloor(getWay() * 11.0f * stage.mHaste);
						gLook.mHasTrail = true;
						gLook.mIsDangerous = true;
						if (now % 4 == 0)
							playSound(0x5f);
					}
					fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
					if (now == 20 || now == 44)
					{
						playSound(0x5f);
						Thing& thing = fling(props::GEAR_PAPER, at(56.0f, 60.0f), getThrow(at(56.0f, 60.0f), stage.mThem, 40.0f, 0.16f), 0.8f, 0.16f);
						thing.mSpin = 0.25f;
						thing.mBounces = 2;
						thing.mBreaks = true;
					}
					if (now == beat - 1 && --fight.mRounds <= 0)
						finish("I'M ALL UNROLLED. DON'T LOOK.");
				}

				void doGhosts()
				{
					// He's under one of the sheets. It's the one with the feet
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("BOO! I MEAN: WAWOOOO!"))
						fight.mRounds = 3 + stage.mMood;
					const int beat = 96 - stage.mMood * 12;
					const int now = fight.mPartTicks % beat;
					if (now == 1)
					{
						fight.mWay = roll() * 6.28f;
						gearsounds::play(Sound::PRANK);
					}
					const float shown = saturate((float)(now - 18) / 14.0f) * saturate((float)(beat - now) / 12.0f);
					const float closer = (now < 44) ? 104.0f : 104.0f - (float)(now - 44) * 2.3f * stage.mHaste;
					for (int k = 0; k < 4; ++k)
					{
						const float angle = fight.mWay + (float)now * 0.03f + (float)k * PI * 0.5f;
						Vec2f place = stage.mThem + Vec2f(std::cos(angle), std::sin(angle) * 0.6f) * std::max(closer, -30.0f);
						place.y = std::min(place.y + 34.0f, getFloor(place.x) - 6.0f);
						if (k == 0)
						{
							fight.mPosition = place;
							faceThem();
							look(((now / 8) & 1) ? props::WAWARIO_ZOMBIE0 : props::WAWARIO_ZOMBIE1);
							gLook.mColor = Color(0.95f, 0.95f, 1.2f, shown);
							gLook.mIsSafe = (shown < 0.6f);
						}
						else
						{
							put((uint8)(((now / 8) & 1) ? props::WAWARIO_ZOMBIE1 : props::WAWARIO_ZOMBIE0), place, 0.0f, 1.0f, true, place.x > stage.mThem.x, Color(0.6f, 0.65f, 1.1f, shown * 0.55f));
							if (shown > 0.9f && std::fabs(stage.mThem.x - place.x) < 14.0f && std::fabs(stage.mThem.y - place.y + 34.0f) < 24.0f)
								hurt(place.x);
						}
					}
					if (now == beat - 1 && --fight.mRounds <= 0)
					{
						fight.mPosition.y = getFloor(fight.mPosition.x);
						finish("AAAH! A GHOST! ...THAT'S A MIRROR.");
					}
				}


				// ----- Lava Reef 1: hands that come out of the hot stuff

				void doHotPotato()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("HOT! HOT! HOT! WHY AM I HOLDING IT?!"))
						fight.mRounds = 5 + stage.mMood * 2;
					// He runs around with it, and wherever it drips it burns
					const int beat = 40 - stage.mMood * 6;
					const int now = fight.mTicks % beat;
					if (fight.mPosition.x > stage.mRight - 20.0f)
						fight.mToRight = false;
					else if (fight.mPosition.x < stage.mLeft + 20.0f)
						fight.mToRight = true;
					moveOnFloor(getWay() * 4.6f * stage.mHaste);
					look(((fight.mTicks / 4) & 1) ? props::WAWARIO_JUGGLE0 : props::WAWARIO_JUGGLE1);
					const float hop = std::fabs(std::sin((float)fight.mTicks * 0.26f)) * 26.0f;
					const Vec2f ball = fight.mPosition + Vec2f((((fight.mTicks / 12) & 1) ? 26.0f : -26.0f) * std::cos((float)fight.mTicks * 0.26f), -84.0f - hop) * fight.mSize;
					put((uint8)(loot::BURST1 + ((fight.mTicks / 3) & 1)), ball, (float)fight.mTicks * 0.12f, 1.1f);
					touches(ball, 14.0f, 12.0f);
					if (now % 13 == 0)
						addDanger(Thing::Kind::FIRE, loot::FIRE0, fight.mPosition, Vec2f(), 0.8f);
					if (now == beat - 1)
					{
						playSound(0x4e);
						Thing& thing = fling(loot::FIREBALL, ball, getThrow(ball, stage.mThem, 48.0f, 0.17f), 1.2f, 0.17f);
						thing.mBursts = true;
						thing.mPointsAhead = true;
						if (--fight.mRounds <= 0)
							finish("MY HANDS ARE TOAST! GARLIC TOAST!");
					}
				}

				void doBigHands()
				{
					// From below, first the one, then the other
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("GIVE ME A HAND! NO, TWO!"))
						fight.mRounds = 4 + stage.mMood * 2;
					moveOnFloor(0.0f);
					const int beat = 58 - stage.mMood * 9;
					const int now = fight.mPartTicks % beat;
					look((now < 34) ? props::WAWARIO_SLAM1 : props::WAWARIO_LAUGH1);
					if (now == 1)
					{
						fight.mTarget.x = clamp(stage.mThem.x, stage.mLeft, stage.mRight);
						fight.mWay = getFloor(fight.mTarget.x);
						playSound(0x5f);
					}
					if (now < 26)
						fight.mTarget.x += clamp(clamp(stage.mThem.x, stage.mLeft, stage.mRight) - fight.mTarget.x, -1.8f, 1.8f);
					const float comes = (now < 26) ? 0.0f : std::sin(saturate((float)(now - 26) / (float)(beat - 26)) * PI);
					if (now < 26)
						addPuffs(Vec2f(fight.mTarget.x + (roll() - 0.5f) * 30.0f, fight.mWay), (now % 5 == 0) ? 1 : 0);
					if (now == 26)
						thud(10);
					const Vec2f fist(fight.mTarget.x, fight.mWay + 34.0f - comes * 74.0f);
					if (comes > 0.0f)
					{
						put(props::GEAR_BIGFIST, fist, -PI * 0.5f, 1.2f / fight.mSize, false, false, Color(1.3f, 0.75f, 0.6f));
						if (comes > 0.25f)
							touches(fist, 17.0f / fight.mSize, 20.0f / fight.mSize);
					}
					if (now == beat - 1 && --fight.mRounds <= 0)
						finish("MY ARMS ARE DOWN THERE. SOMEWHERE.");
				}


				// ----- Lava Reef's end: only a few boulders above the lava, and spikes with a mind of their own

				void doLavaSurf()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("LAVA SURFING! WHAT COULD GO WRONG?"))
						fight.mRounds = 3 + stage.mMood;
					fight.mPosition.x += getWay() * (4.8f + 0.6f * (float)stage.mMood) * stage.mHaste;
					const float hop = std::fabs(std::sin((float)fight.mTicks * 0.07f)) * 58.0f;
					fight.mPosition.y = stage.mFloor - hop - 34.0f;
					look(((fight.mTicks / 8) & 1) ? props::WAWARIO_SURF0 : props::WAWARIO_SURF1);
					const Vec2f stone = fight.mPosition + Vec2f(0.0f, 18.0f * fight.mSize);
					put(loot::ROCK, stone, (float)fight.mTicks * 0.14f * getWay(), 1.8f, false);
					touches(stone, 20.0f, 14.0f);
					if (fight.mTicks % (16 - stage.mMood * 3) == 0)
					{
						Thing& thing = fling((uint8)(loot::FIRE0 + dice(3)), stone, Vec2f(-getWay() * roll() * 3.0f, -4.5f - roll() * 2.0f), 0.8f, 0.2f);
						thing.mStays = 90;
						playSound(0x4e);
					}
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight) : (fight.mPosition.x < stage.mLeft))
					{
						fight.mToRight = !fight.mToRight;
						fight.mShake = 8;
						if (--fight.mRounds <= 0)
						{
							fight.mPosition.y = stage.mFloor;
							finish("IT WENT WRONG! IT WENT SO WRONG!");
						}
					}
				}

				void doVolcano()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I SAT ON IT! NOW IT'S ANGRY!"))
						fight.mRounds = 3 + stage.mMood;
					moveOnFloor(clamp(stage.mMiddle - fight.mPosition.x, -5.0f, 5.0f));
					const int beat = 60 - stage.mMood * 8;
					const int now = fight.mTicks % beat;
					look((now < 12) ? props::WAWARIO_STOMP : props::WAWARIO_FLEX);
					if (now == 4)
					{
						thud(16);
						const float first = stage.mThem.x;
						for (int k = -1; k <= 1; ++k)
						{
							const float x = first + (float)k * 92.0f;
							if (x > stage.mLeft && x < stage.mRight)
								strike(loot::FIRE0, x, std::abs(k) * 12);
						}
						if (--fight.mRounds <= 0)
							go(1);
					}
					if (fight.mPart == 1 && fight.mPartTicks > 70)
						finish("MY BUTT! IT'S ERUPTING!");
				}


				// ----- Sky Sanctuary: what's left of older fights, and somebody made of metal

				void doWreckingBall()
				{
					// Green hills, a ship, a ball on a chain. He's the ball
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I REMEMBER THIS ONE! I'M THE BALL!"))
						fight.mWay = 0.0f;
					const Vec2f hook(stage.mMiddle + std::sin((float)fight.mTicks * 0.012f) * 70.0f, stage.mTop + 6.0f);
					const float reach = std::min((float)fight.mTicks * 2.2f, stage.mFloor - hook.y - 30.0f);
					fight.mWay += 0.045f * stage.mHaste;
					const float swing = std::sin(fight.mWay) * std::min((float)fight.mTicks / 70.0f, 1.0f) * 1.25f;
					const Vec2f direction(std::sin(swing), std::cos(swing));
					for (float way = 0.0f; way < reach - 20.0f; way += 13.0f)
						put(loot::LINK, hook + direction * way, -swing, 1.0f / fight.mSize, false);
					fight.mPosition = hook + direction * reach + Vec2f(0.0f, 34.0f * fight.mSize);
					look(props::WAWARIO_CURL, (float)fight.mTicks * 0.10f, false);
					put((uint8)(loot::RED_BALL0 + ((fight.mTicks / 6) & 1)), hook + direction * (reach + 4.0f), -swing, 1.3f, false);
					gLook.mHasTrail = true;
					if (std::fabs(swing) > 1.15f && fight.mTicks % 5 == 0)
						playSound(0x5f);
					if (fight.mTicks > 270 + stage.mMood * 50)
					{
						fight.mTarget = Vec2f();
						fight.mSpeed = Vec2f(0.0f, 2.0f);
						fight.mRounds = 1;
						shout("THE CHAIN! WHO MADE THIS CHAIN?!", 60);
						enter(Move::SLAMS);
					}
				}

				void doLittleOnes()
				{
					// Seven of him go around him. They're very proud
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("MY SONS! ALL OF THEM CALLED WAWA!"))
						fight.mRounds = 7;
					faceThem();
					fight.mPosition.x = clamp(fight.mPosition.x + clamp((stage.mThem.x - fight.mPosition.x) * 0.03f, -2.0f, 2.0f) * stage.mHaste, stage.mLeft, stage.mRight);
					fight.mPosition.y = getFloor(fight.mPosition.x) - 20.0f - std::sin((float)fight.mTicks * 0.05f) * 16.0f - std::min((float)fight.mTicks, 30.0f);
					look(((fight.mTicks / 5) & 1) ? props::WAWARIO_FLAP0 : props::WAWARIO_FLAP1);
					const float distance = 30.0f + std::min((float)fight.mTicks, 40.0f) + std::sin((float)fight.mTicks * 0.04f) * 18.0f;
					for (int k = 0; k < fight.mRounds; ++k)
					{
						const float angle = (float)fight.mTicks * 0.065f * stage.mHaste + (float)k * 0.8976f;
						const Vec2f son = getMiddle() + Vec2f(std::cos(angle) * distance, std::sin(angle) * distance * 0.7f) * fight.mSize;
						put(((fight.mTicks / 4 + k) & 1) ? props::WAWARIO_RUN0 : props::WAWARIO_RUN2, son + Vec2f(0.0f, 14.0f), 0.0f, 0.42f, std::sin(angle) > 0.0f, std::sin(angle) > 0.0f);
						touches(son, 8.0f, 10.0f);
					}
					if (fight.mTicks > 70 && fight.mTicks % (36 - stage.mMood * 6) == 0)
					{
						if (--fight.mRounds < 0)
						{
							fight.mPosition.y = getFloor(fight.mPosition.x);
							finish("THEY MOVED OUT. I'M SO LONELY.");
							return;
						}
						const Vec2f from = getMiddle();
						Thing& thing = fling(props::WAWARIO_CURL, from + Vec2f(getWay() * 40.0f, 0.0f), getAim(from, stage.mThem, 5.2f * stage.mHaste), 0.42f);
						thing.mSpin = 0.3f;
						thing.mBreaks = true;
						playSound(0x5f);
					}
				}

				void drawBucket()
				{
					// It's a costume. It really is only a costume
					const float angle = gLook.mTurns ? 0.0f : gLook.mAngle;
					put(props::GEAR_BUCKET, getMiddle() + Vec2f(std::sin(angle) * 30.0f + (gLook.mTurns ? getWay() * 6.0f : 0.0f), -std::cos(angle) * 30.0f) * gFight.mSize, angle, 1.0f, true, !gFight.mToRight);
				}

				void doMetalDash()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I AM... WAWA SONIC! BEEP BOOP!"))
						fight.mRounds = 3 + stage.mMood * 2;
					const int charge = 34 - stage.mMood * 7;
					if (fight.mPart == 0)
					{
						moveOnFloor(0.0f);
						faceThem();
						look(props::WAWARIO_CURL, (float)fight.mPartTicks * 0.9f * getWay(), false);
						if (fight.mPartTicks % 9 == 1)
						{
							playSound(0xab);
							addPuffs(fight.mPosition, 2);
						}
						if (fight.mPartTicks > charge)
						{
							playSound(0xb6);
							fight.mTarget = Vec2f(getWay() * 12.0f * stage.mHaste, (fight.mRounds & 1) ? -5.6f : 0.0f);
							go(1);
						}
					}
					else
					{
						fight.mTarget.y += (fight.mTarget.y != 0.0f) ? 0.30f : 0.0f;
						fight.mPosition += fight.mTarget;
						const float floor = getFloor(fight.mPosition.x);
						if (fight.mPosition.y > floor || fight.mTarget.y == 0.0f)
						{
							fight.mPosition.y = floor;
							fight.mTarget.y = 0.0f;
						}
						look(props::WAWARIO_CURL, (float)fight.mPartTicks * 0.8f * getWay(), false);
						gLook.mHasTrail = gLook.mIsDangerous = true;
						if (fight.mPartTicks % 4 == 0)
							addStars(fight.mPosition, 1);
						if (fight.mToRight ? (fight.mPosition.x > stage.mRight) : (fight.mPosition.x < stage.mLeft))
						{
							fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
							fight.mPosition.y = getFloor(fight.mPosition.x);
							thud(10);
							if (--fight.mRounds <= 0)
							{
								drawBucket();
								finish("ERROR 404! BRAIN NOT FOUND!");
								return;
							}
							go(0);
						}
					}
					drawBucket();
				}

				void doMetalSparks()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("MISSILE MODE! WHERE'S THE BUTTON?"))
						fight.mRounds = 4 + stage.mMood;
					faceThem();
					// Hovers, with something that's burning under his shoes
					const float height = std::min((float)fight.mTicks * 1.6f, 66.0f);
					fight.mPosition.x = clamp(fight.mPosition.x + std::sin((float)fight.mTicks * 0.05f) * 2.6f, stage.mLeft, stage.mRight);
					fight.mPosition.y = getFloor(fight.mPosition.x) - height;
					look(props::WAWARIO_FLEX, 0.0f, false);
					for (int k = -1; k <= 1; k += 2)
						put((uint8)(loot::FIRE0 + (fight.mTicks / 2 + k + 1) % 3), fight.mPosition + Vec2f((float)k * 14.0f, 22.0f) * fight.mSize, PI, 0.7f, false);
					const int beat = 44 - stage.mMood * 7;
					if (fight.mTicks > 40 && fight.mTicks % beat == 0)
					{
						if (--fight.mRounds < 0)
						{
							fight.mSpeed = Vec2f(0.0f, 2.0f);
							fight.mRounds = 1;
							shout("LOW BATTERY! LOW BATTE--", 60);
							enter(Move::SLAMS);
							return;
						}
						playSound(0x45);
						const int number = 6 + stage.mMood * 2;
						const float first = roll() * 1.0f;
						for (int k = 0; k < number; ++k)
						{
							const float angle = first + (float)k * 2.0f * PI / (float)number;
							fling(props::THROWN_COIN0, getMiddle(), Vec2f(std::cos(angle), std::sin(angle)) * 3.4f * stage.mHaste, 0.9f).mSpin = 0.2f;
						}
					}
					drawBucket();
				}


				// ----- Death Egg: the big eye, and up is down

				void doUpsideDown()
				{
					// He found the switch
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("GRAVITY? I PRESSED ITS BUTTON!"))
						fight.mRounds = 4 + stage.mMood;
					const float ceiling = stage.mTop + 6.0f;
					if (fight.mPart == 0)
					{
						look(props::WAWARIO_CURL, (float)fight.mPartTicks * 0.2f, false);
						fight.mPosition.y -= std::min((float)fight.mPartTicks * 0.6f, 12.0f);
						if (fight.mPosition.y < ceiling + 70.0f)
						{
							thud(8);
							go(1);
						}
						return;
					}
					if (fight.mPart == 1)
					{
						// Runs along up there, until he's above them
						fight.mIsMirrored = true;
						fight.mPosition.y = ceiling;
						const float away = stage.mThem.x - fight.mPosition.x;
						fight.mToRight = (away > 0.0f);
						lookRunning(true);
						fight.mPosition.x += clamp(away, -8.0f * stage.mHaste, 8.0f * stage.mHaste);
						if (fight.mTicks % 5 == 0)
							playSound(0x5f);
						if ((std::fabs(away) < 14.0f && fight.mPartTicks > 34 - stage.mMood * 5) || fight.mPartTicks > 120)
							go(2);
						return;
					}
					if (fight.mPart == 2)
					{
						fight.mIsMirrored = true;
						look(props::WAWARIO_FLEX);
						fight.mPosition.x += ((fight.mPartTicks / 2) & 1) ? 2.0f : -2.0f;
						if (fight.mPartTicks > 16)
						{
							fight.mIsMirrored = false;
							fight.mPosition.y = ceiling + 70.0f;
							go(3);
						}
						return;
					}
					look(props::WAWARIO_STOMP);
					gLook.mHasTrail = gLook.mIsDangerous = true;
					fight.mPosition.y += 13.0f;
					const float floor = getFloor(fight.mPosition.x);
					if (fight.mPosition.y > floor)
					{
						fight.mPosition.y = floor;
						thud(18);
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(-3.6f * stage.mHaste, 0.0f));
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(3.6f * stage.mHaste, 0.0f));
						if (--fight.mRounds > 0)
							go(0);
						else
							finish("I LEFT MY LUNCH ON THE CEILING.");
					}
				}

				void doBlackHole()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I ATE A PLANET! NOW EVERYTHING LIKES ME!"))
						fight.mRounds = 0;
					faceThem();
					moveOnFloor(clamp(stage.mMiddle - fight.mPosition.x, -4.0f, 4.0f));
					fight.mPosition.y -= std::min((float)fight.mTicks * 0.8f, 40.0f);
					look(((fight.mTicks / 5) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_FLEX, 0.0f, false);
					// They come in from far away, on a bend, and then he lets go of them
					const int number = 6 + stage.mMood * 2;
					const int holds = 150;
					const float distance = (fight.mTicks < holds) ? std::max(230.0f - (float)fight.mTicks * 1.3f, 58.0f) : 58.0f;
					if (fight.mTicks < holds)
					{
						for (int k = 0; k < number; ++k)
						{
							const float angle = (float)fight.mTicks * 0.045f * stage.mHaste + (float)k * 2.0f * PI / (float)number;
							const Vec2f stone = getMiddle() + Vec2f(std::cos(angle) * distance, std::sin(angle) * distance * 0.75f);
							put(loot::ASTEROID, stone, (float)fight.mTicks * 0.1f, 0.9f / fight.mSize);
							touches(stone, 9.0f / fight.mSize, 8.0f / fight.mSize);
						}
						if (fight.mTicks % 12 == 0)
							playSound(0x5f);
					}
					else if (fight.mTicks == holds)
					{
						thud(20);
						shout("BUUURP!", 40);
						for (int k = 0; k < number; ++k)
						{
							const float angle = (float)fight.mTicks * 0.045f * stage.mHaste + (float)k * 2.0f * PI / (float)number;
							const Vec2f direction(std::cos(angle), std::sin(angle));
							fling(loot::ASTEROID, getMiddle() + direction * distance, direction * 4.6f * stage.mHaste, 0.9f).mSpin = 0.1f;
						}
					}
					if (fight.mTicks > holds + 50)
					{
						fight.mPosition.y = getFloor(fight.mPosition.x);
						finish("I THINK IT WAS PLUTO. TASTED SMALL.");
					}
				}


				// ----- The very last ones

				void doGiantHands()
				{
					// Everybody's afraid of those fingers. He's borrowed them
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("THESE HANDS CAME WITH THE ROBOT!"))
						fight.mRounds = 5 + stage.mMood * 2;
					faceThem();
					moveOnFloor(clamp(stage.mRight - 40.0f - fight.mPosition.x, -5.0f, 5.0f));
					look(props::WAWARIO_FLEX, 0.0f, false);
					const int beat = 46 - stage.mMood * 7;
					const int now = fight.mPartTicks % beat;
					const int hand = (fight.mPartTicks / beat) & 1;
					static float places[2] = { 0.0f, 0.0f };
					if (fight.mTicks == 1)
						places[0] = places[1] = stage.mMiddle;
					if (now < beat - 18)
						places[hand] += clamp(clamp(stage.mThem.x, stage.mLeft, stage.mRight) - places[hand], -7.0f, 7.0f) * stage.mHaste;
					for (int k = 0; k < 2; ++k)
					{
						const float floor = getFloor(places[k]);
						const float down = (k != hand) ? saturate(1.0f - (float)now / 14.0f) : (now < beat - 9) ? 0.0f : (float)(now - beat + 9) / 8.0f;
						const float up = stage.mTop + 24.0f;
						const Vec2f fist(places[k], up + (floor - 26.0f - up) * saturate(down) - ((k == hand && now > beat - 18 && now < beat - 9) ? 8.0f : 0.0f));
						put(props::GEAR_BIGFIST, fist, PI * 0.5f, 1.45f / fight.mSize, true, k != 0);
						if (down > 0.3f)
							touches(fist, 22.0f / fight.mSize, 26.0f / fight.mSize);
					}
					if (now == beat - 1)
					{
						thud(18);
						const Vec2f place(places[hand], getFloor(places[hand]));
						addPuffs(place, 5);
						if (stage.mMood > 0)
							add(Thing::Kind::WAVE, place, Vec2f((stage.mThem.x < place.x) ? -3.4f : 3.4f, 0.0f));
						if (--fight.mRounds <= 0)
							finish("I SLAMMED MY OWN FINGERS! ALL FOURTEEN!");
					}
				}

				void doGiant()
				{
					// Second part: no more robot hands. He's as big as the robot was, and he brought his own
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("FEE! FI! FO! WAWA!"))
						fight.mRounds = 3 + stage.mMood;
					const float home = stage.mRight - 26.0f;
					fight.mToRight = false;
					if (fight.mPart == 0)
					{
						// Walks there. That alone is an attack
						look(((fight.mTicks / 12) & 1) ? props::WAWARIO_ZOMBIE0 : props::WAWARIO_ZOMBIE1);
						moveOnFloor(clamp(home - fight.mPosition.x, -3.2f, 3.2f));
						if (fight.mTicks % 24 == 0)
						{
							thud(10);
							addPuffs(fight.mPosition, 4);
						}
						if (std::fabs(home - fight.mPosition.x) < 4.0f && fight.mTicks > 40)
							go(1);
						return;
					}
					const int kind = (fight.mPart - 1) % 3;
					const int length = 104 - stage.mMood * 12;
					if (kind == 0)
					{
						// One flat hand, from the ceiling. The shadow says where
						if (fight.mPartTicks < length - 44)
							fight.mTarget.x += clamp(stage.mThem.x - fight.mTarget.x, -6.5f, 6.5f);
						if (fight.mPartTicks == 1)
							fight.mTarget.x = stage.mMiddle;
						const float down = saturate((float)(fight.mPartTicks - length + 36) / 7.0f) * saturate((float)(length - fight.mPartTicks) / 10.0f);
						const float floor = getFloor(fight.mTarget.x);
						const Vec2f hand(fight.mTarget.x, stage.mTop + 20.0f + (floor - 32.0f - stage.mTop - 20.0f) * down);
						look((down > 0.0f) ? props::WAWARIO_SLAM1 : props::WAWARIO_SLAM0);
						put(props::GEAR_BIGFIST, hand, PI * 0.5f, 2.0f / fight.mSize);
						if (down > 0.3f)
							touches(hand, 32.0f / fight.mSize, 34.0f / fight.mSize);
						if (fight.mPartTicks == length - 29)
						{
							thud(24);
							addPuffs(Vec2f(fight.mTarget.x, floor), 8);
							add(Thing::Kind::WAVE, Vec2f(fight.mTarget.x, floor), Vec2f(-3.4f * stage.mHaste, 0.0f));
							add(Thing::Kind::WAVE, Vec2f(fight.mTarget.x, floor), Vec2f(3.4f * stage.mHaste, 0.0f));
						}
					}
					else if (kind == 1)
					{
						// A roar that's mostly garlic, and rocks from the ceiling because of it
						look((fight.mPartTicks < 34) ? props::WAWARIO_INHALE : props::WAWARIO_BREATH);
						if (fight.mPartTicks == 2)
							shout("WAAAA...", 30);
						if (fight.mPartTicks == 34)
						{
							shout("...AAAWAWAWAWAAA!!!", 60);
							thud(30);
						}
						if (fight.mPartTicks >= 34 && fight.mPartTicks % (9 - stage.mMood * 2) == 0)
							drop((roll() < 0.4f) ? loot::BIG_ASTEROID : loot::ASTEROID, (roll() < 0.4f) ? stage.mThem.x : stage.mLeft + roll() * (stage.mRight - stage.mLeft), 1.0f);
						if (fight.mPartTicks >= 34 && fight.mPartTicks % 20 == 14)
						{
							const Vec2f mouth = at(16.0f, 44.0f);
							fling(props::THROWN_GARLIC, mouth, getAim(mouth, stage.mThem, 3.6f * stage.mHaste), 2.2f).mSpin = 0.12f;
						}
					}
					else
					{
						// And a foot. Under it is no good place, next to it isn't, either
						const int step = 44 - stage.mMood * 5;
						const float up = std::fabs(std::sin((float)fight.mPartTicks / (float)step * PI));
						look((up > 0.45f) ? props::WAWARIO_STOMP : props::WAWARIO_FLEX);
						fight.mPosition.y = stage.mFloor - up * 46.0f;
						gLook.mIsDangerous = (up > 0.2f);
						if (fight.mPartTicks % step == 0)
						{
							thud(20);
							addPuffs(fight.mPosition, 8);
							add(Thing::Kind::WAVE, fight.mPosition, Vec2f(-3.8f * stage.mHaste, 0.0f));
						}
					}
					if (fight.mPartTicks > length)
					{
						fight.mPosition.y = stage.mFloor;
						if (--fight.mRounds <= 0)
							finish("SO HIGH UP HERE... EVERYTHING SPINS...");
						else
							go(fight.mPart + 1);
					}
				}

				void doGetaway()
				{
					// The last part: off with the emerald. It's heavier than he is
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("BYE BYE! THE SHINY RED ONE IS MINE!"))
						fight.mRounds = 3;
					fight.mToRight = true;
					const float ahead = stage.mRight - 46.0f;
					if (fight.mPart == 0)
					{
						lookRunning();
						fight.mPosition.x += clamp(ahead + std::sin((float)fight.mTicks * 0.07f) * 16.0f - fight.mPosition.x, -4.0f, 4.0f);
						fight.mPosition.y = stage.mFloor - std::fabs(std::sin((float)fight.mTicks * 0.3f)) * 5.0f;
						look(((fight.mTicks / 3) & 1) ? props::WAWARIO_CARRY1 : props::WAWARIO_CARRY2);
						put(loot::EYE, at(0.0f, 92.0f), std::sin((float)fight.mTicks * 0.2f) * 0.15f, 1.3f);
						const int beat = 38 - stage.mMood * 7;
						if (fight.mTicks % beat == beat - 1)
						{
							// Whatever falls out of his pockets
							static const char* const LINES[3] = { "HAVE A BOMB! IT'S FREE!", "STOP FOLLOWING ME!", "MY LEGS ARE SHORT, OKAY?!" };
							if (fight.mRounds % 2)
								shoutAny(LINES, 40);
							const bool bomb = (fight.mRounds % 2) != 0;
							Thing& thing = fling(bomb ? loot::BOMB : (uint8)props::THROWN_GARLIC, at(-14.0f, 50.0f), Vec2f(-2.6f - roll() * 1.8f, -3.0f), bomb ? 1.0f : 1.4f, 0.16f);
							thing.mBursts = bomb;
							thing.mBounces = bomb ? 0 : 3;
							thing.mSpin = -0.2f;
							playSound(0x4e);
							if (--fight.mRounds <= 0)
								go(1);
						}
						return;
					}
					// He looked back once too often
					if (fight.mPartTicks == 1)
					{
						shout("WHO PUT THE FLOOR TH--", 50);
						playSound(0x5d);
						fight.mRounds = 0;
					}
					look(props::WAWARIO_CURL, (float)fight.mPartTicks * -0.3f, false);
					const float back = std::min((float)fight.mPartTicks * 0.12f, 3.6f);
					fight.mPosition.x += (fight.mPartTicks < 80) ? -back : 5.0f;
					fight.mPosition.x = std::max(fight.mPosition.x, stage.mLeft + 46.0f);
					fight.mPosition.y = stage.mFloor - std::fabs(std::sin((float)fight.mPartTicks * 0.16f)) * 22.0f;
					if (fight.mPartTicks % 20 == 0)
					{
						playSound(0x5d);
						addPuffs(fight.mPosition, 3);
					}
					if (fight.mPartTicks > 120)
						enter(Move::RESTS);
				}

				// There's no floor in space, so he goes by the picture instead
				void floatTo(float x, float up, float speed)
				{
					Fight& fight = gFight;
					const Vec2f target(x, getCamera().y + getScreenHeight() - up + std::sin((float)fight.mTicks * 0.13f) * 3.0f);
					fight.mPosition += Vec2f(clamp((target.x - fight.mPosition.x) * 0.2f, -speed, speed), clamp((target.y - fight.mPosition.y) * 0.2f, -speed, speed));
				}

				// Dots along the way something is about to take
				void warn(const Vec2f& from, const Vec2f& direction, float length, const Color& color)
				{
					for (float way = (float)((gFight.mTicks * 3) % 16); way < length; way += 16.0f)
						drawLight(from + direction * way, 1.5f, color);
				}

				void doMissileRodeo()
				{
					// Up here, everybody else needs to be super
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("YEEEHAWAAA! RIDE 'EM, WAWA!"))
						fight.mRounds = 4 + stage.mMood * 2;
					const float way = getWay();
					if (fight.mPartTicks == 1 && fight.mPart > 0)
						fight.mTarget.y = clamp(stage.mThem.y + 34.0f, stage.mTop + 104.0f, stage.mTop + getScreenHeight() - 34.0f);
					if (fight.mPart == 0)
						fight.mTarget.y = fight.mPosition.y - 20.0f;
					fight.mPosition.x += way * std::min(2.0f + (float)fight.mPartTicks * 0.35f, 10.5f) * stage.mHaste;
					fight.mPosition.y += clamp(fight.mTarget.y - fight.mPosition.y, -3.0f, 3.0f) + std::sin((float)fight.mTicks * 0.4f) * 2.0f;
					look(((fight.mTicks / 4) & 1) ? props::WAWARIO_SURF0 : props::WAWARIO_SURF1, std::sin((float)fight.mTicks * 0.4f) * 0.12f);
					gLook.mHasTrail = true;
					const Vec2f missile = fight.mPosition + Vec2f(0.0f, 10.0f * fight.mSize);
					put(loot::MISSILE, missile, std::sin((float)fight.mTicks * 0.4f) * 0.08f, 2.0f, true, !fight.mToRight);
					put((uint8)(loot::FIRE0 + (fight.mTicks / 2) % 3), missile - Vec2f(way * 62.0f, 0.0f) * fight.mSize, -way * PI * 0.5f, 1.0f);
					put((uint8)(props::GEAR_CAPE0 + ((fight.mTicks / 6) & 1)), at(-6.0f, 58.0f), 0.0f, 0.9f, false, !fight.mToRight);
					touches(missile + Vec2f(way * 30.0f, 0.0f), 26.0f, 5.0f);
					if (fight.mTicks % 8 == 0)
						playSound(0x4e);
					if (fight.mTicks % (26 - stage.mMood * 5) == 0)
						fling((roll() < 0.3f) ? loot::BIG_ASTEROID : loot::ASTEROID, Vec2f(getCamera().x + getScreenWidth() + 30.0f, stage.mTop + 20.0f + roll() * 170.0f), Vec2f(-4.0f - roll() * 2.5f, 0.0f), 1.0f).mSpin = 0.03f;
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight + 90.0f) : (fight.mPosition.x < stage.mLeft - 90.0f))
					{
						fight.mToRight = !fight.mToRight;
						if (--fight.mRounds <= 0)
						{
							fight.mPosition = Vec2f(stage.mMiddle, stage.mFloor - 30.0f);
							thud(20);
							addStars(getMiddle(), 9);
							finish("IT EXPLODED. NOBODY SAID IT EXPLODES!");
							return;
						}
						go(fight.mPart + 1);
					}
				}

				void doGarlicStars()
				{
					// Bullets everywhere, and there's always a way through
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("GARLIC SUPERNOVA!!"))
						fight.mWay = roll() * 6.28f;
					floatTo(stage.mMiddle + 60.0f, 78.0f, 7.0f);
					look(props::WAWARIO_SPIN0 + ((fight.mTicks / 2) & 3), 0.0f, false);
					fight.mWay += 0.11f;
					if (fight.mTicks > 30 && fight.mTicks % (7 - stage.mMood) == 0)
					{
						for (int k = 0; k < 2; ++k)
						{
							const float angle = fight.mWay + (float)k * PI;
							fling(props::THROWN_GARLIC, getMiddle(), Vec2f(std::cos(angle), std::sin(angle)) * 3.0f * stage.mHaste, 0.9f).mSpin = 0.15f;
						}
						if (fight.mTicks % 14 == 0)
							playSound(0x5f);
					}
					if (fight.mTicks > 220 + stage.mMood * 30)
						finish("I'M ALL OUT. EVEN MY POCKET GARLIC.");
				}

				void doMoonPunch()
				{
					// Who needs a missile? There's a perfectly good moon right there
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("NICE MOON! CAN I BREAK IT?", 60))
						fight.mRounds = 2 + ((stage.mMood > 0) ? 1 : 0);
					faceThem();
					const float way = getWay();
					const float edge = (way < 0.0f) ? stage.mRight - 66.0f : stage.mLeft + 66.0f;
					const float comes = (fight.mPart == 0) ? saturate((float)fight.mPartTicks / 32.0f) : 1.0f;
					floatTo(edge, 76.0f, 9.0f);
					const Vec2f moon = at(68.0f + 320.0f * (1.0f - comes) * (1.0f - comes), 34.0f);
					if (fight.mPart == 0)
					{
						// He pulls it over by nothing but looking at it
						look(((fight.mTicks / 4) & 1) ? props::WAWARIO_PUNCH0 : props::WAWARIO_GRAB1);
						put(loot::BIG_ASTEROID, moon, (float)fight.mTicks * 0.05f, 1.9f, true);
						if (fight.mPartTicks == 32)
							thud(8);
						if (fight.mPartTicks > 38)
						{
							shout("WAWAWAWAWAWAWA!!", 50);
							go(1);
						}
						return;
					}
					if (fight.mPart == 1)
					{
						// Too fast to count, and he can't count
						const int beat = fight.mTicks / 2;
						look((beat & 1) ? props::WAWARIO_PUNCH1 : props::WAWARIO_UPPER1);
						const Vec2f shaken = moon + Vec2f((roll() - 0.5f) * 7.0f, (roll() - 0.5f) * 7.0f);
						put(loot::BIG_ASTEROID, shaken, 1.9f, 1.9f, false);
						for (int k = 0; k < 3; ++k)
						{
							const float reach = 24.0f + (float)((beat * 17 + k * 13) % 34);
							put(props::GEAR_BIGFIST, at(reach, 6.0f + (float)((beat * 29 + k * 19) % 58)), -way * PI * 0.5f, 0.65f, true, way < 0.0f, Color(1.0f, 1.0f, 1.0f, 0.7f + 0.1f * (float)k));
						}
						if (fight.mTicks % 4 == 0)
						{
							playSound(0x5d);
							addStars(moon + Vec2f(-way * 20.0f, (roll() - 0.5f) * 50.0f), 2);
						}
						fight.mShake = std::max(fight.mShake, 3);
						touches(moon, 34.0f, 34.0f);
						if (fight.mPartTicks > 34)
						{
							// All of it goes at once, but nobody ever fills a fan completely
							const int numParts = 11 + stage.mMood * 2;
							const int gap = 2 + dice(numParts - 5);
							for (int k = 0; k < numParts; ++k)
							{
								if (k == gap || k == gap + 1)
									continue;
								const float angle = ((float)k / (float)(numParts - 1) - 0.5f) * 1.9f;
								const float speed = (5.6f + 0.5f * (float)(k % 3)) * stage.mHaste;
								Thing& thing = fling((k % 4 == 1) ? loot::BIG_ASTEROID : loot::ASTEROID, moon, Vec2f(std::cos(angle) * way, std::sin(angle)) * speed, 1.0f);
								thing.mSpin = way * 0.2f;
								thing.mStays = 130;
							}
							addPuffs(moon, 9);
							addStars(moon, 12);
							thud(16);
							playSound(0x6e);
							go(2);
						}
						return;
					}
					// The follow-through is the best part
					look((fight.mPartTicks < 26) ? props::WAWARIO_UPPER1 : props::WAWARIO_FLEX);
					if (fight.mPartTicks == 26 && fight.mRounds > 1)
						shout("AND THE SPARE MOON!", 45);
					if (fight.mPartTicks > 46)
					{
						if (--fight.mRounds > 0)
							go(0);
						else
							finish("THE TIDE IS GONNA BE SO MAD.");
					}
				}

				void doWaveOfWawa()
				{
					// Everybody's seen that one on television. Only he does it with his mouth
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("WAAAAA...", 34))
					{
						fight.mRounds = 2 + ((stage.mMood > 0) ? 1 : 0);
						fight.mToRight = (stage.mThem.x > stage.mMiddle);
					}
					const float way = getWay();
					const float edge = (way < 0.0f) ? stage.mRight - 34.0f : stage.mLeft + 34.0f;
					const int CHARGES = 66 - stage.mMood * 8, SHINES = 58;
					if (fight.mPart == 0)
					{
						// He aims for as long as he breathes in
						const float up = clamp(getCamera().y + getScreenHeight() - stage.mThem.y - 30.0f, 24.0f, getScreenHeight() - 78.0f);
						if (fight.mPartTicks < CHARGES - 16)
							fight.mWay = up;
						gLook.mIsSafe = (fight.mPartTicks < 24 && fight.mRounds < 2 + stage.mMood);
						floatTo(edge, fight.mWay, 10.0f);
						look(((fight.mTicks / 3) & 1) ? props::WAWARIO_INHALE : props::WAWARIO_GRAB0);
						const float grows = saturate((float)fight.mPartTicks / (float)CHARGES);
						const Vec2f ball = at(30.0f, 34.0f);
						for (int k = 0; k < 9; ++k)
						{
							const float far = 1.0f - (float)((fight.mTicks * 3 + k * 11) % 100) * 0.01f;
							const float angle = (float)k * 0.7f + (float)fight.mTicks * 0.06f;
							drawLight(ball + Vec2f(std::cos(angle), std::sin(angle)) * (far * 80.0f), 1.5f + 2.0f * (1.0f - far), Color(1.0f, 0.86f, 0.28f));
						}
						put(loot::ORB, ball, 0.0f, 0.3f + grows * 1.6f + (float)(fight.mTicks & 1) * 0.12f, true, false, Color(1.0f, 0.86f, 0.28f));
						warn(ball, Vec2f(way, 0.0f), getScreenWidth(), (fight.mPartTicks > CHARGES - 16) ? Color(1.0f, 0.14f, 0.14f) : Color(1.0f, 0.86f, 0.28f));
						if (fight.mPartTicks == 24)
							shout("MEEEEE...", 30);
						if (fight.mPartTicks == 44)
							shout("WAAAAA...", 30);
						if (fight.mPartTicks % 8 == 0)
							playSound(0x33);
						fight.mShake = std::max(fight.mShake, (int)(grows * 3.0f));
						if (fight.mPartTicks >= CHARGES)
						{
							shout("RIOOOOOOOOOOOO!!!", 56);
							thud(14);
							go(1);
						}
						return;
					}
					// It's stronger than he is
					look(((fight.mTicks / 2) & 1) ? props::WAWARIO_BREATH : props::WAWARIO_SHOUT1);
					gLook.mHasTrail = true;
					if (fight.mPartTicks > 8)
						fight.mPosition.x -= way * std::min((float)(fight.mPartTicks - 8) * 0.045f, 3.0f);
					if (fight.mPartTicks < SHINES)
					{
						const Vec2f mouth = at(26.0f, 34.0f);
						const float high = 23.0f * std::min(saturate((float)fight.mPartTicks / 5.0f), saturate((float)(SHINES - fight.mPartTicks) / 9.0f));
						const float reaches = (float)fight.mPartTicks * 60.0f;
						const float PIECE = 10.0f;
						for (float ahead = 0.0f; ahead < std::min(reaches, getScreenWidth() + 60.0f); ahead += PIECE)
						{
							const float wave = std::sin(ahead * 0.06f - (float)fight.mTicks * 0.9f);
							const float narrow = std::min(0.35f + ahead * 0.02f, 1.0f);		// It opens up in front of his mouth
							const float x = mouth.x + way * ahead - ((way < 0.0f) ? PIECE : 0.0f);
							static const Color COLORS[4] = { Color(1.0f, 0.28f, 0.0f, 0.55f), Color(1.0f, 0.57f, 0.0f), Color(1.0f, 0.86f, 0.28f), Color(1.0f, 1.0f, 0.86f) };
							static const float SHARES[4] = { 1.25f, 1.0f, 0.72f, 0.4f };
							for (int k = 0; k < 4; ++k)
							{
								const float half = (high * SHARES[k] + ((k < 3) ? wave * 2.0f : 0.0f)) * narrow;
								if (half > 0.5f)
									drawGlow(Vec2f(x, mouth.y - half), Vec2f(PIECE, half * 2.0f), COLORS[k], k);
							}
						}
						for (int k = 0; k < 3; ++k)
						{
							// Something goes around it, or it wouldn't be a proper one
							const float ahead = std::fmod((float)fight.mTicks * 13.0f + (float)k * 140.0f, getScreenWidth() + 40.0f);
							put(props::THROWN_GARLIC, mouth + Vec2f(way * ahead, std::sin(ahead * 0.05f) * (high + 8.0f)), ahead * 0.1f, 1.0f, true);
						}
						if (fight.mPartTicks % 5 == 0)
							playSound(0x4e);
						fight.mShake = std::max(fight.mShake, 6);
						const Vec2f away = stage.mThem - mouth;
						if (away.x * way > -6.0f && away.x * way < reaches && std::fabs(away.y) < high + 7.0f)
							hurt(mouth.x);
					}
					if (fight.mPartTicks > SHINES + 14)
					{
						if (--fight.mRounds > 0)
						{
							// Far enough to one side is the other side
							shout("I WENT ALL THE WAY AROUND! AGAIN!", 40);
							fight.mToRight = !fight.mToRight;
							fight.mPosition.x = fight.mToRight ? stage.mLeft - 70.0f : stage.mRight + 70.0f;
							go(0);
						}
						else
						{
							fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
							finish("THAT WAS MY BREATH FOR THE WHOLE WEEK.");
						}
					}
				}

				void doWarpSpeed()
				{
					// Faster than light. It's dark where he is, mostly
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("WARP SPEED! WHICH ONE IS THE BRAKE?", 70))
						fight.mRounds = 6 + stage.mMood * 2;
					const int WAITS = std::max(18 - stage.mMood * 3, 12);
					const float FAR = getScreenWidth() * 0.5f + 90.0f;
					if (fight.mPart == 0)
					{
						// Off he goes, and there's nothing left of him but dust
						look(((fight.mTicks / 2) & 1) ? props::WAWARIO_RAM0 : props::WAWARIO_RAM1);
						gLook.mHasTrail = true;
						fight.mPosition += Vec2f(getWay() * std::min((float)fight.mPartTicks * 0.9f, 20.0f), -(float)fight.mPartTicks * 0.1f);
						gLook.mIsSafe = true;
						if (fight.mPartTicks == 8)
						{
							playSound(0xb6);
							addStars(getMiddle(), 10);
						}
						if (fight.mPartTicks > 40)
							go(1);
						return;
					}
					if (fight.mPart == 1)
					{
						if (fight.mPartTicks == 1)
						{
							// Right through them, and never from the same side twice
							const float tilt = (roll() - 0.5f) * 1.5f + ((fight.mRounds & 1) ? PI : 0.0f);
							fight.mWay = tilt;
							fight.mTarget = stage.mThem;
						}
						const Vec2f direction(std::cos(fight.mWay), std::sin(fight.mWay));
						fight.mToRight = (direction.x > 0.0f);
						if (fight.mPartTicks <= WAITS)
						{
							gLook.mIsHidden = true;
							gLook.mIsSafe = true;
							look(props::WAWARIO_RAM0);
							fight.mPosition = fight.mTarget - direction * FAR + Vec2f(0.0f, 34.0f * fight.mSize);
							warn(fight.mTarget - direction * FAR, direction, FAR * 2.0f, Color(1.0f, 0.28f, 0.14f));
							if (fight.mPartTicks == WAITS)
								playSound(0xb6);
							return;
						}
						look(((fight.mTicks / 2) & 1) ? props::WAWARIO_ROCKET : props::WAWARIO_RAM1, std::asin(clamp(direction.y, -1.0f, 1.0f)) * getWay());
						gLook.mHasTrail = true;
						gLook.mIsDangerous = true;
						fight.mPosition += direction * 24.0f;
						put((uint8)(loot::BURST0 + (fight.mTicks & 1)), getMiddle() - direction * 34.0f, 0.0f, 1.0f, false);
						for (int k = 0; k < 3; ++k)
							put((uint8)(loot::JET0 + (fight.mTicks / 2 + k) % 3), getMiddle() - direction * (44.0f + (float)k * 26.0f), fight.mWay + PI, 1.5f - (float)k * 0.3f, false);
						if (fight.mPartTicks == WAITS + 7)
						{
							fight.mShake = std::max(fight.mShake, 8);
							add(Thing::Kind::PUFF, getMiddle(), direction * 2.0f);
						}
						if ((float)(fight.mPartTicks - WAITS) * 24.0f > FAR * 2.0f)
						{
							if (--fight.mRounds > 0)
							{
								go(1);
							}
							else
							{
								fight.mToRight = (stage.mThem.x < stage.mMiddle);
								fight.mPosition = Vec2f(fight.mToRight ? stage.mLeft - 60.0f : stage.mRight + 60.0f, getCamera().y + 130.0f);
								fight.mToRight = !fight.mToRight;
								fight.mToRight = (fight.mPosition.x < stage.mMiddle);
								go(2);
							}
						}
						return;
					}
					// Every road has somebody parked on it
					const Vec2f rock(stage.mMiddle, getCamera().y + 96.0f);
					put(loot::BIG_ASTEROID, rock, (float)fight.mTicks * 0.02f, 1.6f, false);
					look(((fight.mTicks / 2) & 1) ? props::WAWARIO_RAM0 : props::WAWARIO_RAM1);
					gLook.mHasTrail = true;
					gLook.mIsDangerous = true;
					fight.mPosition.x += getWay() * 13.0f;
					if ((rock.x - fight.mPosition.x) * getWay() < 34.0f)
					{
						for (int k = 0; k < 7; ++k)
							fling(loot::SHARD, rock, Vec2f((roll() - 0.5f) * 7.0f, -1.0f - roll() * 4.0f), 1.0f, 0.2f).mSpin = 0.3f;
						addStars(rock, 12);
						thud(20);
						finish("WHO PARKED THAT THERE?!");
					}
				}

				void doRoyalOrder()
				{
					// It's his castle, so it's his rules, and there are none
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("AS THE KING, I ORDER: MONEY RAIN!"))
						fight.mRounds = 10 + stage.mMood * 5;
					faceThem();
					moveOnFloor(0.0f);
					look(((fight.mTicks / 10) & 1) ? props::WAWARIO_POINT : props::WAWARIO_FLEX);
					put(props::GEAR_CROWN, at(4.0f, 80.0f + ((fight.mTicks / 10) & 1) * 3.0f), 0.0f, 0.9f);
					if (fight.mTicks > 30 && fight.mTicks % (13 - stage.mMood * 2) == 0 && fight.mRounds > 0)
					{
						// Some of it is real
						if (--fight.mRounds % 4 == 0)
							add(Thing::Kind::COIN, Vec2f(stage.mLeft + roll() * (stage.mRight - stage.mLeft), stage.mTop - 10.0f), Vec2f(0.0f, 1.0f));
						else
							drop(props::THROWN_COIN0, (fight.mRounds % 3 == 0) ? stage.mThem.x : stage.mLeft + roll() * (stage.mRight - stage.mLeft), 1.9f);
					}
					if (fight.mRounds == 0 && fight.mTicks % 70 == 0)
						finish("WAIT. THAT WAS MY MONEY.");
				}


				void doStolenShields()
				{
					// There were monitors on the way here. He was faster: first the fire, then the lightning, then the bubble
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (fight.mTicks == 1)
					{
						static const char* const LINES[3] = { "YOUR FIRE SHIELD? WAS YOURS!", "YOUR LIGHTNING SHIELD? TASTY!", "YOUR BUBBLE SHIELD? BLUB BLUB!" };
						fight.mSide = (fight.mSide + 1) % 3;
						shout(LINES[fight.mSide], 70);
						faceThem();
						fight.mRounds = 3 + stage.mMood;
					}
					const int kind = fight.mSide;
					const Vec2f middle = getMiddle();
					if (fight.mPart == 0)
					{
						moveOnFloor(0.0f);
						look((fight.mPartTicks < 24) ? props::WAWARIO_SLAM0 : props::WAWARIO_FLEX);
						if (fight.mPartTicks == 24)
						{
							playSound((kind == 0) ? 0x3e : (kind == 1) ? 0x41 : 0x3f);
							addStars(at(20.0f, 14.0f), 5);
							addPuffs(at(20.0f, 14.0f), 3);
						}
					}
					if (fight.mPart > 0 || fight.mPartTicks >= 24)
					{
						const int frame = fight.mTicks / 2;
						const bool isFlat = (kind == 2 && fight.mPart == 2 && fight.mPartTicks < 6 && fight.mInAir == 0 && fight.mSpeed.y >= 0.0f);
						const uint8 picture = (kind == 0) ? (uint8)(loot::SHIELD_FIRE0 + frame % 4) : (kind == 1) ? (uint8)(loot::SHIELD_BOLT0 + frame % 3) : isFlat ? (uint8)loot::SHIELD_BUBBLE2 : (uint8)(loot::SHIELD_BUBBLE0 + (frame / 3) % 2);
						put(picture, middle, 0.0f, 1.75f);
					}
					if (fight.mPart == 0)
					{
						if (fight.mPartTicks > 46)
							go(1);
						return;
					}

					if (kind == 0)
					{
						// Dashes through the air, at the height of whoever is in the way. A jump comes first
						if (fight.mPart == 1)
						{
							look(props::WAWARIO_JUMP);
							if (fight.mPartTicks == 1)
							{
								faceThem();
								playSound(0x62);
								fight.mSpeed.y = -7.0f;
							}
							fight.mSpeed.y += 0.5f;
							fight.mPosition.y += fight.mSpeed.y;
							if (fight.mSpeed.y >= 0.0f)
							{
								faceThem();
								fight.mTarget.y = clamp(stage.mThem.y + 24.0f, stage.mFloor - 90.0f, stage.mFloor);
								playSound(0x43);
								go(2);
							}
							return;
						}
						look(props::WAWARIO_ROCKET, getWay() * PI * 0.5f, false);
						gLook.mHasTrail = true;
						gLook.mIsDangerous = true;
						fight.mPosition.x += getWay() * 9.5f * stage.mHaste;
						fight.mPosition.y += clamp(fight.mTarget.y - fight.mPosition.y, -5.0f, 5.0f);
						if (fight.mPartTicks % 5 == 0)
							fling((uint8)(loot::FIRE0 + dice(3)), middle, Vec2f(0.0f, 0.5f), 0.9f, 0.18f).mStays = 40;
						const bool isAtWall = fight.mToRight ? (fight.mPosition.x > stage.mRight - 12.0f) : (fight.mPosition.x < stage.mLeft + 12.0f);
						if (isAtWall)
						{
							fight.mPosition.x = fight.mToRight ? stage.mRight - 12.0f : stage.mLeft + 12.0f;
							thud(8);
							if (--fight.mRounds > 0)
							{
								go(1);
								return;
							}
							fight.mPosition.y = std::min(fight.mPosition.y, stage.mFloor);
							finish("HOT! HOT! WHO TURNED ME ON?!");
						}
						return;
					}

					if (kind == 1)
					{
						// Jumps, and then once more in the air. Sparks fly in every direction, and everybody's rings like him
						if (fight.mPart == 1)
						{
							look(props::WAWARIO_JUMP);
							if (fight.mPartTicks == 1)
							{
								faceThem();
								playSound(0x62);
								fight.mSpeed = Vec2f(clamp((stage.mThem.x - fight.mPosition.x) / 44.0f, -5.0f, 5.0f), -7.5f);
							}
						}
						else
						{
							look((uint8)(props::WAWARIO_SPIN0 + (fight.mTicks / 2) % 4));
							gLook.mIsDangerous = true;
						}
						fight.mSpeed.y += 0.42f;
						fight.mPosition += fight.mSpeed;
						fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
						if (fight.mPart == 1 && fight.mSpeed.y > 0.5f)
						{
							playSound(0x45);
							const int sparks = 5 + stage.mMood * 2;
							for (int k = 0; k < sparks; ++k)
							{
								const float angle = 2.0f * PI * (float)k / (float)sparks + (float)(fight.mRounds & 1) * 0.3f;
								fling(loot::ORB, getMiddle(), Vec2f(std::cos(angle), std::sin(angle)) * 3.4f, 0.8f).mStays = 90;
							}
							fight.mSpeed = Vec2f(clamp((stage.mThem.x - fight.mPosition.x) / 36.0f, -5.0f, 5.0f), -6.5f);
							go(2);
						}
						if (fight.mPart == 2 && fight.mPosition.y >= stage.mFloor && fight.mSpeed.y > 0.0f)
						{
							fight.mPosition.y = stage.mFloor;
							thud(6);
							if (--fight.mRounds > 1)
								go(1);
							else
								finish("MY HAIR! ALL FOUR OF THEM STAND UP!");
						}
						return;
					}

					// Bounces like a ball, higher each time, and the ground doesn't like it
					look((fight.mSpeed.y > 0.0f) ? (uint8)props::WAWARIO_SIT0 : (uint8)props::WAWARIO_CURL);
					gLook.mIsDangerous = (fight.mSpeed.y > 0.0f);
					if (fight.mPart == 1)
					{
						faceThem();
						fight.mSpeed = Vec2f(clamp((stage.mThem.x - fight.mPosition.x) / 40.0f, -5.5f, 5.5f), -8.0f);
						playSound(0x62);
						go(2);
					}
					fight.mSpeed.y += (fight.mSpeed.y > 0.0f) ? 0.9f : 0.42f;
					fight.mPosition += fight.mSpeed;
					fight.mPosition.x = clamp(fight.mPosition.x, stage.mLeft, stage.mRight);
					if (fight.mPosition.y >= stage.mFloor && fight.mSpeed.y > 0.0f)
					{
						fight.mPosition.y = stage.mFloor;
						playSound(0x44);
						fight.mShake = std::max(fight.mShake, 8);
						for (int side = -1; side <= 1; side += 2)
							add(Thing::Kind::WAVE, fight.mPosition + Vec2f((float)side * 20.0f, 0.0f), Vec2f((float)side * (3.6f + 0.5f * (float)stage.mMood), 0.0f));
						if (--fight.mRounds > 0)
						{
							fight.mSpeed = Vec2f(clamp((stage.mThem.x - fight.mPosition.x) / 40.0f, -5.5f, 5.5f), -8.4f);
							go(2);
						}
						else
						{
							finish("IT POPPED. ALL MY AIR WAS IN THERE.");
						}
					}
				}


				// ----- And who does what

				typedef Act::Finale Finale;
				// ----- What nobody ever taught him: his own ideas, and every boss gets others

				void drag(int pull)
				{
					EmulatorInterface& memory = EmulatorInterface::instance();
					if (memory.readMemory8(0xffffb005) != 0x02)
						return;
					const uint32 speed = isOnGround() ? 0xffffb01c : 0xffffb018;
					memory.writeMemory16(speed, (uint16)((int16)memory.readMemory16(speed) + pull));
				}

				void doSneeze()
				{
					// It throws him further than anything that comes out
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("AAAH... AAAAAH... PEPPER..."))
						fight.mRounds = 2 + stage.mMood;
					if (fight.mPart == 0)
					{
						faceThem();
						moveOnFloor(0.0f);
						look(props::WAWARIO_SNEEZE0, std::sin((float)fight.mTicks * 1.4f) * 0.07f);
						if (fight.mPartTicks % 5 == 0)
							add(Thing::Kind::PUFF, at(64.0f, 42.0f + roll() * 24.0f), Vec2f(-getWay() * 5.0f, 0.0f));
						if (fight.mPartTicks > (int)(46.0f / stage.mHaste))
						{
							go(1);
							shout("...TSCHAAAAWAAA!!", 50);
							playSound(0x82);
							thud(12);
							const int number = 5 + stage.mMood * 2;
							for (int k = 0; k < number; ++k)
							{
								const float up = -4.4f + 5.0f * (float)k / (float)(number - 1);
								Thing& thing = fling(props::GEAR_BUBBLE, at(36.0f, 40.0f), Vec2f(getWay() * (3.2f + roll() * 1.6f), up), 0.45f + roll() * 0.4f, 0.07f);
								thing.mBreaks = true;
								thing.mBounces = 1;
							}
						}
						return;
					}
					look(props::WAWARIO_SNEEZE1);
					const float speed = std::max(9.0f - (float)fight.mPartTicks * 0.32f, 0.0f);
					fight.mPosition.x = clamp(fight.mPosition.x - getWay() * speed, stage.mLeft, stage.mRight);
					moveOnFloor(0.0f);
					if (speed > 2.0f && fight.mPartTicks % 3 == 0)
						addPuffs(fight.mPosition, 1);
					if (fight.mPartTicks > 40)
					{
						if (--fight.mRounds > 0)
						{
							shout("AAH... ANOTHER ONE...", 50);
							go(0);
						}
						else
							finish("BLESS ME. SOMEBODY. PLEASE.");
					}
				}

				void doNap()
				{
					// Out like a light. But when he breathes in, everything comes along
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("NAP TIME! DON'T TOUCH THE BUBBLE!"))
						fight.mRounds = 3 + stage.mMood;
					if (fight.mPart < 100)
					{
						const int breath = 58 - stage.mMood * 8;
						const bool in = (fight.mPart & 1) == 0;
						const float way = saturate((float)fight.mPartTicks / (float)breath);
						moveOnFloor(clamp(stage.mMiddle - fight.mPosition.x, -3.0f, 3.0f));
						look((in == (way > 0.4f)) ? props::WAWARIO_NAP1 : props::WAWARIO_NAP0);
						const float before = 0.30f + 0.22f * (float)(fight.mPart / 2);
						const float size = in ? before - 0.12f * way : before - 0.12f + 0.34f * way;
						const Vec2f bubble = at(12.0f, 46.0f) + Vec2f(getWay() * 17.0f * size, -6.0f * size) * fight.mSize;
						put(props::GEAR_BUBBLE, bubble, 0.0f, size);
						if (fight.mTicks > 30)
						{
							const float side = (stage.mThem.x < fight.mPosition.x) ? 1.0f : -1.0f;
							drag((int)(side * (in ? 13.0f + 2.0f * (float)stage.mMood : -17.0f)));
							if (fight.mTicks % 7 == 0)
								add(Thing::Kind::PUFF, fight.mPosition + Vec2f(-side * (in ? 150.0f : 30.0f), -10.0f - roll() * 50.0f), Vec2f(side * (in ? 9.0f : -9.0f), 0.0f));
						}
						if (fight.mPartTicks == 1)
						{
							shout(in ? "ZZZ... HRRRNNNK..." : "...WAWAWAWAWA... ZZZ", breath);
							playSound(in ? 0x5f : 0x43);
							if (!in)
							{
								for (int k = 0; k < 2 + stage.mMood; ++k)
								{
									Thing& thing = fling(props::GEAR_BUBBLE, bubble, Vec2f(((k & 1) ? 1.0f : -1.0f) * (1.2f + roll() * 1.4f), -0.8f - roll()), 0.55f);
									thing.mBreaks = true;
									thing.mHoming = 0.03f;
									thing.mStays = 170;
								}
							}
						}
						if (fight.mPartTicks >= breath)
						{
							if (!in && --fight.mRounds <= 0)
							{
								shout("MAMA, I'M FLYING...", 60);
								go(100);
								fight.mSpeed = Vec2f(0.0f, -0.4f);
							}
							else
								go(fight.mPart + 1);
						}
						return;
					}
					if (fight.mPart == 100)
					{
						// By now, it's bigger than he is
						look(props::WAWARIO_NAP1, std::sin((float)fight.mPartTicks * 0.08f) * 0.12f);
						fight.mSpeed.y = std::max(fight.mSpeed.y - 0.04f, -2.2f);
						fight.mPosition.y += fight.mSpeed.y;
						put(props::GEAR_BUBBLE, at(6.0f, 96.0f), 0.0f, 1.9f);
						if (fight.mPosition.y < stage.mTop + 128.0f || fight.mPartTicks > 90)
						{
							shout("POP!", 40);
							playSound(0x5d);
							addStars(at(6.0f, 96.0f), 9);
							fight.mSpeed = Vec2f(0.0f, -1.5f);
							go(101);
						}
						return;
					}
					look((fight.mPartTicks < 16) ? props::WAWARIO_OUCH : props::WAWARIO_BUTT0);
					gLook.mIsDangerous = (fight.mPartTicks >= 16);
					if (fight.mPartTicks < 16)
						return;							// Nobody falls before he's looked down
					fight.mSpeed.y += 0.6f;
					fight.mPosition.y += fight.mSpeed.y;
					if (fight.mPosition.y >= stage.mFloor)
					{
						fight.mPosition.y = stage.mFloor;
						thud(16);
						addPuffs(fight.mPosition, 6);
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(3.6f, 0.0f));
						add(Thing::Kind::WAVE, fight.mPosition, Vec2f(-3.6f, 0.0f));
						finish("GOOD MORNING! WHO PUT THE FLOOR THERE?");
					}
				}

				void doOpera()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("MI MI MI... WA WA WA..."))
						fight.mRounds = 2 + stage.mMood;
					faceThem();
					moveOnFloor(clamp(((stage.mThem.x > stage.mMiddle) ? stage.mLeft + 40.0f : stage.mRight - 40.0f) - fight.mPosition.x, -2.0f, 2.0f));
					if (fight.mPart == 0)
					{
						// The high ones float, up and down
						look(props::WAWARIO_OPERA0, std::sin((float)fight.mTicks * 0.16f) * 0.10f);
						const int beat = 19 - stage.mMood * 3;
						if (fight.mPartTicks > 30 && fight.mPartTicks % beat == 0)
						{
							static const uint8 SCALE[4] = { 0x33, 0x35, 0x34, 0x35 };
							const int note = fight.mPartTicks / beat;
							playSound(SCALE[note & 3]);
							Thing& thing = fling((note & 1) ? props::GEAR_NOTE0 : props::GEAR_NOTE1, at(34.0f, 44.0f), Vec2f(getWay() * 2.4f * stage.mHaste, (note & 1) ? -1.3f : 0.1f), 1.0f);
							thing.mHoming = 0.028f;
							thing.mBreaks = true;
							thing.mStays = 200;
						}
						if (fight.mPartTicks > beat * 6)
						{
							go(1);
							shout("...FIGAROOOOOOOWAAAAAAA!!", 80);
							playSound(0x82);
						}
						return;
					}
					// And that one breaks the ceiling
					look(props::WAWARIO_OPERA1, std::sin((float)fight.mTicks * 2.2f) * 0.04f);
					gFight.mShake = std::max(gFight.mShake, 3);
					if (fight.mPartTicks % 12 == 1)
						drop(gAct->mFalling, stage.mThem.x + ((fight.mPartTicks % 24 == 1) ? 0.0f : (roll() - 0.5f) * 240.0f));
					if (fight.mPartTicks % 4 == 0)
						add(Thing::Kind::PUFF, at(26.0f, 46.0f), Vec2f(getWay() * 7.0f, (roll() - 0.5f) * 4.0f));
					if (fight.mPartTicks > 76)
					{
						if (--fight.mRounds > 0)
							go(0);
						else
							finish("BRAVO! ENCORE! ...FLOWERS? NO?");
					}
				}

				void doTantrum()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("IT'S NOT FAIR! I WANT TO WIN!"))
						fight.mRounds = 9 + stage.mMood * 3;
					moveOnFloor(0.0f);
					const int beat = 21 - stage.mMood * 3;
					const bool other = ((fight.mTicks / beat) & 1) != 0;
					look(other ? props::WAWARIO_TANTRUM0 : props::WAWARIO_TANTRUM1, 0.0f, false);
					// Both eyes, like a fountain
					if (fight.mTicks % 10 == 0)
					{
						Thing& thing = fling(props::GEAR_BUBBLE, fight.mPosition + Vec2f(((fight.mTicks / 10) & 1) ? 12.0f : -12.0f, -50.0f), Vec2f((((fight.mTicks / 10) & 1) ? 1.0f : -1.0f) * (1.0f + roll() * 2.6f), -4.2f), 0.32f, 0.16f);
						thing.mBreaks = true;
					}
					if (fight.mTicks > 30 && fight.mTicks % beat == 0)
					{
						thud(8);
						const float side = other ? 1.0f : -1.0f;
						addPuffs(fight.mPosition + Vec2f(side * 34.0f, 0.0f), 2);
						if (fight.mRounds % 2 == 0)
							add(Thing::Kind::WAVE, fight.mPosition + Vec2f(side * 34.0f, 0.0f), Vec2f(side * (3.0f + 0.4f * (float)stage.mMood), 0.0f));
						if (fight.mRounds % 4 == 1)
						{
							static const char* const LINES[4] = { "NO! NO! NO!", "I'M TELLING MY MOTHER!", "WAAAAAAAH!", "I DIDN'T EVEN WANT TO WIN!" };
							shoutAny(LINES, 50);
							drop(gAct->mFalling, stage.mThem.x);
						}
						if (--fight.mRounds <= 0)
							finish("I'M NOT CRYING! IT'S GARLIC!");
					}
				}

				void doSumo()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("SUMO! I ATE FOR THIS ALL MY LIFE!"))
						fight.mRounds = 3 + stage.mMood;
					if (fight.mPart < 100)
					{
						// One leg up, as high as it goes. It doesn't go high
						const int beat = 46 - stage.mMood * 7;
						const bool other = (fight.mPart & 1) != 0;
						if (fight.mPartTicks < beat - 6)
							look(other ? props::WAWARIO_SUMO2 : props::WAWARIO_SUMO1, 0.0f, false);
						else
							look(props::WAWARIO_SUMO0, 0.0f, false);
						if (fight.mPartTicks < beat - 6)
							moveOnFloor(clamp(stage.mThem.x - fight.mPosition.x, -0.9f, 0.9f) * stage.mHaste);
						if (fight.mPartTicks == beat - 6)
						{
							thud(13);
							const float side = other ? -1.0f : 1.0f;
							addPuffs(fight.mPosition + Vec2f(side * 30.0f, 0.0f), 4);
							add(Thing::Kind::WAVE, fight.mPosition + Vec2f(30.0f, 0.0f), Vec2f(3.0f, 0.0f));
							add(Thing::Kind::WAVE, fight.mPosition + Vec2f(-30.0f, 0.0f), Vec2f(-3.0f, 0.0f));
						}
						if (fight.mPartTicks > beat + 8)
						{
							if (--fight.mRounds <= 0)
							{
								faceThem();
								shout("HAKKE-WAWAWA!!", 60);
								go(100);
							}
							else
								go(fight.mPart + 1);
						}
						return;
					}
					// Belly first, with both hands in front
					if (fight.mPartTicks < 26)
					{
						look(props::WAWARIO_SUMO0, 0.0f, false);
						return;
					}
					look(((fight.mTicks / 3) & 1) ? props::WAWARIO_ZOMBIE0 : props::WAWARIO_ZOMBIE1);
					gLook.mIsDangerous = true;
					gLook.mHasTrail = true;
					moveOnFloor(getWay() * std::min(2.0f + (float)(fight.mPartTicks - 26) * 0.25f, 8.0f) * stage.mHaste);
					if (fight.mTicks % 5 == 0)
						addPuffs(fight.mPosition, 1);
					if (fight.mToRight ? (fight.mPosition.x > stage.mRight - 12.0f) : (fight.mPosition.x < stage.mLeft + 12.0f))
					{
						thud(16);
						finish("I PUSHED THE WALL OUT! I WIN! ...NO?");
					}
				}

				void doButtons()
				{
					// Every day after lunch
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("I SHOULDN'T HAVE EATEN THE PLATE."))
						fight.mRounds = 4 + stage.mMood;
					faceThem();
					moveOnFloor(0.0f);
					const int beat = 44 - stage.mMood * 7;
					if (fight.mTicks < 30)
					{
						look(props::WAWARIO_BELLY0);
						return;
					}
					if (fight.mPartTicks >= beat)
						go(0);
					const bool popped = (fight.mPartTicks < 12 && fight.mPart == 0 && fight.mCombo == 0x77);
					look((popped || fight.mPartTicks < 14) ? props::WAWARIO_BELLY0 : props::WAWARIO_BELLY1, (fight.mPartTicks > beat - 18) ? std::sin((float)fight.mTicks * 1.9f) * 0.05f : 0.0f);
					if (fight.mPartTicks == beat - 1)
					{
						const Vec2f from = at(28.0f, 34.0f);
						Thing& thing = fling(props::GEAR_BUTTON, from, getAim(from, stage.mThem, 5.2f * stage.mHaste), 1.0f, 0.10f);
						thing.mBounces = 3;
						thing.mSpin = 0.5f;
						if (stage.mMood > 0)
						{
							Thing& another = fling(props::GEAR_BUTTON, from, Vec2f(getWay() * 2.4f, -5.0f), 1.0f, 0.18f);
							another.mBounces = 3;
							another.mSpin = -0.5f;
						}
						playSound(0x5d);
						addStars(from, 4);
						if (--fight.mRounds <= 0)
							finish("THAT WAS THE LAST ONE. DON'T LOOK DOWN.");
					}
				}

				void doDisco()
				{
					// Whoever doesn't dance has to pay
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("DISCO FLOOR! ONLY DARK TILES ARE FREE!", 90))
						fight.mRounds = 4 + stage.mMood;
					const int TILES = 6;
					const float width = (stage.mRight - stage.mLeft + 48.0f) / (float)TILES;
					moveOnFloor(clamp(stage.mMiddle - fight.mPosition.x, -3.0f, 3.0f));
					look(((fight.mTicks / 9) & 1) ? props::WAWARIO_DISCO0 : props::WAWARIO_DISCO1, 0.0f, false);
					const float ball = std::min((float)fight.mTicks * 1.6f, 46.0f);
					put(loot::BLACK_BALL, Vec2f(stage.mMiddle, stage.mTop + ball - 8.0f), (float)fight.mTicks * 0.05f, 0.8f);
					static const Color COLORS[4] = { Color(1.0f, 0.29f, 0.71f), Color(0.29f, 0.86f, 1.0f), Color(1.0f, 0.86f, 0.14f), Color(0.43f, 1.0f, 0.29f) };
					for (int k = 0; k < 7; ++k)
					{
						// What the ball throws around in the room doesn't hurt
						const float angle = (float)fight.mTicks * 0.03f + (float)k * 0.9f;
						drawLight(Vec2f(stage.mMiddle + std::cos(angle) * 170.0f, stage.mTop + 90.0f + std::sin(angle * 1.7f) * 50.0f), 2.5f, COLORS[k & 3]);
					}
					const int beat = 74 - stage.mMood * 9;
					if (fight.mTicks < 50)
						return;
					if (fight.mPart == 0 || fight.mPartTicks > beat)
					{
						if (fight.mPart != 0 && --fight.mRounds <= 0)
						{
							finish("I DANCED MY SHOES HOT! OW! OW!");
							return;
						}
						// Some of them, never all. And never the same ones twice in a row
						static const uint8 PATTERNS[6] = { 0x15, 0x2a, 0x33, 0x1e, 0x2d, 0x36 };
						int next = dice(6);
						if (PATTERNS[next] == (uint8)fight.mCombo)
							next = (next + 1) % 6;
						fight.mCombo = PATTERNS[next];
						go(1 + (fight.mPart & 1));
						return;
					}
					const bool isHot = (fight.mPartTicks > beat - 18);
					const bool isShown = isHot || ((fight.mPartTicks / 6) & 1) == 0;
					if (fight.mPartTicks == beat - 17)
					{
						playSound(0x79);
						gFight.mShake = std::max(gFight.mShake, 4);
					}
					for (int k = 0; k < TILES; ++k)
					{
						if (((fight.mCombo >> k) & 1) == 0 || !isShown)
							continue;
						const float left = stage.mLeft - 24.0f + width * (float)k;
						const float floor = getFloor(clamp(left + width * 0.5f, stage.mLeft, stage.mRight));
						Color color = COLORS[(k + fight.mPart) & 3];
						color.a = isHot ? 0.85f : 0.45f;
						const float high = isHot ? 40.0f : 5.0f;
						drawGlow(Vec2f(left + 2.0f, floor - high), Vec2f(width - 4.0f, high), color, 1);
						if (isHot && stage.mThem.x > left + 4.0f && stage.mThem.x < left + width - 4.0f && stage.mThem.y + 14.0f > floor - high && fight.mPartTicks < beat - 2)
							hurt(left + width * 0.5f);
					}
				}

				void doChorusLine()
				{
					// Four of him, arm in arm. Only one of them can be hit, and it's never the one with the best kick
					Fight& fight = gFight;
					const Stage stage = getStage();
					const int NUM = 4;
					static const float APART = 84.0f;
					if (begins("AND ONE, AND TWO, AND WAWAWA!"))
					{
						fight.mRounds = 2 + stage.mMood / 2;
						fight.mCombo = dice(NUM);
						fight.mToRight = (stage.mThem.x > stage.mMiddle);
						fight.mWay = fight.mToRight ? stage.mLeft - 60.0f : stage.mRight + 60.0f;
						addPuffs(fight.mPosition, 6);
					}
					fight.mWay += getWay() * (2.0f + 0.35f * (float)stage.mMood);
					const int step = (fight.mTicks / 4) % 17;
					if (fight.mTicks % 34 == 0)
						playSound(0x33);
					const uint8 picture = (uint8)(props::WAWARIO_LINE0 + step);
					for (int k = 0; k < NUM; ++k)
					{
						Vec2f here(fight.mWay - getWay() * APART * (float)k, 0.0f);
						here.y = getFloor(clamp(here.x, stage.mLeft, stage.mRight));
						if (k == fight.mCombo)
						{
							fight.mPosition = here;
							look(picture, 0.0f, false);
							continue;
						}
						put(picture, here, 0.0f, 1.0f, false, false, Color(0.86f, 0.86f, 1.0f, 0.86f));
						if (!isAttacking())
							touches(here + Vec2f(0.0f, -26.0f * fight.mSize), 11.0f, 18.0f);
					}
					const float last = fight.mWay - getWay() * APART * (float)(NUM - 1);
					if (fight.mToRight ? (last > stage.mRight + 60.0f) : (last < stage.mLeft - 60.0f))
					{
						if (--fight.mRounds > 0)
						{
							fight.mCombo = (fight.mCombo + 1 + dice(NUM - 1)) % NUM;
							fight.mToRight = !fight.mToRight;
							fight.mWay = fight.mToRight ? stage.mLeft - 60.0f : stage.mRight + 60.0f;
							shout("OTHER LEG! NO, THE OTHER ONE!", 60);
							return;
						}
						fight.mToRight = !fight.mToRight;
						fight.mPosition = Vec2f(fight.mToRight ? stage.mLeft : stage.mRight, stage.mFloor);
						finish("THE OTHERS WANT TO GET PAID NOW.");
					}
				}

				void doRobot()
				{
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("BEEP. BOOP. I AM. A TOASTER."))
						fight.mRounds = 9 + stage.mMood * 3;
					const int beat = 22 - stage.mMood * 3;
					const int now = fight.mTicks % beat;
					const int step = fight.mTicks / beat;
					look((step & 1) ? props::WAWARIO_ROBOT0 : props::WAWARIO_ROBOT1);
					if (now < 5 && step > 0)
						moveOnFloor(getWay() * 6.4f * stage.mHaste);
					if (now == 0 && fight.mTicks > 1)
					{
						playSound((step & 1) ? 0x33 : 0x5b);
						if (step % 3 == 0)
							faceThem();
						if (step % 3 == 2)
						{
							static const char* const LINES[4] = { "PUNCH. EXE.", "INSERT. BREAD.", "ERROR. 404. BRAIN.", "PLEASE. RATE. MY. PUNCH." };
							shoutAny(LINES, 46);
							Thing& thing = fling(props::GEAR_BIGFIST, at(40.0f, 38.0f), Vec2f(getWay() * 6.6f * stage.mHaste, 0.0f), 0.8f);
							thing.mTurnsBack = true;
							thing.mPointsAhead = true;
							thing.mStays = 120;
							playSound(0x4d);
						}
						if (--fight.mRounds <= 0)
							finish("BATTERY. LOW. WAWAaaaa...");
					}
				}

				void doSneak()
				{
					// On his toes. They can hear those in the next zone
					Fight& fight = gFight;
					const Stage stage = getStage();
					if (begins("SHHH! I'M NOT HERE! KEEP WALKING!"))
						fight.mRounds = 2 + stage.mMood / 2;
					if (fight.mPart == 0)
					{
						const float side = (EmulatorInterface::instance().readMemory8(0xffffb02a) & 0x01) ? 1.0f : -1.0f;
						const float aim = clamp(stage.mThem.x + side * 58.0f, stage.mLeft, stage.mRight);
						runTo(aim, ((fight.mTicks / 12) & 1) ? 3.4f * stage.mHaste : 0.6f);
						if (std::fabs(aim - fight.mPosition.x) < 8.0f)
							faceThem();
						look(((fight.mTicks / 12) & 1) ? props::WAWARIO_SNEAK0 : props::WAWARIO_SNEAK1);
						gLook.mColor = Color(1.0f, 1.0f, 1.0f, 0.42f);
						gLook.mIsSafe = (fight.mPartTicks < 20);
						if (fight.mTicks % 24 == 0)
						{
							playSound(0x5d);
							addPuffs(fight.mPosition, 1);
						}
						if (fight.mPartTicks > (int)(96.0f / stage.mHaste))
						{
							faceThem();
							go(1);
						}
						return;
					}
					if (fight.mPartTicks < 12)
					{
						look(props::WAWARIO_INHALE);
						return;
					}
					look(((fight.mTicks / 3) & 1) ? props::WAWARIO_SHOUT0 : props::WAWARIO_SHOUT1);
					if (fight.mPartTicks == 12)
					{
						shout("BOOOOO! WAWA!", 46);
						playSound(0x82);
						thud(12);
						const int number = 7 + stage.mMood * 2;
						for (int k = 0; k < number; ++k)
						{
							const float angle = -PI * (float)k / (float)(number - 1);
							Thing& thing = fling((k & 1) ? props::GEAR_NOTE0 : props::THROWN_GARLIC, getMiddle(), Vec2f(std::cos(angle), std::sin(angle)) * 3.4f, 0.8f);
							thing.mBreaks = true;
						}
					}
					if (fight.mPartTicks > 46)
					{
						if (--fight.mRounds > 0)
						{
							shout("OKAY, NOW I'M REALLY NOT HERE!", 60);
							go(0);
						}
						else
							finish("I SCARED SOMEBODY! ...IT WAS ME.");
					}
				}


				#define OWN(function)	{ &function, Move::ACTS }
				#define LIKE(move)		{ nullptr, Move::move }
				#define NONE			{ nullptr, Move::GONE }

				const Act ACTS[] =
				{
					{ 0x0000, 0, 0, "the human flamethrower",						"FIRE? I EAT FIRE! AND BURP IT!",		Finale::MEGA,	false,	loot::BOMB,	loot::LOG,			{ OWN(doBurpJet), LIKE(BREATHES), OWN(doSneeze), LIKE(BLAZES), NONE, NONE } },
					{ 0x0001, 0, 0, "his own cannonball",							"BOATS? BOMBS? I'M BOTH!",				Finale::MEGA,	false,	loot::BOMB,	loot::LOG,			{ OWN(doCannon), OWN(doBombRun), OWN(doButtons), LIKE(BREATHES), OWN(doChorusLine), NONE } },
					{ 0x0100, 0, 0, "the washing machine",							"WHO NEEDS A FAN? I SPIN MYSELF!",		Finale::MEGA,	false,	props::THROWN_GARLIC,	loot::SPIKE_BALL,	{ LIKE(VORTEX), LIKE(ORBITS), OWN(doNap), NONE, NONE, NONE } },
					{ 0x0101, 0, 0, "captain of the rubber duck",					"IT'S BATH TIME! THE DUCK SAID SO!",	Finale::MEGA,	false,	props::THROWN_GARLIC,	loot::SPIKE_BALL,	{ OWN(doRubberDuck), OWN(doBigWave), OWN(doOpera), OWN(doGeysers), LIKE(VORTEX), NONE } },
					{ 0x0200, 0, 0, "head like a brick, brain, too",				"DRILLS ARE FOR WIMPS! I USE MY FACE!",	Finale::POCKET,	false,	loot::ROCK,	loot::ROCK,		{ OWN(doHeadbutts), LIKE(DIGS), OWN(doTantrum), LIKE(QUAKES), NONE, NONE } },
					{ 0x0201, 0, 0, "wears a drill to dinner",						"NICE DRILL! IT'S MY HAT NOW!",			Finale::MEGA,	false,	loot::ROCK,	loot::ROCK,		{ OWN(doDrillHat), OWN(doHelicopter), OWN(doSneeze), LIKE(DIGS), NONE, NONE } },
					{ 0x0300, 0, 0, "the pinball with a moustache",					"I'M THE BALL! 9000 POINTS!",			Finale::POCKET,	false,	loot::BUMPER0,	loot::BUMPER0,		{ LIKE(PINBALLS), OWN(doDisco), OWN(doSpinningTop), OWN(doSlots), NONE, NONE } },
					{ 0x0301, 0, 0, "9000 volts and no idea",						"I LICKED THE SOCKET! TWICE!",			Finale::GOLDEN,	false,	loot::BUMPER0,	loot::BUMPER0,		{ OWN(doStatic), OWN(doMagnet), OWN(doChorusLine), LIKE(PINBALLS), NONE, NONE } },
					{ 0x0400, 0, 0, "gravity's worst customer",						"CEILINGS ARE JUST SHY FLOORS!",		Finale::POCKET,	false,	loot::SPIKE_BALL,	loot::SPIKE_BALL,	{ LIKE(LAPS), OWN(doWreckingBall), OWN(doRobot), OWN(doMissiles), NONE, NONE } },
					{ 0x0401, 0x06fd00, 0x0705e9, "laser eyes, no glasses",			"PEW PEW! THAT'S ME DOING THAT!",		Finale::MEGA,	false,	loot::SPIKE_BALL,	loot::SPIKE_BALL,	{ OWN(doLaserEyes), OWN(doMissiles), OWN(doSneak), NONE, NONE, NONE } },
					{ 0x0401, 0, 0, "the prize in the claw machine",				"THAT CLAW NEVER LETS ME WIN!",			Finale::MEGA,	false,	loot::SPIKE_BALL,	loot::SPIKE_BALL,	{ OWN(doClaw), OWN(doMissiles), OWN(doButtons), OWN(doLaserEyes), NONE, NONE } },
					{ 0x0500, 0, 0, "the snowball's brain",							"IT'S COLD! I'LL WEAR THE SNOW!",		Finale::MEGA,	false,	loot::CRYSTAL,	loot::SNOW,		{ OWN(doSnowball), LIKE(ORBITS), OWN(doSneeze), OWN(doSnowballFight), NONE, NONE } },
					{ 0x0501, 0x071100, 0x071bcd, "the snowball's brain",			"IT'S COLD! I'LL WEAR THE SNOW!",		Finale::MEGA,	false,	loot::CRYSTAL,	loot::SNOW,		{ OWN(doSnowball), LIKE(ORBITS), OWN(doSneeze), OWN(doSnowballFight), NONE, NONE } },
					{ 0x0501, 0, 0, "world champion on ice, he says",				"FREEZE! NO, REALLY! IT'S FREEZING!",	Finale::POCKET,	false,	loot::CRYSTAL,	loot::SNOW,		{ OWN(doIceSkates), OWN(doIceBreath), OWN(doOpera), LIKE(QUAKES), NONE, NONE } },
					{ 0x0600, 0, 0, "bert, berta and wawa",							"TWO HAMMERS? I HAVE TWO HANDS!",		Finale::MEGA,	false,	loot::SPIKE_BALL,	loot::SPIKE_BALL,	{ OWN(doHammerWhirl), OWN(doHammerTime), OWN(doRobot), LIKE(WINDS_UP), NONE, NONE } },
					{ 0x0601, 0x0738d0, 0x073fff, "the juggler with no fear",		"CATCH! NO? THEN I'LL CATCH!",			Finale::POCKET,	false,	loot::SPIKE_BALL,	loot::SPIKE_BALL,	{ OWN(doBowling), OWN(doJuggling), OWN(doTantrum), NONE, NONE, NONE } },
					{ 0x0601, 0x072000, 0x0738cf, "a rocket with a belly",			"I'M A BEAM! LOOK HOW I'M BEAMING!",		Finale::GOLDEN,	false,	loot::BOMB,	loot::SPIKE_BALL,	{ OWN(doLaserEyes), OWN(doBombRun), OWN(doButtons), LIKE(ORBITS), NONE, NONE } },
					{ 0x0601, 0, 0, "arms like tree trunks, one of them",			"BIG ARMS? LOOK AT THIS ONE!",			Finale::MEGA,	false,	loot::SPIKE_BALL,	loot::SPIKE_BALL,	{ OWN(doRocketFist), OWN(doPileDriver), OWN(doSumo), LIKE(WINDS_UP), NONE, NONE } },
					{ 0x0700, 0, 0, "lumberjack of the year",						"TIMBERRRR! WHAT'S A TIMBER?",			Finale::MEGA,	false,	loot::LOG,		loot::LOG,			{ OWN(doTreeTower), OWN(doAxeThrow), OWN(doNap), LIKE(BOWLS), NONE, NONE } },
					{ 0x0701, 0, 0, "the weatherman",								"NOW THE FORECAST: WAWA! ALL DAY!",		Finale::GOLDEN,	false,	loot::LOG,		loot::LOG,			{ OWN(doPoppins), OWN(doWindyRun), OWN(doTantrum), NONE, NONE, NONE } },
					{ 0x0800, 0, 0, "the mummy's boy",								"I FOUND SAND IN PLACES!",				Finale::MEGA,	false,	loot::ROCK,	loot::ROCK,		{ OWN(doMummy), LIKE(DIGS), OWN(doSneak), NONE, NONE, NONE } },
					{ 0x0801, 0, 0, "the mummy's boy",								"I'M WRAPPED UP! IT'S 2-PLY!",			Finale::MEGA,	false,	loot::ROCK,	loot::ROCK,		{ OWN(doMummy), OWN(doGhosts), OWN(doSneak), LIKE(DIGS), NONE, NONE } },
					{ 0x0900, 0, 0, "too hot to handle",							"THE FLOOR IS LAVA! I MADE IT LAVA!",	Finale::MEGA,	false,	loot::FIREBALL,	loot::FIREBALL,		{ OWN(doHotPotato), OWN(doBigHands), OWN(doButtons), LIKE(BLAZES), NONE, NONE } },
					{ 0x1600, 0, 0, "the lava surfer",								"I'M NOT SWEATING! I'M MELTING!",		Finale::GOLDEN,	false,	loot::FIREBALL,	loot::FIREBALL,		{ OWN(doLavaSurf), OWN(doVolcano), OWN(doSumo), OWN(doHotPotato), NONE, NONE } },
					{ 0x1601, 0, 0, "the treasure hunter",							"SHINY! MINE! ALL MINE!",				Finale::GOLDEN,	false,	props::THROWN_COIN0,	loot::SPIKE_BALL,	{ OWN(doMagnet), OWN(doRoyalOrder), OWN(doTantrum), OWN(doRocketFist), NONE, NONE } },
					{ 0x0a00, 0x07a200, 0x07a6a5, "a ball on a chain",				"GREEN HILLS! I WASN'T INVITED!",		Finale::POCKET,	false,	loot::SPIKE_BALL,	loot::RED_BALL1,	{ OWN(doWreckingBall), LIKE(BOWLS), OWN(doNap), NONE, NONE, NONE } },
					{ 0x0a00, 0x07a6a6, 0x07b287, "father of seven",				"METROPOLIS? I CAN'T EVEN SPELL IT!",	Finale::POCKET,	false,	loot::SPIKE_BALL,	loot::RED_BALL1,	{ OWN(doLittleOnes), LIKE(ORBITS), OWN(doChorusLine), LIKE(CROWD), NONE, NONE } },
					{ 0x0a00, 0, 0, "wawa sonic (it's a bucket)",					"METAL SONIC? MORE LIKE MEATBALL SONIC!",	Finale::GOLDEN,	false,	props::THROWN_COIN0,	loot::SPIKE_BALL,	{ OWN(doMetalDash), OWN(doMetalSparks), OWN(doRobot), LIKE(BLINKS), NONE, NONE } },
					{ 0x0a01, 0, 0, "wawa sonic (it's a bucket)",					"METAL SONIC? MORE LIKE MEATBALL SONIC!",	Finale::GOLDEN,	true,	props::THROWN_COIN0,	loot::SPIKE_BALL,	{ OWN(doMetalDash), OWN(doMetalSparks), LIKE(BLINKS), NONE } },
					{ 0x0b00, 0, 0, "the eye in the sky needs glasses",				"RED EYE? I HAVEN'T SLEPT EITHER!",		Finale::MEGA,	false,	loot::ASTEROID,	loot::ASTEROID,		{ OWN(doLaserEyes), OWN(doBlackHole), OWN(doDisco), LIKE(ORBITS), NONE, NONE } },
					{ 0x0b01, 0, 0, "up is down, down is lunch",					"GRAVITY? NEVER HEARD OF HIM!",			Finale::MEGA,	false,	loot::ASTEROID,	loot::ASTEROID,		{ OWN(doUpsideDown), OWN(doBlackHole), OWN(doSneeze), LIKE(LAPS), NONE, NONE } },
					{ 0x1700, 0x080160, 0x0803ff, "thief of the century (the 1st one)",	"FINDERS KEEPERS! LOSERS RUN!",			Finale::POCKET,	true,	loot::BOMB,		loot::ASTEROID,		{ OWN(doGetaway), NONE, NONE, NONE } },
					{ 0x1700, 0, 0, "emperor of everything, since today",			"THE LAST BOSS IS ME! IT WAS ALWAYS ME!",	Finale::MEGA,	true,	loot::ASTEROID,	loot::ASTEROID,		{ OWN(doGiantHands), OWN(doLaserEyes), OWN(doBlackHole), NONE } },
					{ 0x0c00, 0, 0, "he can't breathe here either",					"I'M FLYING! WHY AM I FLYING?!",		Finale::GOLDEN,	true,	loot::ASTEROID,	loot::ASTEROID,		{ OWN(doMoonPunch), OWN(doWarpSpeed), OWN(doWaveOfWawa), OWN(doMissileRodeo), OWN(doGarlicStars) } },
					{ 0xffff, 0, 0, "lord of the castle, best at everything",		"WELCOME TO MY CASTLE! NOW GET OUT!",	Finale::MEGA,	false,	props::THROWN_COIN0,	loot::SPIKE_BALL,	{ OWN(doStolenShields), OWN(doRoyalOrder), OWN(doOpera), OWN(doStolenShields), LIKE(CROWD), OWN(doDisco) } }
				};
				#undef OWN
				#undef LIKE
				#undef NONE
			}


			void updateGiant()		{ doGiant(); }

			const Act& findAct(uint16 zoneAct, uint32 code)
			{
				for (const Act& act : ACTS)
				{
					if (act.mZoneAct == zoneAct && (act.mLast == 0 || (code >= act.mFirst && code <= act.mLast)))
						return act;
				}
				return ACTS[sizeof(ACTS) / sizeof(ACTS[0]) - 1];
			}
		}
	}
}

#endif
