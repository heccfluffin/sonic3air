/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, the rules (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBoxing.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <algorithm>
#include <cstdio>


namespace n3ds
{
	namespace boxing
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_boxing.txt";
			const char* const FIRST_LINE = "boxing 1";

			const int PUNCH_LANDS = 5;
			const int RING_PUNCH_LANDS = 16;
			const int SWING_TICKS = 16;
			const int BALL_BACK_FIRST[NUM_VOLLEYS] = { 15, 13, 11 };		// That many ticks before it's there it can be hit, until the very last one
			const int COUNTER_FIRST = 17;			// Ticks before it arrives: that's when his glove glints
			const int COUNTER_LAST = 4;
			const int SWAY_TICKS = 46;			// That long he stays there
			const int SWAY_THERE = 7;
			const int DODGE_FIRST = 2;				// Later than that and he's already there
			const int DODGE_TICKS = 26;
			const int DODGE_LONGEST = 46;
			const int EFFORT = 1000;
			const int LAST_PUNCH_STARTS = 130;

			struct RoundSettings
			{
				int mHealth;
				int mSpeed;							// Percent of the usual ticks for everything that's coming
				int mPause;							// Between two moves, at least
				int mPauseMore;
				int mOpenTicks;
				int mHits;							// As long as he's open
				int mSways;							// How often he gets out of the way, in percent
			};
			const RoundSettings ROUNDS[NUM_ROUNDS + 1] =
			{
				{ 190, 100, 62, 44, 104, 6, 0 },
				{ 270,  86, 42, 34,  88, 6, 35 },
				{ 330,  74, 26, 26,  76, 5, 50 },
				{ 210,  92, 46, 36,  94, 6, 30 }		// Only visiting
			};

			struct Chance
			{
				Move mMove;
				int mWeight;
			};
			const Chance MOVES[NUM_ROUNDS + 1][11] =
			{
				{ { Move::STRAIGHT, 3 }, { Move::HOOK, 3 }, { Move::BUMP, 2 }, { Move::POUND, 2 }, { Move::FLURRY, 1 }, { Move::GARLIC, 1 } },
				{ { Move::STRAIGHT, 1 }, { Move::FEINT, 2 }, { Move::HOOK, 1 }, { Move::COMBO, 3 }, { Move::POUND, 1 }, { Move::FLURRY, 2 }, { Move::BREATH, 2 }, { Move::BALL, 3 }, { Move::GARLIC, 1 }, { Move::CHARGE, 3 } },
				{ { Move::COMBO, 3 }, { Move::PHANTOMS, 3 }, { Move::SPIN, 2 }, { Move::BALL, 2 }, { Move::BREATH, 1 }, { Move::POUND, 1 }, { Move::FLURRY, 2 }, { Move::FEINT, 2 }, { Move::BUMP, 1 }, { Move::GARLIC, 1 }, { Move::CHARGE, 3 } },
				{ { Move::STRAIGHT, 1 }, { Move::HOOK, 2 }, { Move::BUMP, 1 }, { Move::COMBO, 2 }, { Move::PHANTOMS, 2 }, { Move::SPIN, 1 }, { Move::BALL, 2 }, { Move::BREATH, 2 }, { Move::POUND, 2 }, { Move::FLURRY, 1 }, { Move::CHARGE, 2 } }
			};

			// What each round begins with: whatever's new in it, one after the other
			const Move FIRST_MOVES[NUM_ROUNDS + 1][5] =
			{
				{ Move::STRAIGHT, Move::HOOK, Move::STRAIGHT, Move::BUMP, Move::POUND },
				{ Move::GARLIC, Move::BALL, Move::COMBO, Move::CHARGE, Move::COUNT },
				{ Move::PHANTOMS, Move::SPIN, Move::COMBO, Move::COUNT, Move::COUNT },
				{ Move::STRAIGHT, Move::HOOK, Move::COUNT, Move::COUNT, Move::COUNT }
			};

			int getDamage(Hit hit)
			{
				switch (hit)
				{
					case Hit::STRAIGHT:	return 14;
					case Hit::HOOK:		return 17;
					case Hit::BUMP:		return 22;
					case Hit::POUND:	return 24;
					case Hit::BREATH:	return 18;
					case Hit::BALL:		return 18;
					case Hit::SPIN:		return 13;
					case Hit::CHARGE:	return 15;
					default:			return 18;
				}
			}

			bool canBeBlocked(Hit hit)
			{
				return (hit != Hit::BUMP && hit != Hit::POUND && hit != Hit::BREATH && hit != Hit::CHARGE);
			}

			uint32_t getNextRandom(uint32_t& state)
			{
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return state >> 4;
			}
		}


		uint32_t Match::random(uint32_t range)
		{
			const uint32_t value = getNextRandom(mRandom);
			return (range == 0) ? 0 : (value % range);
		}

		void Match::add(Event::Type type, int value, int side)
		{
			if (nullptr == mEvents)
				return;
			Event event;
			event.mType = type;
			event.mValue = value;
			event.mSide = side;
			mEvents->push_back(event);
		}

		void Match::start(uint32_t seed, bool isShort, int round, bool isLesson, bool canSkip)
		{
			*this = Match();
			mCanSkip = canSkip;
			mRandom = (seed * 2654435761u) | 1;
			mIsShort = isShort;
			mIsLesson = isLesson;
			mRound = mFirstRound = std::max(0, std::min(round, NUM_ROUNDS - 1));
			startRound();
			setPhase((mFirstRound == 0) ? Phase::ENTRANCE : Phase::ROUND);
		}

		void Match::setPhase(Phase phase)
		{
			mPhase = phase;
			mPhaseTicks = 0;
			mCount = 0;
			mEffort = 0;
			mEffortParts = 0;
			mWanted = 0;
		}

		void Match::startRound()
		{
			mHisMaxHealth = mHisHealth = ROUNDS[mIsShort ? NUM_ROUNDS : mRound].mHealth;
			mMoves = 0;
			mLastMove = Move::COUNT;
			mIsGreen = false;
			mIsUltimate = false;
			mRage = 0;
			mPassed = mVolley = 0;
			mWasted = 0;
			mWasInSky = false;
			mPlayer = Player::READY;
			mPlayerTicks = 0;
			mIsGuardLow = false;
			guard(50 + (int)random(50));
			setPhase(Phase::ROUND);

			// He's in a different mood each time
			const auto& moves = MOVES[mIsShort ? NUM_ROUNDS : mRound];
			for (int& taste : mTaste)
				taste = 50 + (int)random(4) * 50;
			do
			{
				mFavorite = moves[random(11)].mMove;
			}
			while (mFavorite == Move::STRAIGHT || mFavorite == Move::GARLIC);		// That's what the empty places are, too
			mTaste[(int)mFavorite] = 400;
		}

		void Match::setBoxer(Boxer boxer, int length)
		{
			mBoxer = boxer;
			mBoxerTicks = 0;
			mBoxerLength = std::max(length, 1);
		}

		void Match::guard(int ticks)
		{
			mPokes = 0;
			mHasSwayed = false;
			mHitsLeft = 0;
			mOpenTicks = 0;
			mNumStrikes = 0;
			mStrike = 0;
			mIsBallReturned = false;
			if (random(3) != 0)
				mIsGuardLow = !mIsGuardLow;
			setBoxer(Boxer::GUARD, ticks);
		}

		void Match::open(int ticks, int hits)
		{
			mNumStrikes = 0;
			mStrike = 0;
			mIsBallReturned = false;
			mOpenTicks = ticks;
			mHitsLeft = hits;
			setBoxer(Boxer::OPEN, ticks);
		}

		void Match::pickMove()
		{
			if (mIsUltimate)
			{
				startUltimate();
				return;
			}
			const int set = mIsShort ? NUM_ROUNDS : mRound;
			const int index = mMoves++;
			if (mIsLesson && index < 5 && FIRST_MOVES[set][index] != Move::COUNT)
			{
				startMove(FIRST_MOVES[set][index]);
				return;
			}
			int total = 0;
			const auto getWeight = [&](const Chance& chance)
			{
				if (chance.mMove == mLastMove)
					return 0;
				// Nobody eats when he's full
				if (chance.mMove == Move::GARLIC && mHisHealth * 10 > mHisMaxHealth * 7)
					return 0;
				return chance.mWeight * mTaste[(int)chance.mMove];
			};
			for (const Chance& chance : MOVES[set])
				total += getWeight(chance);
			int value = (int)random((uint32_t)total);
			for (const Chance& chance : MOVES[set])
			{
				value -= getWeight(chance);
				if (value < 0)
				{
					startMove(chance.mMove);
					return;
				}
			}
			startMove(Move::STRAIGHT);
		}

		void Match::startMove(Move move)
		{
			mMove = mLastMove = move;
			mNumStrikes = 0;
			mStrike = 0;
			const int speed = ROUNDS[mIsShort ? NUM_ROUNDS : mRound].mSpeed * ((mHisHealth * 10 < mHisMaxHealth * 4) ? 93 : 100) / 100;		// Worried
			int8_t side = (random(2) == 0) ? -1 : 1;
			const auto addStrike = [&](Hit hit, int8_t from, int wind, bool isRed = false)
			{
				Strike& strike = mStrikes[mNumStrikes++];
				strike.mHit = hit;
				strike.mSide = from;
				strike.mWind = (int16_t)(wind * speed / 100);
				strike.mIsRed = isRed;
			};
			const int round = mIsShort ? 1 : mRound;
			switch (move)
			{
				case Move::STRAIGHT:
					addStrike(Hit::STRAIGHT, side, 52);
					break;
				case Move::FEINT:
					addStrike(Hit::STRAIGHT, side, 74 + (int)random(3) * 16);
					break;
				case Move::HOOK:
					addStrike(Hit::HOOK, side, 56);
					break;
				case Move::BUMP:
					addStrike(Hit::BUMP, side, 64);
					break;
				case Move::POUND:
					addStrike(Hit::POUND, side, 96 + (int)random(3) * 12);
					break;
				case Move::FLURRY:
				{
					const int count = 2 + round + (int)random(2);
					for (int k = 0; k < count; ++k, side = (int8_t)-side)
						addStrike(Hit::STRAIGHT, side, (k == 0) ? 62 : 44);
					break;
				}
				case Move::BREATH:
					addStrike(Hit::BREATH, side, 66);
					break;
				case Move::BALL:
				{
					// The red ones want to go home
					const int count = (round == 2) ? 2 : 1;
					for (int k = 0; k < count; ++k)
						addStrike(Hit::BALL, side, (k == 0) ? 84 : 66, (k == count - 1) ? (random(4) != 0) : false);
					break;
				}
				case Move::SPIN:
				{
					const int count = 2 + (int)random(2);
					for (int k = 0; k < count; ++k, side = (int8_t)-side)
						addStrike(Hit::SPIN, side, (k == 0) ? 74 : 58);
					break;
				}
				case Move::PHANTOMS:
				{
					const int count = (round == 2 && mMoves > 1) ? 2 : 1;
					for (int k = 0; k < count; ++k)
						addStrike(Hit::PHANTOM, (int8_t)((int)random(3) - 1), (k == 0) ? 100 : 86);
					break;
				}
				case Move::CHARGE:
				{
					// Three times, sometimes only twice, one right after the other, and each time the glove that glows is the one that comes. Any order, but never the same one
					// three times. Then he's open. Unless there's a bowling ball left, in the last round
					int8_t sides[3];
					for (int8_t& which : sides)
						which = (random(2) == 0) ? -1 : 1;
					if (sides[0] == sides[1] && sides[1] == sides[2])
						sides[1 + random(2)] *= -1;
					const int count = (random(10) < 3) ? 2 : 3;
					for (int k = 0; k < count; ++k)
						addStrike(Hit::CHARGE, sides[k], (k == 0) ? 66 : 48);
					if (count == 3 && round == 2 && random(2) == 0)
						addStrike(Hit::BALL, side, 88, random(4) != 0);
					break;
				}
				case Move::COMBO:
				{
					const int count = (round == 2) ? 3 : 2;
					for (int k = 0; k < count; ++k, side = (int8_t)-side)
					{
						const bool isLast = (k == count - 1);
						const uint32_t kind = random(isLast ? 3 : 2);
						addStrike((kind == 0) ? Hit::STRAIGHT : (kind == 1) ? Hit::HOOK : Hit::BUMP, side, (k == 0) ? 56 : 50);
					}
					break;
				}
				default:
					setBoxer(Boxer::GARLIC, 96);
					add(Event::Type::EAT);
					return;
			}
			startStrike();
		}

		bool Match::punish()
		{
			// One that only hits his gloves is nothing. Who keeps doing that gets one back, and it can be seen coming like all the others.
			// Whoever gets out of its way finds him wide open
			if (mWasted < ((mRound == 0 && !mIsShort) ? 3 : 2))
				return false;
			mWasted = 0;
			mMove = Move::STRAIGHT;
			mNumStrikes = 1;
			mStrike = 0;
			mIsBallReturned = false;
			mStrikes[0] = Strike();
			mStrikes[0].mHit = Hit::STRAIGHT;
			mStrikes[0].mSide = (int8_t)((random(2) == 0) ? -1 : 1);
			mStrikes[0].mWind = 46;
			add(Event::Type::PUNISH);
			startStrike();
			return true;
		}

		void Match::startUltimate()
		{
			struct Part { Move mMove; Hit mHit; int mWind; };
			static const Part PARTS[NUM_ULTIMATE] =
			{
				{ Move::STRAIGHT, Hit::STRAIGHT, 52 }, { Move::FEINT, Hit::STRAIGHT, 86 }, { Move::HOOK, Hit::HOOK, 56 },
				{ Move::BUMP, Hit::BUMP, 64 }, { Move::POUND, Hit::POUND, 96 }, { Move::BREATH, Hit::BREATH, 66 },
				{ Move::BALL, Hit::BALL, 80 }, { Move::SPIN, Hit::SPIN, 66 }, { Move::PHANTOMS, Hit::PHANTOM, 92 }
			};
			Strike& strike = mStrikes[0];
			mNumStrikes = 1;
			mStrike = 0;
			mIsBallReturned = false;
			strike.mSide = (int8_t)((random(2) == 0) ? -1 : 1);
			strike.mIsRed = false;
			if (mPassed >= NUM_ULTIMATE)
			{
				// Out of ideas. So it's up into the sky, with the largest ball there is, and it's faster each time it comes back
				static const int WINDS[NUM_VOLLEYS] = { 262, 58, 48 };
				mMove = Move::BALL;
				strike.mHit = Hit::BALL;
				strike.mIsRed = true;
				strike.mWind = (int16_t)((mVolley == 0 && mWasInSky) ? 84 : WINDS[std::min(mVolley, NUM_VOLLEYS - 1)]);
				mWasInSky = true;
			}
			else
			{
				const Part& part = PARTS[mOrder[mPassed]];
				mMove = part.mMove;
				strike.mHit = part.mHit;
				if (part.mHit == Hit::PHANTOM)
					strike.mSide = (int8_t)((int)random(3) - 1);
				// He's in a hurry, and more and more so
				strike.mWind = (int16_t)(part.mWind * (72 - mPassed * 2) / 100);
			}
			mLastMove = mMove;
			startStrike();
		}

		void Match::startStrike()
		{
			mWasHit = false;
			mWasDodged = false;
			setBoxer(Boxer::WIND, mStrikes[mStrike].mWind);
			add(Event::Type::WIND, (int)mStrikes[mStrike].mHit, mStrikes[mStrike].mSide);
		}

		bool Match::isEvaded(const Strike& strike) const
		{
			const bool isAway = (mPlayerTicks >= DODGE_FIRST);
			const bool left = (mPlayer == Player::LEFT && isAway);
			const bool right = (mPlayer == Player::RIGHT && isAway);
			const bool duck = (mPlayer == Player::DUCK && isAway);
			switch (strike.mHit)
			{
				case Hit::HOOK:
				case Hit::SPIN:		return duck;
				case Hit::BREATH:
				case Hit::CHARGE:	return (strike.mSide < 0) ? right : left;
				case Hit::PHANTOM:	return (strike.mSide < 0) ? right : (strike.mSide > 0) ? left : duck;
				default:			return left || right;
			}
		}

		void Match::strike()
		{
			const Strike& strike = mStrikes[mStrike];
			setBoxer(Boxer::SWING, SWING_TICKS);
			add(Event::Type::SWING, (int)strike.mHit, strike.mSide);
			if (strike.mHit == Hit::POUND)
				add(Event::Type::LAND);
			if (isEvaded(strike))
			{
				++mDodges;
				mWasDodged = true;
				add(Event::Type::MISSED, (int)strike.mHit, strike.mSide);
				return;
			}
			static const int STRENGTH[NUM_ROUNDS + 1] = { 100, 118, 136, 100 };
			int damage = getDamage(strike.mHit) * STRENGTH[mIsShort ? NUM_ROUNDS : mRound] / 100;
			if (mIsUltimate)
				damage = damage * 55 / 100;		// Fast, but not that hard: it has to be dodged again anyway
			if (mPlayer == Player::BLOCK && canBeBlocked(strike.mHit))
			{
				damage = damage * 3 / 10;
				mHealth = std::max(mHealth - damage, 1);		// Nobody goes down like that
				add(Event::Type::PLAYER_BLOCKED, damage, strike.mSide);
				return;
			}
			mWasHit = true;
			hurtPlayer(damage);
		}

		void Match::hurtPlayer(int damage)
		{
			++mHitsTaken;
			mHealth = std::max(mHealth - damage, 0);
			mPlayer = Player::HURT;
			mPlayerTicks = 0;
			mWanted = 0;
			add(Event::Type::PLAYER_HIT, damage);
			if (mHealth == 0)
			{
				++mTimesDown;
				add(Event::Type::PLAYER_DOWN, mTimesDown);
				setPhase(Phase::PLAYER_DOWN);
			}
		}

		void Match::hurtBoxer(int damage, bool isHard)
		{
			mHisHealth = std::max(mHisHealth - damage, 0);
			mWasted = 0;
			mHurtSide = mPunchSide;
			mIsHurtHigh = mIsPunchHigh || isHard;
			mIsHurtHard = isHard;
			add(Event::Type::HIT, damage, mPunchSide);
			if (mHisHealth > 0)
				return;
			if (!mIsShort && mRound == NUM_ROUNDS - 1)
			{
				// Not like that!
				add(Event::Type::LAST_PUNCH);
				setPhase(Phase::LAST_PUNCH);
				mEffortParts = EFFORT / 2;
				mEffort = 50;
			}
			else
			{
				add(mIsShort ? Event::Type::KNOCKOUT : Event::Type::DOWN);
				setPhase(mIsShort ? Phase::KNOCKOUT : Phase::HE_IS_DOWN);
			}
		}

		void Match::land()
		{
			const bool withRing = (mPlayer == Player::RING_PUNCH);
			const RoundSettings& settings = ROUNDS[mIsShort ? NUM_ROUNDS : mRound];
			const int damage = withRing ? 15 : 4;
			const auto onGuarded = [&]()
			{
				mWasGuarded = true;
				add(Event::Type::GUARDED, 0, mPunchSide);
			};
			const auto winRing = [&]()
			{
				if (mRings < MAX_RINGS)
				{
					++mRings;
					add(Event::Type::RING, mRings);
				}
			};
			switch (mBoxer)
			{
				case Boxer::OPEN:
				case Boxer::HURT:
				{
					if (mHitsLeft <= 0)
					{
						onGuarded();
						break;
					}
					if (mBoxer == Boxer::OPEN)
						mOpenTicks = std::max(mBoxerLength - mBoxerTicks, 20);
					--mHitsLeft;
					if (withRing)
						mHitsLeft = 0;				// That was the last one
					setBoxer(Boxer::HURT, withRing ? 46 : 15);
					hurtBoxer(damage, withRing);
					break;
				}

				case Boxer::GUARD:
					if (mIsUltimate)
					{
						onGuarded();		// Not now
						break;
					}
					if (mIsPunchHigh == mIsGuardLow && !withRing && !mHasSwayed && mPokes == 0 && (int)random(100) < settings.mSways)
					{
						// Not today. Either side, so nobody can just keep hitting both buttons
						mHasSwayed = true;
						mSwaySide = (random(2) != 0) ? 1 : -1;
						setBoxer(Boxer::SWAY, SWAY_TICKS);
						add(Event::Type::SWAY, 0, mSwaySide);
					}
					else if (mIsPunchHigh == mIsGuardLow)
					{
						// Around his gloves. He won't let that happen all day
						++mPokes;
						mHitsLeft = 0;
						mOpenTicks = 0;
						setBoxer(Boxer::HURT, withRing ? 40 : 15);
						hurtBoxer(withRing ? 9 : 2, withRing);
					}
					else
					{
						setBoxer(Boxer::BLOCKED, 16);
						onGuarded();
						++mWasted;
					}
					break;

				case Boxer::WIND:
				{
					const Strike& strike = mStrikes[mStrike];
					const int left = mBoxerLength - mBoxerTicks;
					if (isLastBall() && left > BALL_BACK_FIRST[std::min(mVolley, NUM_VOLLEYS - 1)])
					{
						// Just punching all the time isn't how that works
						mWasGuarded = true;
						add(Event::Type::EARLY);
						break;
					}
					if (strike.mHit == Hit::BALL && left <= 15)
					{
						if (!strike.mIsRed)
						{
							onGuarded();			// Ouch, that's an iron one
							break;
						}
						mIsBallReturned = true;
						setBoxer(Boxer::SWING, SWING_TICKS);
						add(Event::Type::BALL_BACK, 0, strike.mSide);
						break;
					}
					if (!mIsUltimate && (strike.mHit == Hit::STRAIGHT || strike.mHit == Hit::HOOK) && left <= COUNTER_FIRST && left >= COUNTER_LAST)
					{
						add(Event::Type::COUNTER, 0, mPunchSide);
						winRing();
						open(settings.mOpenTicks, settings.mHits);
						setBoxer(Boxer::HURT, 22);
						hurtBoxer(damage + 3, true);
						break;
					}
					onGuarded();
					break;
				}

				case Boxer::SWAY:
					// Only air, unless it's the glove on the side where he is now
					if (mPunchSide != mSwaySide && !withRing)
					{
						++mWasted;
						break;
					}
					if (mBoxerTicks < SWAY_THERE)
						break;
					add(Event::Type::COUNTER, 1, mSwaySide);
					winRing();
					open(settings.mOpenTicks * 2 / 3, 3);
					setBoxer(Boxer::HURT, 20);
					hurtBoxer(damage + 2, true);
					break;

				case Boxer::LAUGH:
				case Boxer::GARLIC:
					// He isn't even looking
					if (mBoxer == Boxer::GARLIC && !mIsPunchHigh && !withRing)
					{
						onGuarded();
						break;
					}
					add(Event::Type::COUNTER, 1, mPunchSide);
					winRing();
					open(settings.mOpenTicks * 2 / 3, 3);
					setBoxer(Boxer::HURT, 20);
					hurtBoxer(damage + 2, true);
					break;

				default:
					onGuarded();
					break;
			}
		}

		void Match::stepPlayer(const Buttons& buttons)
		{
			++mPlayerTicks;
			if (buttons.mPunchLeft || buttons.mPunchRight || buttons.mRingPunch)
			{
				mWanted = buttons.mRingPunch ? 2 : buttons.mPunchRight ? 1 : -1;
				mWantedTicks = 9;
			}
			else if (mWantedTicks > 0 && --mWantedTicks == 0)
				mWanted = 0;

			const bool newLeft = (buttons.mLeft && !mWasLeft);
			const bool newRight = (buttons.mRight && !mWasRight);
			const bool newDown = (buttons.mDown && !mWasDown);
			mWasLeft = buttons.mLeft;
			mWasRight = buttons.mRight;
			mWasDown = buttons.mDown;

			bool isDone = false;
			switch (mPlayer)
			{
				case Player::READY:
					isDone = true;
					break;
				case Player::LEFT:
				case Player::RIGHT:
				case Player::DUCK:
				{
					const bool isHeld = (mPlayer == Player::LEFT) ? buttons.mLeft : (mPlayer == Player::RIGHT) ? buttons.mRight : buttons.mDown;
					isDone = (mPlayerTicks >= (isHeld ? DODGE_LONGEST : DODGE_TICKS));
					break;
				}
				case Player::BLOCK:
					isDone = !buttons.mBlock;
					break;
				case Player::PUNCH:
				{
					if (mPlayerTicks == PUNCH_LANDS)
						land();
					isDone = (mPlayerTicks >= (mWasGuarded ? (isLastBall() ? 34 : 25) : 14));
					break;
				}
				case Player::RING_PUNCH:
				{
					if (mPlayerTicks == RING_PUNCH_LANDS)
						land();
					isDone = (mPlayerTicks >= (mWasGuarded ? 44 : 32));
					break;
				}
				case Player::HURT:
					isDone = (mPlayerTicks >= 30);
					break;
			}
			if (!isDone || mPhase != Phase::FIGHT)
				return;

			const auto setPlayer = [&](Player player)
			{
				mPlayer = player;
				mPlayerTicks = 0;
				mWasGuarded = false;
			};
			if (newLeft || newRight)
			{
				setPlayer(newLeft ? Player::LEFT : Player::RIGHT);
				add(Event::Type::DODGE, 0, newLeft ? -1 : 1);
			}
			else if (newDown)
			{
				setPlayer(Player::DUCK);
				add(Event::Type::DUCK);
			}
			else if (mWanted == 2 && mRings == 0)
			{
				mWanted = 0;
				add(Event::Type::NO_RING);
			}
			else if (mWanted != 0)
			{
				if (mWanted == 2)
				{
					--mRings;
					mPunchSide = 1;
					mIsPunchHigh = true;
					setPlayer(Player::RING_PUNCH);
					add(Event::Type::RING_PUNCH);
				}
				else
				{
					mPunchSide = mWanted;
					mIsPunchHigh = buttons.mUp;
					setPlayer(Player::PUNCH);
					add(Event::Type::PUNCH, 0, mPunchSide);
				}
				mWanted = 0;
			}
			else if (buttons.mBlock)
			{
				if (mPlayer != Player::BLOCK)
					setPlayer(Player::BLOCK);
			}
			else if (mPlayer != Player::READY)
				setPlayer(Player::READY);
		}

		void Match::stepBoxer()
		{
			const RoundSettings& settings = ROUNDS[mIsShort ? NUM_ROUNDS : mRound];
			const int pause = settings.mPause + (int)((mTicks * 7) % settings.mPauseMore);
			++mBoxerTicks;
			const int left = mBoxerLength - mBoxerTicks;
			switch (mBoxer)
			{
				case Boxer::GUARD:
					// Nobody hits somebody who's still on the way back
					if (left <= 0 && mPlayer != Player::HURT)
						pickMove();
					break;

				case Boxer::WIND:
					if (left == (isLastBall() ? 25 : 20) && mIsUltimate)
						add(Event::Type::TELL);			// Fast, but never out of nowhere
					if (left == COUNTER_FIRST && !mIsUltimate && (getStrike().mHit == Hit::STRAIGHT || getStrike().mHit == Hit::HOOK))
						add(Event::Type::GLINT, 0, getStrike().mSide);
					if (left <= 0)
						strike();
					break;

				case Boxer::SWING:
				{
					if (left > 0)
						break;
					if (mIsUltimate)
					{
						if (mIsBallReturned)
						{
							if (++mVolley >= NUM_VOLLEYS)
							{
								mHurtSide = mPunchSide;
								mIsHurtHigh = true;
								add(Event::Type::KNOCKOUT);
								setPhase(Phase::KNOCKOUT);
								break;
							}
							add(Event::Type::VOLLEY, mVolley);
							startUltimate();
							break;
						}
						// Hiding behind the gloves doesn't count
						if (mPassed < NUM_ULTIMATE)
						{
							if (mWasDodged)
								add(Event::Type::PASSED, ++mPassed);
							else
								add(Event::Type::AGAIN, mPassed);
						}
						else
							mVolley = std::max(mVolley - 1, 0);		// Not all of it again
						mIsGreen = false;
						mNumStrikes = 0;
						setBoxer(Boxer::GUARD, mWasDodged ? 6 : 26);
						break;
					}
					if (mIsBallReturned)
					{
						open(settings.mOpenTicks, settings.mHits);
						setBoxer(Boxer::HURT, 30);
						mIsPunchHigh = true;
						hurtBoxer(9, true);
						break;
					}
					if (mWasHit)
					{
						mIsGreen = false;
						setBoxer(Boxer::LAUGH, 64);
						add(Event::Type::LAUGH);
					}
					else if (mStrike + 1 < mNumStrikes)
					{
						++mStrike;
						startStrike();
					}
					else
					{
						const Hit hit = getStrike().mHit;
						mIsGreen = false;
						// A long way down, and a long way up again
						const int more = (hit == Hit::POUND || hit == Hit::BUMP || hit == Hit::SPIN) ? 1 : 0;
						open(settings.mOpenTicks + more * 16, settings.mHits + more);
					}
					break;
				}

				case Boxer::OPEN:
					if (left <= 0)
						guard(pause);
					break;

				case Boxer::HURT:
					if (left > 0)
						break;
					if (mHitsLeft > 0)
						setBoxer(Boxer::OPEN, std::max(mOpenTicks, 24));
					else if (mPokes == 1)
					{
						mPokes = 2;
						setBoxer(Boxer::GUARD, 26);
					}
					else
						setBoxer(Boxer::STAGGER, 22);
					break;

				case Boxer::STAGGER:
					if (left <= 0)
						guard(pause);
					break;

				case Boxer::SWAY:
					// Back again, and it's his turn soon
					if (left <= 0 && !punish())
						setBoxer(Boxer::GUARD, 20);
					break;

				case Boxer::BLOCKED:
					if (left <= 0 && !punish())
						guard(std::max(pause / 2, 16));
					break;

				case Boxer::LAUGH:
					if (left <= 0)
						guard(pause);
					break;

				case Boxer::GARLIC:
					if (left <= 0)
					{
						mHisHealth = std::min(mHisHealth + 10, mHisMaxHealth);
						mIsGreen = true;
						add(Event::Type::HEALED, 10);
						startMove(Move::BREATH);
					}
					break;
			}
		}

		void Match::step(const Buttons& buttons, std::vector<Event>& outEvents)
		{
			mEvents = &outEvents;
			++mPhaseTicks;
			const bool isPunching = (buttons.mPunchLeft || buttons.mPunchRight || buttons.mRingPunch);
			switch (mPhase)
			{
				case Phase::ENTRANCE:
					if (mPhaseTicks >= (mIsShort ? 100 : INTRO_TICKS) || (isPunching && mCanSkip && mPhaseTicks > 30))
						setPhase(Phase::ROUND);
					break;

				case Phase::ROUND:
					if (mPhaseTicks >= 110)
					{
						add(Event::Type::BELL, mRound);
						setPhase(Phase::FIGHT);
					}
					break;

				case Phase::FIGHT:
					++mTicks;
					stepPlayer(buttons);
					if (mPhase == Phase::FIGHT)
						stepBoxer();
					if (mPhase == Phase::FIGHT && mIsShort && mTicks >= SHORT_MATCH_TICKS)
					{
						add(Event::Type::SAVED);
						setPhase(Phase::BELL);
					}
					break;

				case Phase::HE_IS_DOWN:
				{
					// He's always up again in time, and a bit later each time
					const int last = 7 + mRound;
					if (mPhaseTicks >= 70 && (mPhaseTicks - 70) % COUNT_TICKS == 0 && mCount < last)
					{
						++mCount;
						add(Event::Type::COUNT, mCount);
					}
					if (mPhaseTicks == 70 + last * COUNT_TICKS)
						add(Event::Type::UP);
					// That does it! He stomps his feet until his bar is full again, faster and faster
					const int RAGE_TICKS = 136, RAGE_FULL = 112;
					mRage = std::max(mPhaseTicks - (70 + last * COUNT_TICKS + 50), 0);
					if (mRage == 1)
					{
						mHisMaxHealth = ROUNDS[mRound + 1].mHealth;
						add(Event::Type::RAGE);
					}
					if (mRage > 0)
						mHisHealth = mHisMaxHealth * std::min(mRage, RAGE_FULL) / RAGE_FULL;
					if (mRage >= 18 && mRage <= 122 && ((mRage < 62) ? ((mRage - 18) % 11 == 0) : ((mRage - 62) % 7 == 0)))
						add(Event::Type::STOMP, mRage);
					if (mRage == RAGE_FULL)
						add(Event::Type::FULL);
					if (mRage >= RAGE_TICKS)
					{
						++mRound;
						mHealth = std::min(mHealth + 50, MAX_HEALTH);
						startRound();
					}
					break;
				}

				case Phase::PLAYER_DOWN:
				{
					static const int PRESSES[5] = { 10, 18, 28, 42, 60 };
					if (mPhaseTicks < 60)
						break;
					if (isPunching)
					{
						mEffortParts += (EFFORT + PRESSES[std::min(mTimesDown, 5) - 1] - 1) / PRESSES[std::min(mTimesDown, 5) - 1];
						add(Event::Type::PUSH);
					}
					mEffort = std::min(mEffortParts * 100 / EFFORT, 100);
					if (mEffortParts >= EFFORT)
					{
						mHealth = (mTimesDown == 1) ? 60 : (mTimesDown == 2) ? 45 : 32;
						mPlayer = Player::READY;
						mPlayerTicks = 0;
						add(Event::Type::PLAYER_UP);
						guard(80);
						setPhase(Phase::FIGHT);
						break;
					}
					if ((mPhaseTicks - 60) % COUNT_TICKS == 0)
					{
						++mCount;
						add(Event::Type::COUNT, mCount);
						if (mCount >= 10)
						{
							add(Event::Type::LOST);
							setPhase(Phase::LOST);
							mCount = 10;
						}
					}
					break;
				}

				case Phase::LAST_PUNCH:
				{
					if (mPhaseTicks < LAST_PUNCH_STARTS)
						break;
					const int ticks = mPhaseTicks - LAST_PUNCH_STARTS;
					if (ticks > 30)
						mEffortParts -= (ticks & 1) + 2 + ticks / 600;
					if (isPunching)
					{
						mEffortParts += 44;
						mPunchSide = -mPunchSide;
						add(Event::Type::PUSH);
					}
					mEffort = std::max(std::min(mEffortParts * 100 / EFFORT, 100), 0);
					if (mEffortParts >= EFFORT)
					{
						// That was all he had. Except for everything else
						mIsUltimate = true;
						mPassed = mVolley = 0;
			mWasInSky = false;
						for (int k = 0; k < NUM_ULTIMATE; ++k)
							mOrder[k] = (uint8_t)k;
						for (int k = NUM_ULTIMATE - 1; k > 0; --k)
							std::swap(mOrder[k], mOrder[random((uint32_t)(k + 1))]);
								mHealth = MAX_HEALTH;			// It's a long way to the end
						mPlayer = Player::READY;
						mPlayerTicks = 0;
						add(Event::Type::ULTIMATE);
						setPhase(Phase::ULTIMATE);
					}
					else if (mEffortParts <= 0)
					{
						mHisHealth = mHisMaxHealth * 3 / 10;
						setPhase(Phase::FIGHT);
						guard(100);
						mPlayer = Player::READY;
						hurtPlayer(30);
					}
					break;
				}

				case Phase::ULTIMATE:
					if (mPhaseTicks >= 190)
					{
						setPhase(Phase::FIGHT);
						guard(20);
					}
					break;

				case Phase::KNOCKOUT:
					if (mPhaseTicks >= KNOCKOUT_TICKS)
					{
						add(Event::Type::WON);
						setPhase(Phase::WON);
					}
					break;

				default:
					break;
			}
			mEvents = nullptr;
		}


		void Bot::start(uint32_t seed, int skill)
		{
			*this = Bot();
			mRandom = (seed * 2246822519u) | 1;
			mSkill = std::max(0, std::min(skill, 100));
		}

		uint32_t Bot::random(uint32_t range)
		{
			const uint32_t value = getNextRandom(mRandom);
			return (range == 0) ? 0 : (value % range);
		}

		Buttons Bot::think(const Match& match)
		{
			Buttons buttons;
			mCooldown = std::max(mCooldown - 1, 0);
			const auto punch = [&](bool isHigh, int wait)
			{
				if (mCooldown > 0)
					return;
				buttons.mUp = isHigh;
				if (random(2) != 0)
					buttons.mPunchLeft = true;
				else
					buttons.mPunchRight = true;
				mCooldown = wait;
			};
			if (match.getPhase() == Phase::PLAYER_DOWN || match.getPhase() == Phase::LAST_PUNCH)
			{
				punch(false, 6 + (100 - mSkill) / 12 + (int)random(3));
				return buttons;
			}
			if (match.getPhase() != Phase::FIGHT)
				return buttons;

			const int left = match.getBoxerLength() - match.getBoxerTicks();
			switch (match.getBoxer())
			{
				case Boxer::WIND:
				{
					const Strike& strike = match.getStrike();
					if (match.getBoxerTicks() <= 1 || match.getBoxerTicks() < mLastTicks || mPlanned != match.getStrikeIndex())
					{
						// How well that works out, this time
						mPlanned = match.getStrikeIndex();
						const int error = (100 - mSkill) / 6;
						mPlan = 9 + (int)random((uint32_t)(error * 2 + 1)) - error;
						mGetsIt = ((int)random(100) < 45 + mSkill * 55 / 100);
					}
					mLastTicks = match.getBoxerTicks();
					if (strike.mHit == Hit::BALL && strike.mIsRed && mGetsIt)
					{
						if (left <= 11 && left > 7)
							punch(false, 20);
						break;
					}
					if (left > mPlan || left < mPlan - 14)
						break;
					bool ducks = (strike.mHit == Hit::HOOK || strike.mHit == Hit::SPIN || (strike.mHit == Hit::PHANTOM && strike.mSide == 0));
					bool goesLeft = (strike.mHit == Hit::BREATH || strike.mHit == Hit::CHARGE || strike.mHit == Hit::PHANTOM) ? (strike.mSide > 0) : ((match.getTicks() / 64) & 1) != 0;
					if (!mGetsIt)
					{
						ducks = !ducks;
						goesLeft = !goesLeft;
					}
					buttons.mDown = ducks;
					buttons.mLeft = !ducks && goesLeft;
					buttons.mRight = !ducks && !goesLeft;
					break;
				}
				case Boxer::OPEN:
				case Boxer::HURT:
					if (match.getHitsLeft() <= 0)
						break;
					if (match.getRings() > 0 && match.getHitsLeft() == 1 && mCooldown == 0)
					{
						buttons.mRingPunch = true;
						mCooldown = 40;
					}
					else
						punch((match.getTicks() / 40) & 1, 14 + (100 - mSkill) / 8);
					break;
				case Boxer::SWAY:
					if (match.getBoxerTicks() > 14 + (100 - mSkill) / 5 && match.getPlayer() == Player::READY && mCooldown == 0)
					{
						const bool isRight = ((int)random(100) < 40 + mSkill * 60 / 100) ? (match.getSwaySide() > 0) : (match.getSwaySide() < 0);
						buttons.mPunchLeft = !isRight;
						buttons.mPunchRight = isRight;
						mCooldown = 40;
					}
					break;
				case Boxer::GARLIC:
				case Boxer::LAUGH:
					if (match.getBoxerTicks() > 20 + (100 - mSkill) / 3 && match.getPlayer() == Player::READY)
						punch(true, 30);
					break;
				case Boxer::GUARD:
					if (left > 24 && match.getBoxerTicks() > 24 && (int)random(900) < mSkill)
						punch(match.isGuardLow(), 40);
					break;
				default:
					break;
			}
			return buttons;
		}


		std::string Record::toText() const
		{
			char buffer[128];
			snprintf(buffer, sizeof(buffer), "%s\nbest=%d %d %d %d %u\nintros=%d\n", FIRST_LINE, mWins, mLosses, mBestTicks, mFewestHits, (unsigned int)mPaidOn, mIntros);
			return buffer;
		}

		bool Record::fromText(const std::string& text)
		{
			if (text.compare(0, std::string(FIRST_LINE).length(), FIRST_LINE) != 0)
				return false;
			const size_t start = text.find("best=");
			if (start == std::string::npos)
				return false;
			Record record;
			unsigned int paidOn = 0;
			if (sscanf(text.c_str() + start, "best=%d %d %d %d %u", &record.mWins, &record.mLosses, &record.mBestTicks, &record.mFewestHits, &paidOn) != 5)
				return false;
			mWins = std::max(record.mWins, 0);
			mLosses = std::max(record.mLosses, 0);
			mBestTicks = std::max(record.mBestTicks, 0);
			mFewestHits = std::max(record.mFewestHits, -1);
			mPaidOn = (uint32_t)paidOn;
			const size_t intros = text.find("intros=");
			if (intros == std::string::npos || sscanf(text.c_str() + intros, "intros=%d", &record.mIntros) != 1)
				record.mIntros = 0;
			mIntros = std::max(record.mIntros, 0);
			return true;
		}

		namespace
		{
			uint32_t getToday()
			{
				const profile::LocalTime local = profile::getLocalTime();
				return (uint32_t)(local.mYear * 10000 + local.mMonth * 100 + local.mDay);
			}

			Record gRecord;
			bool gIsLoaded = false;

			void load()
			{
				if (gIsLoaded)
					return;
				gIsLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr == file)
					return;
				std::string text;
				char buffer[1024];
				size_t size = 0;
				while (text.size() < 0x4000 && (size = fread(buffer, 1, sizeof(buffer), file)) > 0)
					text.append(buffer, size);
				fclose(file);
				gRecord.fromText(text);
			}

			void save()
			{
				const std::string text = gRecord.toText();
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Boxing: could not save " << FILE_PATH);
				});
			}
		}

		const Record& getRecord()
		{
			load();
			return gRecord;
		}

		void onIntroSeen()
		{
			load();
			++gRecord.mIntros;
			save();
		}

		bool onOver(const Match& match, bool& outIsBest)
		{
			load();
			outIsBest = false;
			if (match.getPhase() != Phase::WON)
			{
				++gRecord.mLosses;
				save();
				return false;
			}
			outIsBest = (match.getFirstRound() == 0 && (gRecord.mBestTicks == 0 || match.getTicks() < gRecord.mBestTicks));
			++gRecord.mWins;
			if (outIsBest)
				gRecord.mBestTicks = match.getTicks();
			if (match.getFirstRound() == 0 && (gRecord.mFewestHits < 0 || match.getHitsTaken() < gRecord.mFewestHits))
				gRecord.mFewestHits = match.getHitsTaken();
			const uint32_t today = getToday();
			const bool isPaid = (gRecord.mPaidOn != today);
			if (isPaid)
			{
				gRecord.mPaidOn = today;
				journal::addVouchers(1);
			}
			save();
			return isPaid;
		}
	}
}

#endif
