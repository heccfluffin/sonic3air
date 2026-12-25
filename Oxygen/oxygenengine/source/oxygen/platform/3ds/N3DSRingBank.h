/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Ring Bank, Robotnik's machine in the Sonic Gear. Every ring collected goes into its tank as well, and so do
*	those of friends nearby. Each time the tank is full, a few kicks make it give up a prize. The same rings also pay for upgrades
*	of the Gear; that doesn't empty the tank.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <string>
#include <vector>


namespace n3ds
{
	namespace ringbank
	{
		struct Prize
		{
			enum class Kind : uint8_t { THEME, PRANK, BOX, VOUCHERS };
			Kind mKind = Kind::BOX;
			int mValue = 0;				// Which theme of the Gear, which of n3ds::friends::Prank, or how many
			uint64_t mRings = 0;		// In total, so it doesn't start over with each prize
		};
		Prize getPrize(uint32_t index);			// It never runs out of them

		// New parts for the Gear, to buy with rings
		enum class Upgrade : uint8_t
		{
			BADNIK_RADAR = 0,
			RADIO,				// Any zone's music, everywhere
			SAVINGS,			// Robotnik pays interest
			SECOND_DISH,		// One more badnik a day
			LURE,				// Rare badniks come more often
			GOLD_DETECTOR,		// Now and then one of gold
			_NUM
		};
		static const int NUM_UPGRADES = (int)Upgrade::_NUM;
		static const uint32_t INTEREST = 50;			// Rings for each day of playing
		static const uint32_t LUCKY_RING = 25;			// What the one in the pipe is worth
		static const int HEIST_RINGS = 30;				// What the badniks are after in the Vault Defense
		uint32_t getHeistBonus(int saved);
		uint32_t getUpgradePrice(Upgrade upgrade);
		bool needsBadnikRadar(Upgrade upgrade);			// It's no use without that one

		// What came from friends, and the prizes that are out. The player's own rings are counted in the journal
		class Bank
		{
		public:
			static const uint32_t FIRST_TIME = 100;			// From someone new, at most: they may have collected for months
			static const uint32_t MAX_PER_DAY = 2000;		// From the same friend
			static const size_t MAX_FRIENDS = 100;

		public:
			inline uint64_t getFromFriends() const  { return mFromFriends; }
			inline uint32_t getNumTaken() const		{ return mTaken; }		// Prizes
			inline uint64_t getInterest() const		{ return mInterest; }
			inline uint64_t getTotal(uint64_t own) const  { return own + mFromFriends + mInterest; }
			uint64_t getBalance(uint64_t own) const;		// What's left for upgrades
			inline bool has(Upgrade upgrade) const  { return (mUpgrades & (1u << (int)upgrade)) != 0; }
			inline int getStation() const			{ return mStation; }		// Of the radio; -1 if it's off
			bool isFull(uint64_t own) const;
			void getLevel(uint64_t own, uint64_t& outRings, uint64_t& outSize) const;		// What's in the tank right now, never more than fits
			bool isTaken(Prize::Kind kind, int value) const;

			uint32_t onFriend(uint64_t id, uint64_t rings, uint32_t day);		// Their total; returns how many of them are new
			bool take(uint64_t own, Prize& outPrize);
			bool buy(Upgrade upgrade, uint64_t own);
			uint32_t payInterest(uint32_t date);			// YYYYMMDD; once a day, otherwise 0
			void setStation(int station);
			inline bool isHeistOpen(uint32_t date) const	{ return mHeistDate != date || mHeistPaid == 0; }		// Nothing paid yet that day
			inline uint32_t getBestScore() const			{ return mBestScore; }
			uint32_t payHeist(uint32_t date, int saved, uint32_t score);		// The best try of the day counts: a better one pays the rest
			inline bool isLuckyRingOpen(uint32_t date) const  { return mLuckyDate != date; }
			uint32_t payLuckyRing(uint32_t date);			// Once a day

			std::string toText() const;
			void fromText(const std::string& text);
			bool takeChanged();

		private:
			struct Friend
			{
				uint64_t mId = 0;
				uint64_t mRings = 0;
				uint32_t mDay = 0;
				uint32_t mToday = 0;
			};

		private:
			uint64_t mFromFriends = 0;
			uint64_t mInterest = 0;				// And the bonuses
			uint32_t mInterestDate = 0;
			uint64_t mSpent = 0;
			uint32_t mUpgrades = 0;				// A bit for each
			int mStation = -1;
			uint32_t mHeistDate = 0;
			uint32_t mHeistPaid = 0;			// On that day
			uint32_t mBestScore = 0;
			uint32_t mLuckyDate = 0;
			uint32_t mTaken = 0;
			std::vector<Friend> mFriends;		// The one seen last at the end
			bool mChanged = false;
		};

		// The one of this player; main thread only
		const Bank& get();
		uint64_t getOwnRings();
		bool isFull();
		uint32_t onFriend(uint64_t id, uint64_t rings);
		bool take(Prize& outPrize);				// Boxes and vouchers go right into the journal
		uint64_t getBalance();
		bool has(Upgrade upgrade);
		bool buy(Upgrade upgrade);
		uint32_t payInterest();					// What Robotnik just had to pay, or 0
		void setStation(int station);
		bool isHeistOpen();						// Today
		uint32_t payHeist(int saved, uint32_t score);
		bool isLuckyRingOpen();
		uint32_t payLuckyRing();

		bool hasTheme(int theme);				// Also true for those that aren't a prize
		bool hasPrank(int prank);
		int findPrize(Prize::Kind kind, int value);		// Its index, or -1

		void update(float timeElapsed);			// Saves now and then
		void save();							// Also at exit
	}
}

#endif
