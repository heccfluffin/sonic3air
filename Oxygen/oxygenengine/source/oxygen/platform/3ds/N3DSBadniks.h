/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the badnik collection of the Sonic Gear's Badnik Radar. There's a signal of a wild one each day (more with a
*	better radar, or with a friend nearby), and it mostly comes from the zone the player is in.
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
	namespace badniks
	{
		enum class Rarity : uint8_t { COMMON, UNCOMMON, RARE, LEGEND };

		struct Info
		{
			const char* mName;
			uint8_t mZone;			// As the game counts them, from 0 for Angel Island to 11 for Death Egg
			Rarity mRarity;
			const char* mNote;		// One line about it
		};
		static const int NUM_BADNIKS = 40;		// The last one only shows up when all others are there
		static const int LEGEND = NUM_BADNIKS - 1;
		static const int NUM_ZONES = 12;
		const Info& getInfo(int index);
		int getZone(uint8_t zone);				// Of those above, or -1 for a place without any

		struct Signal
		{
			int mIndex = 0;
			bool mGold = false;
		};

		class Collection
		{
		public:
			struct Catch
			{
				bool mIsNew = false;
				bool mIsNewGold = false;
				bool mZoneDone = false;			// It was the last one of its zone
				bool mAllDone = false;			// It was the last one of them all, but for the legend
			};

		public:
			inline int getCount(int index) const	{ return mCounts[index]; }
			inline bool hasGold(int index) const	{ return (mGold >> index) & 1; }
			int getNumKinds() const;
			int getNumGold() const;
			int getNumInZone(int zone, int& outTotal) const;

			int getSignalsLeft(uint32_t date, bool secondDish) const;
			Signal getSignal(uint64_t seed, uint32_t date, int zone, bool lure, bool goldDetector) const;		// The next one; the same until it's caught
			inline bool wasFriendNearby(uint32_t date) const  { return mFriendDate == date; }
			bool onFriendNearby(uint32_t date);		// True if that brought a signal: once a day
			Catch add(const Signal& signal, uint32_t date);

			std::string toText() const;
			void fromText(const std::string& text);

		private:
			uint16_t mCounts[NUM_BADNIKS] = { 0 };
			uint64_t mGold = 0;
			uint32_t mDate = 0;			// YYYYMMDD of the last catch...
			int mCaughtToday = 0;		// ... and how many that day
			uint32_t mFriendDate = 0;
		};

		// The one of this player, with the upgrades from the Ring Bank; main thread only
		const Collection& get();
		int getSignalsLeft();
		Signal getSignal(int zone);
		Collection::Catch add(const Signal& signal);		// Saves right away
		bool onFriendNearby();
		bool wasFriendNearby();		// Already today
	}
}

#endif
