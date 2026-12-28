/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of the Ring Rush, three golden acts against the clock (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSRingRush.h"

#include <algorithm>


namespace n3ds
{
	namespace ringrush
	{
		namespace
		{
			// Only up to a star post well before the first boss, and where that can be reached by everybody
			const Act ACTS[] =
			{
				{ 0x00, 0, 0x2700, 65 },		// Angel Island
				{ 0x00, 1, 0x2000, 95 },
				{ 0x01, 0, 0x2400, 85 },		// Hydrocity
				{ 0x02, 0, 0x1e00, 80 },		// Marble Garden
				{ 0x02, 1, 0x1680, 65 },
				{ 0x03, 0, 0x1a00, 70 },		// Carnival Night
				{ 0x04, 0, 0x1300, 65 },		// Flying Battery
				{ 0x05, 0, 0x3b00, 85 },		// IceCap: most of that is the snowboard
				{ 0x06, 0, 0x1c00, 80 },		// Launch Base
				{ 0x06, 1, 0x1700, 65 },
				{ 0x07, 0, 0x1d00, 90 },		// Mushroom Hill
				{ 0x07, 1, 0x1700, 75 },
				{ 0x08, 0, 0x1700, 80 },		// Sandopolis
				{ 0x09, 0, 0x1900, 80 },		// Lava Reef
				{ 0x0b, 0, 0x1400, 70 }			// Death Egg
			};
			const int NUM_ACTS = (int)(sizeof(ACTS) / sizeof(ACTS[0]));

			const int MAX_RINGS = 9999;

			uint32_t mix(uint32_t value)
			{
				value ^= value >> 16;
				value *= 0x7feb352dul;
				value ^= value >> 15;
				value *= 0x846ca68bul;
				value ^= value >> 16;
				return value;
			}
		}

		int getNumActs()  { return NUM_ACTS; }

		const Act& getAct(int index)
		{
			static const Act VAULT_ACT = { 0x0b, 0, 0, VAULT_SECONDS };		// It takes the place of Death Egg 1
			return (index == VAULT) ? VAULT_ACT : ACTS[std::max(0, std::min(index, NUM_ACTS - 1))];
		}

		Plan makePlan(uint32_t random)
		{
			Plan plan;
			plan.mSeed = mix(random ^ 0x52555348ul) | 1;
			uint32_t state = plan.mSeed;
			for (int k = 0; k < NUM_ROUNDS; ++k)
			{
				bool good = false;
				while (!good)
				{
					state = mix(state + 0x9e3779b9ul);
					plan.mActs[k] = (int)(state % (uint32_t)NUM_ACTS);
					good = true;
					for (int before = 0; before < k; ++before)
						good = good && ACTS[plan.mActs[before]].mZone != ACTS[plan.mActs[k]].mZone;
				}
			}

			// About every other rush leads into a vault, mostly at the end. And once in a while there's nothing but vaults
			const uint32_t luck = (mix(plan.mSeed ^ 0x5641554cul) >> 8) % 100;
			if (luck < 6)
			{
				for (int k = 0; k < NUM_ROUNDS; ++k)
					plan.mActs[k] = VAULT;
			}
			else if (luck < 56)
			{
				plan.mActs[(luck < 46) ? (NUM_ROUNDS - 1) : ((luck < 51) ? 0 : 1)] = VAULT;
			}
			return plan;
		}

		uint32_t getHash(uint32_t seed, int cellX, int cellY)
		{
			return mix(mix(seed + (uint32_t)cellX * 0x9e3779b1ul) + (uint32_t)cellY * 0x85ebca77ul);
		}

		Pattern getPattern(uint32_t seed, int cellX, int cellY)
		{
			// One flashing ring in each stretch of eight cells (that's three screens)
			const int stretch = cellX / 8;
			const uint32_t special = getHash(seed ^ 0x46524e5aul, stretch, 0);
			if (cellX % 8 == (int)(special % 8))
				return (cellX >= 3) ? Pattern::FRENZY : Pattern::LINE;

			// "JUMP" isn't drawn, that's up to the ground
			const uint32_t draw = (getHash(seed, cellX, cellY) >> 8) % 100;
			return (draw < 4) ? Pattern::NOTHING : (draw < 22) ? Pattern::LINE : (draw < 38) ? Pattern::TWO_LINES : (draw < 58) ? Pattern::WAVE :
				   (draw < 67) ? Pattern::BLOCK : (draw < 75) ? Pattern::DIAMOND : (draw < 85) ? Pattern::CIRCLE : (draw < 93) ? Pattern::ARROWS : Pattern::BIG_RING;
		}

		Pattern getWithoutShape(Pattern pattern)
		{
			switch (pattern)
			{
				case Pattern::BLOCK:	return Pattern::TWO_LINES;
				case Pattern::ARROWS:	return Pattern::TWO_LINES;
				case Pattern::DIAMOND:	return Pattern::WAVE;
				case Pattern::CIRCLE:	return Pattern::WAVE;
				case Pattern::JUMP:		return Pattern::NOTHING;
				default:				return pattern;
			}
		}

		Pattern getSuitable(Pattern pattern, const int* ground)
		{
			if (ground[2] < 0)
				return (ground[0] >= 0 && ground[4] >= 0 && std::abs(ground[0] - ground[4]) <= 40) ? Pattern::JUMP : Pattern::NOTHING;
			for (int k = 0; k < NUM_COLUMNS; ++k)
			{
				if (ground[k] < 0 || std::abs(ground[k] - ground[2]) > 8)
					return getWithoutShape(pattern);
			}
			return pattern;
		}

		int getColumnX(int column)  { return (column - 2) * 26; }		// So it goes on evenly in the next cell

		int getSpots(Pattern pattern, Spot* outSpots)
		{
			int count = 0;
			const auto add = [outSpots, &count](int column, int x, int up)
			{
				outSpots[count].mColumn = (int8_t)column;
				outSpots[count].mX = (int8_t)x;
				outSpots[count].mUp = (int8_t)up;
				++count;
			};
			switch (pattern)
			{
				// These follow the ground, and running along is enough to take them
				case Pattern::LINE:
				case Pattern::TWO_LINES:
					for (int k = 0; k < NUM_COLUMNS; ++k)
						add(k, getColumnX(k), 16);
					for (int k = 0; k < NUM_COLUMNS && pattern == Pattern::TWO_LINES; ++k)
						add(k, getColumnX(k), 36);
					break;

				case Pattern::WAVE:
				{
					static const int8_t UP[NUM_COLUMNS] = { 16, 29, 38, 29, 16 };
					for (int k = 0; k < NUM_COLUMNS; ++k)
						add(k, getColumnX(k), UP[k]);
					break;
				}

				case Pattern::JUMP:
				{
					// From one side of a gap to the other, like a short jump
					static const int8_t UP[7] = { 18, 38, 52, 57, 52, 38, 18 };
					for (int k = 0; k < 7; ++k)
						add(-1, (k - 3) * 18, UP[k]);
					break;
				}

				case Pattern::BLOCK:
					for (int k = 0; k < 12; ++k)
						add(-1, (k % 4) * 20 - 30, 16 + (k / 4) * 20);
					break;

				case Pattern::DIAMOND:
				{
					static const int8_t PLACES[9][2] = { { 0, 76 }, { -18, 60 }, { 18, 60 }, { -36, 44 }, { 0, 44 }, { 36, 44 }, { -18, 28 }, { 18, 28 }, { 0, 12 } };
					for (int k = 0; k < 9; ++k)
						add(-1, PLACES[k][0], PLACES[k][1]);
					break;
				}

				case Pattern::CIRCLE:
				{
					static const int8_t PLACES[10][2] = { { 0, 74 }, { 18, 68 }, { 29, 53 }, { 29, 34 }, { 18, 19 }, { 0, 13 }, { -18, 19 }, { -29, 34 }, { -29, 53 }, { -18, 68 } };
					for (int k = 0; k < 10; ++k)
						add(-1, PLACES[k][0], PLACES[k][1]);
					break;
				}

				case Pattern::ARROWS:
					// Two of them, and they point to the goal
					for (int k = 0; k < 10; ++k)
						add(-1, (k / 5) * 40 + 8 - 13 * std::abs(k % 5 - 2), 40 + (k % 5 - 2) * 13);
					break;

				case Pattern::BIG_RING:
					add(-1, 0, 52);
					for (int k = 0; k < NUM_COLUMNS; k += 2)
						add(k, getColumnX(k), 16);
					break;

				case Pattern::FRENZY:
					add(-1, 0, 32);
					break;

				default:
					break;
			}
			return count;
		}

		const char* getName(Frenzy frenzy)
		{
			static const char* const NAMES[(int)Frenzy::_NUM] = { "", "RING RAIN", "RING MAGNET", "DOUBLE RINGS", "GOLDEN SHOES" };
			return NAMES[((int)frenzy < (int)Frenzy::_NUM) ? (int)frenzy : 0];
		}

		namespace
		{
			// In the order they have on the wheel, and how many of 100 times it stops there
			const int PRIZES[NUM_PRIZES] = { 20, 100, 10, 50, PRIZE_TIME, 30, 200, 10 };
			const int CHANCES[NUM_PRIZES] = { 21, 8, 11, 14, 11, 20, 4, 11 };
		}

		int getPrize(int slot, int round)
		{
			const int prize = PRIZES[std::max(0, std::min(slot, NUM_PRIZES - 1))];
			return (prize == PRIZE_TIME || round < NUM_ROUNDS - 1) ? prize : (prize * 2);
		}

		int pickPrize(uint32_t random)
		{
			int left = (int)(random % 100);
			for (int k = 0; k < NUM_PRIZES; ++k)
			{
				left -= CHANCES[k];
				if (left < 0)
					return k;
			}
			return 0;
		}

		bool isJackpot(int slot)  { return slot >= 0 && slot < NUM_PRIZES && PRIZES[slot] == 200; }

		void Rush::start(const Plan& plan)
		{
			*this = Rush();
			mPlan = plan;
		}

		void Rush::beginAct(int seconds)
		{
			if (mBegun)
			{
				if (mState != State::GOAL || mRound >= NUM_ROUNDS - 1)
					return;
				++mRound;
			}
			mBegun = true;
			mState = State::PLAYING;
			mFrames = std::min((seconds > 0) ? seconds : (int)getCurrentAct().mSeconds, MAX_SECONDS) * 60;
			mFrenzy = Frenzy::NONE;
			mFrenzyFrames = 0;
		}

		bool Rush::tick()
		{
			if (mState != State::PLAYING)
				return false;
			if (mFrenzyFrames > 0 && --mFrenzyFrames == 0)
				mFrenzy = Frenzy::NONE;
			if (--mFrames > 0)
				return false;
			mFrames = 0;
			mState = State::TIME_UP;
			mFrenzy = Frenzy::NONE;
			mFrenzyFrames = 0;
			return true;
		}

		int Rush::addRings(int count)
		{
			if (mState != State::PLAYING || count <= 0)
				return 0;
			const int before = mRings;
			mRings = std::min(mRings + ((mFrenzy == Frenzy::DOUBLE) ? count * 2 : count), MAX_RINGS);
			return mRings - before;
		}

		int Rush::hit()
		{
			const int lost = (mState == State::PLAYING) ? std::min(mRings, SPILLED_RINGS) : 0;
			mRings -= lost;
			return lost;
		}

		int Rush::loseLife()
		{
			const int lost = (mState == State::PLAYING) ? mRings / 2 : 0;
			mRings -= lost;
			mFrenzy = Frenzy::NONE;
			mFrenzyFrames = 0;
			return lost;
		}

		void Rush::onStarPost()
		{
			if (mState == State::PLAYING)
				mFrames = std::min(mFrames + POST_SECONDS * 60, MAX_SECONDS * 60);
		}

		void Rush::onGoal()
		{
			if (mState != State::PLAYING)
				return;
			// What's left on the clock turns into rings
			mTimeBonus = getSeconds();
			mRings = std::min(mRings + mTimeBonus, MAX_RINGS);
			mState = (mRound >= NUM_ROUNDS - 1) ? State::FINISHED : State::GOAL;
			mFrenzy = Frenzy::NONE;
			mFrenzyFrames = 0;
		}

		int Rush::onPrize(int slot, bool perfect)
		{
			if ((mState != State::GOAL && mState != State::FINISHED) || !mBegun || mPrizeRings[mRound] != 0)
				return 0;
			const int prize = getPrize(slot, mRound);
			const int rings = std::max((prize == PRIZE_TIME) ? mTimeBonus : prize, 1) * (perfect ? 2 : 1);
			mPrizeRings[mRound] = rings;
			mRings = std::min(mRings + rings, MAX_RINGS);
			return rings;
		}

		Frenzy Rush::startFrenzy(uint32_t random)
		{
			if (mState != State::PLAYING)
				return Frenzy::NONE;
			const int count = (int)Frenzy::_NUM - 1;
			int next = 1 + (int)(random % (uint32_t)count);
			if (next == (int)mLastFrenzy)
				next = 1 + next % count;
			mFrenzy = (Frenzy)next;
			mLastFrenzy = mFrenzy;
			mFrenzyFrames = FRENZY_FRAMES;
			return mFrenzy;
		}
	}
}

#endif
