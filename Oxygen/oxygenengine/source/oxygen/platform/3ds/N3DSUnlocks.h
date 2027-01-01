/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: tells what's new to have or to buy, each thing once
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <string>


namespace n3ds
{
	namespace unlocks
	{
		// How things are right now
		struct State
		{
			uint64_t mBalance = 0;			// Rings to spend
			uint32_t mVaults = 0x01;		// A bit for each one the player has
			uint32_t mUpgrades = 0;			// Same
			uint32_t mPrizes = 0;			// Taken from the Ring Bank
			int mMedalLevel = 1;
			int mBadniks = 0;				// Kinds that were caught
			uint32_t mEmeralds = 0;			// Won in Chaos Challenges, for a save
			bool mKnowsWawario = false;		// Met him in Eggspionage, or beat him, and that opens a prank
		};

		struct News
		{
			enum class Kind : uint8_t { VAULT, UPGRADE, CHALLENGE, PET, EMERALDS, THEME, PRANK };
			Kind mKind = Kind::VAULT;
			int mValue = 0;		// Which one of them; for a challenge, its slot
		};

		class Log
		{
		public:
			// One thing each time, false if there's nothing. What's already there the very first time isn't news
			bool take(const State& state, News& outNews);

			// Someone found the spark that hides in the vaults and caves. True for the first time that day; there's a gift then
			bool onSparkFound(uint32_t date);
			inline uint32_t getSparks() const	{ return mSparks; }		// How often

			// Wawario took over a boss, and lost. Takes zone and act, as on the title card; true if that's the first time in this zone
			bool onWawarioBeaten(uint16_t zoneAct);
			inline uint32_t getWawarioWins() const	{ return mWins; }	// A bit for each zone
			bool hasPrank(int prank) const;			// Most of his pranks have to be won from him

			std::string toText() const;
			void fromText(const std::string& text);

		private:
			bool mHasStarted = false;
			uint32_t mVaults = 0;			// Those it told about, or that didn't need it
			uint32_t mUpgrades = 0;
			uint32_t mPrizes = 0;
			int mMedalLevel = 0;
			bool mHasPet = false;
			bool mHasEmeralds = false;		// Until they are gone again
			bool mKnowsWawario = false;
			uint32_t mSparks = 0;
			uint32_t mSparkDate = 0;
			uint32_t mWins = 0;				// Against Wawario, in the last fight of a zone
			uint32_t mWinsTold = 0;
		};

		bool take(News& outNews);			// For this player; main thread only
		bool onSparkFound();
		uint32_t getSparks();

		bool onWawarioBeaten(uint16_t zoneAct);
		bool knowsWawario();				// Whoever hasn't met him has no idea that he exists
		int getNumWawarioWins();			// In how many zones he's been beaten
		bool hasPrank(int prank);
		const char* getPrankPlace(int prank);	// Where he has to be beaten for it, or a null pointer
	}
}

#endif
