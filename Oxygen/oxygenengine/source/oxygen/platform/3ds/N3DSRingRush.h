/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the rules of the Ring Rush, three golden acts against the clock
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>


namespace n3ds
{
	namespace ringrush
	{
		static const uint32_t UNLOCK_RINGS = 5000;		// In the Ring Bank, all in all
		static const int NUM_ROUNDS = 3;				// Acts in a row
		static const int POST_SECONDS = 15;				// For each new star post on the way
		static const int MAX_SECONDS = 99;
		static const int HURRY_SECONDS = 10;
		static const int SPILLED_RINGS = 32;			// Lost with a hit (and there to be picked up again), that's how many the game throws around
		static const int GIANT_RING_RINGS = 50;
		static const int BIG_RING_RINGS = 10;
		static const int BADNIK_RINGS = 10;

		struct Act
		{
			uint8_t mZone = 0;
			uint8_t mAct = 0;
			uint16_t mGoalX = 0;		// The first star post from here on is the goal
			uint8_t mSeconds = 0;
		};
		int getNumActs();					// Without the vaults
		static const int VAULT = 100;		// In a plan instead of an act: a Golden Vault (see N3DSGoldVault.h), made anew each time
		static const int VAULT_SECONDS = 80;	// If nobody says otherwise
		const Act& getAct(int index);

		struct Plan
		{
			int mActs[NUM_ROUNDS] = { 0, 1, 2 };		// Three different zones, and sometimes vaults
			uint32_t mSeed = 1;							// Where the rings are
		};
		Plan makePlan(uint32_t random);

		// The level is split into cells, each with one of these (or nothing) wherever there's ground for it
		enum class Pattern : uint8_t { NOTHING = 0, LINE, TWO_LINES, WAVE, JUMP, BLOCK, DIAMOND, CIRCLE, ARROWS, BIG_RING, FRENZY, _NUM };
		static const int CELL_SIZE = 128;
		static const int MAX_SPOTS = 12;
		struct Spot
		{
			int8_t mColumn = -1;		// 0 to 4: over the ground there. -1: all from the ground in the middle
			int8_t mX = 0;				// From the middle of the cell
			int8_t mUp = 0;				// From the ground to the ring's middle
		};
		uint32_t getHash(uint32_t seed, int cellX, int cellY);
		Pattern getPattern(uint32_t seed, int cellX, int cellY);
		int getSpots(Pattern pattern, Spot* outSpots);			// Returns how many of the MAX_SPOTS it has
		static const int NUM_COLUMNS = 5;
		int getColumnX(int column);								// From the middle of the cell

		// What suits the ground there: "ground" is its height in each column, or -1 where there isn't any. Shapes need it to be flat, and
		// the way of a jump is only for gaps
		Pattern getSuitable(Pattern pattern, const int* ground);
		Pattern getWithoutShape(Pattern pattern);				// If there's no room for all of a shape's rings

		// For some seconds after taking one of the flashing rings
		enum class Frenzy : uint8_t { NONE = 0, RAIN, MAGNET, DOUBLE, GOLD_SHOES, _NUM };
		static const int FRENZY_FRAMES = 10 * 60;
		const char* getName(Frenzy frenzy);

		// The wheel at the end of each act
		static const int NUM_PRIZES = 8;
		static const int PRIZE_TIME = -1;				// The rings for the seconds left, once more
		int getPrize(int slot, int round);				// In rings. The last act's are twice as much
		int pickPrize(uint32_t random);					// Returns the slot; the large ones are rare
		bool isJackpot(int slot);

		class Rush
		{
		public:
			enum class State : uint8_t { PLAYING, TIME_UP, GOAL, FINISHED };

		public:
			void start(const Plan& plan);
			void beginAct(int seconds = 0);				// The next one, after GOAL or at the start. 0 for the act's own time
			inline bool isVault(int round) const  { return mPlan.mActs[round] == VAULT; }
			inline const Plan& getPlan() const  { return mPlan; }
			inline const Act& getCurrentAct() const  { return getAct(mPlan.mActs[mRound]); }
			inline int getRound() const			{ return mRound; }
			inline State getState() const		{ return mState; }
			inline int getRings() const			{ return mRings; }
			inline int getFrames() const		{ return mFrames; }				// Left on the clock
			inline int getSeconds() const		{ return (mFrames + 59) / 60; }
			inline int getTimeBonus() const		{ return mTimeBonus; }			// Of the act beaten last
			inline Frenzy getFrenzy() const		{ return mFrenzy; }
			inline int getFrenzyFrames() const	{ return mFrenzyFrames; }
			inline bool isHurry() const			{ return mState == State::PLAYING && mFrames <= HURRY_SECONDS * 60; }

			bool tick();								// A frame of the game; true once the time is up
			int addRings(int count);					// Returns how many it really were
			int hit();									// Returns how many are gone
			int loseLife();								// The same
			void onStarPost();
			void onGoal();
			int onPrize(int slot, bool perfect);		// After it, once in each act. Returns how many rings; twice as many for a perfect jump
			inline int getPrizeRings(int round) const	{ return mPrizeRings[round]; }
			Frenzy startFrenzy(uint32_t random);		// Never the same one twice in a row

		private:
			Plan mPlan;
			State mState = State::FINISHED;
			int mRound = 0;
			bool mBegun = false;
			int mRings = 0;
			int mFrames = 0;
			int mTimeBonus = 0;
			int mPrizeRings[NUM_ROUNDS] = {};
			Frenzy mFrenzy = Frenzy::NONE;
			Frenzy mLastFrenzy = Frenzy::NONE;
			int mFrenzyFrames = 0;
		};
	}
}

#endif
