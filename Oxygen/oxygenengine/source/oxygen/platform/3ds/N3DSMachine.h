/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the Act Machine pays for its acts, and what it remembers of them - ranks, medals and records
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <string>


namespace n3ds
{
	namespace machine
	{
		enum class Journey : uint8_t { SINGLE = 0, ZONE, GAUNTLET, DUEL };		// One act; two acts with a boss; as many as possible; Mecha Sonic
		enum class Rank : uint8_t { C = 0, B, A, S };
		inline char getLetter(Rank rank)  { return "CBAS"[(int)rank & 3]; }

		static const int NUM_THEMES = 12;
		static const int ZONE_ACTS = 2;
		static const int GAUNTLET_LIVES = 3;
		static const int ACTS_PER_BOX = 10;				// Each tenth act brings a Bonus Box

		struct Result
		{
			int mSeconds = 0;
			int mWidth = 0;			// How long the act is, in pixels
			int mRings = 0;			// Found in it
			int mHits = 0;
			int mLives = 0;			// Lost
			bool mHasBoss = false;
			bool mIsDuel = false;	// Then the seconds are those of the fight
		};
		static const int GOOD_DUEL_SECONDS = 150;
		int getGoodSeconds(const Result& result);
		int getPoints(const Result& result);		// Up to 100
		Rank getRank(const Result& result);

		struct Reward
		{
			uint32_t mRings = 0;		// For the Ring Bank
			uint32_t mXp = 0;
			uint32_t mVouchers = 0;
			uint32_t mBoxes = 0;
			bool mIsNewMedal = false;
			bool mIsRecord = false;
			bool mIsFirstToday = false;
			void add(const Reward& other);
		};

		class Records
		{
		public:
			uint32_t mActs = 0;
			uint32_t mZones = 0;
			uint32_t mBosses = 0;
			uint32_t mGauntlets = 0;
			uint32_t mGauntletBest = 0;			// Acts in a row
			uint32_t mFirstDate = 0;			// The last day an act brought twice as much
			uint32_t mVoucherDate = 0;			// The same for a zone's voucher...
			uint32_t mGauntletDate = 0;			// ... and the gauntlet's
			uint32_t mDuels = 0;				// Won against Mecha Sonic
			uint32_t mDuelBest = 0;				// Seconds
			uint32_t mDuelDate = 0;
			uint8_t mMedals[NUM_THEMES] = { 0 };	// 0: none yet, then the best rank + 1

			Reward onAct(const Result& result, uint32_t date);
			Reward onZone(int theme, Rank rank, uint32_t date);		// After both acts, the rank is that of both
			Reward onGauntlet(int acts, uint32_t date);				// Over, after so many acts
			Reward onDuel(int seconds, Rank rank, uint32_t date);
			int getActsToBox() const	{ return ACTS_PER_BOX - (int)(mActs % ACTS_PER_BOX); }
			int getNumMedals() const;

			std::string toText() const;
			void fromText(const std::string& text);
		};
		Rank getTogether(Rank first, Rank second);

		// The player's own ones, paid right away
		const Records& get();
		Reward payAct(const Result& result);
		Reward payZone(int theme, Rank rank);
		Reward payGauntlet(int acts);
		Reward payDuel(int seconds, Rank rank);
	}
}

#endif
