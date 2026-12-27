/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnik's capsule machine - a voucher goes in, a capsule with a little figure comes out.
*	Only what's in them and what's kept; the machine itself is in "sonic3air/menu/N3DSCapsuleShow"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSBadniks.h"

#include <stdint.h>
#include <string>
#include <vector>


namespace n3ds
{
	namespace capsules
	{
		using badniks::Rarity;

		// All the badniks in the order of the radar's album, and then the cast
		enum Cast { SONIC = badniks::NUM_BADNIKS, TAILS, KNUCKLES, FLICKY, RING_MONITOR, S_MONITOR, ROBOTNIK, GOLDEN_RING, _END };
		static const int NUM_FIGURES = _END;
		static const int FIGURES_PER_SHELF = 12;
		static const int NUM_SHELVES = (NUM_FIGURES + FIGURES_PER_SHELF - 1) / FIGURES_PER_SHELF;

		struct Info
		{
			const char* mName;
			Rarity mRarity;
			const char* mNote;
		};
		Info getInfo(int figure);

		static const int SURE_AFTER = 3;				// So many doubles in a row, and the next one is new for sure
		static const int BOX_EVERY = 8;					// New figures, for a bonus box
		static const uint32_t ALL_RINGS = 5000;			// For the last one that was missing
		static const uint32_t ALL_XP = 1000;
		static const uint32_t ALL_GOLD_RINGS = 20000;	// And for all of them in gold
		uint32_t getDoubleRings(Rarity rarity);			// What he pays back for one that's on the shelf already

		struct Capsule
		{
			int mFigure = 0;
			bool mIsGold = false;
			bool mIsNew = false;
			bool mIsNewGold = false;
			bool mHasBox = false;			// A bonus box
			bool mAllDone = false;			// It was the last one missing
			bool mAllGold = false;
			uint32_t mRings = 0;			// In total
		};

		class Collection
		{
		public:
			inline int getCount(int figure) const	{ return mCounts[figure]; }
			inline bool hasGold(int figure) const	{ return ((mGold >> figure) & 1) != 0; }
			int getNumKinds() const;
			int getNumGold() const;
			inline uint32_t getOpened() const		{ return mOpened; }

			Capsule open(uint32_t random);

			std::string toText() const;
			void fromText(const std::string& text);

		private:
			uint16_t mCounts[NUM_FIGURES] = { 0 };
			uint64_t mGold = 0;
			uint32_t mOpened = 0;
			int mDoubles = 0;				// In a row
		};

		// The one of this player; main thread only
		const Collection& get();
		bool buy(int count, std::vector<Capsule>& outCapsules);		// A voucher each; false without enough of them. Pays what's in them and saves right away
	}
}

#endif
