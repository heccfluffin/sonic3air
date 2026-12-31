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
		static const uint32_t INTEREST = 100;			// Rings for each day of playing, and more with each vault and its upgrades
		static const uint32_t LUCKY_RING = 25;			// What the one in the pipe is worth, and a bit more with a better vault
		static const int HEIST_RINGS = 30;				// What the badniks are after in the Vault Defense
		static const uint32_t JACKPOT = 25;				// For each golden robber
		static const uint32_t MAX_PAID_RAIDS = 6;		// A day, both ways together

		// Robotnik has some more vaults for sale. Each can be made better without an end, and has robbers of its own: they come back
		// stronger each time they get beaten
		static const int NUM_VAULTS = 8;
		struct Vault
		{
			uint32_t mLevel = 0;			// 0 for not bought yet
			uint32_t mHeist = 1;			// Which one is next
			uint32_t mDate = 0;				// Of the last bonus
			uint32_t mPaid = 0;				// On that day
			uint32_t mBestScore = 0;
		};
		uint32_t getVaultPrice(int vault);
		uint32_t getLevelPrice(uint32_t level);			// For the next one
		uint32_t getVaultRate(int vault, uint32_t level);		// How many rings it makes in a minute. Grows slower and slower, a heist has to stay the better way

		// Help for the Vault Defense, in all vaults
		enum class Gadget { ZAPPER, OIL, FLICKY, SHIELD };
		static const int NUM_GADGETS = 4;
		static const int MAX_GADGET_LEVEL = 5;
		uint32_t getGadgetPrice(Gadget gadget, int level);		// For the next one
		uint32_t getHeistBonus(int saved, int vault, uint32_t level, uint32_t heist);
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
			inline Bank()  { mVaults[0].mLevel = 1; }		// That one's his own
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
			bool spend(uint32_t rings, uint64_t own);		// For something small, like a pet's meal
			uint32_t getDailyPay() const;
			uint32_t payInterest(uint32_t date);			// YYYYMMDD; once a day, otherwise 0
			uint32_t getRingsPerMinute() const;				// The bank makes a few by itself: more with more vaults, and with Robotnik's interest
			void onMinute();								// Of playing. Doesn't count as a change to save, as it's so little
			void setStation(int station);
			inline const Vault& getVault(int vault) const	{ return mVaults[vault]; }
			inline bool ownsVault(int vault) const			{ return mVaults[vault].mLevel > 0; }
			inline int getCurrentVault() const				{ return mCurrentVault; }
			bool setCurrentVault(int vault);
			bool buyVault(int vault, uint64_t own);			// And right in
			bool upgradeVault(int vault, uint64_t own);
			bool isHeistOpen(int vault, uint32_t date) const;		// Nothing paid yet that day
			uint32_t payHeist(int vault, uint32_t date, int saved, uint32_t score, bool isAlarm, int jackpots = 0);		// The best try of the day counts: a better one pays the rest. An alarm pays twice as much, on top of that
			uint32_t payDaily(uint32_t date, int saved, uint32_t score);		// The heist of the day: the best try pays as well
			inline uint32_t getDailyBest(uint32_t date) const	{ return (mDailyDate == date) ? mDailyBest : 0; }		// The score
			inline bool isDailyOpen(uint32_t date) const		{ return mDailyDate != date || mDailyPaid == 0; }
			uint32_t payRaid(uint32_t date, uint32_t rings);	// For either side. Only the first few of the day pay
			uint32_t payRush(uint32_t date, uint32_t rings);	// Ring for ring, but only the best Ring Rush of the day counts, as with a heist
			inline uint32_t getRushBest() const					{ return mRushBest; }
			inline uint32_t getRushToday(uint32_t date) const	{ return (mRushDate == date) ? mRushPaid : 0; }
			inline uint32_t getNumRushes() const				{ return mRushes; }
			bool announceRush(uint64_t own);					// True once, as soon as it's unlocked
			uint32_t getLuckyRing() const;
			inline int getGadgetLevel(Gadget gadget) const  { return mGadgets[(int)gadget]; }		// 0 for not bought yet
			bool buyGadget(Gadget gadget, uint64_t own);	// Or its next level
			uint32_t getVaultSteps() const;					// Everything that was bought for the vaults: more vaults, their levels, and gadgets
			inline bool isLuckyRingOpen(uint32_t date) const  { return mLuckyDate != date; }
			uint32_t payLuckyRing(uint32_t date);			// Once a day
			inline void payBonus(uint32_t rings)			{ mInterest += rings; mChanged = true; }		// From elsewhere, like Robotnik's Quiz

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
			Vault mVaults[NUM_VAULTS];
			int mCurrentVault = 0;
			int mGadgets[NUM_GADGETS] = { 0, 0, 0, 0 };
			uint32_t mLuckyDate = 0;
			uint32_t mDailyDate = 0;
			uint32_t mDailyPaid = 0;
			uint32_t mDailyBest = 0;
			uint32_t mRaidDate = 0;
			uint32_t mRaids = 0;				// Paid ones on that day
			uint32_t mRushDate = 0;
			uint32_t mRushPaid = 0;
			uint32_t mRushBest = 0;
			uint32_t mRushes = 0;
			bool mRushAnnounced = false;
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
		bool spend(uint32_t rings);
		uint32_t payInterest();					// What Robotnik just had to pay, or 0
		void setStation(int station);
		bool setCurrentVault(int vault);
		bool buyVault(int vault);
		bool upgradeVault(int vault);
		bool buyGadget(Gadget gadget);
		bool isHeistOpen(int vault);			// Today, and it's this player's
		bool isAnyHeistOpen();
		uint32_t payHeist(int vault, int saved, uint32_t score, bool isAlarm, int jackpots = 0);
		uint32_t payDaily(int saved, uint32_t score);
		uint32_t getDailyBest();
		bool isDailyOpen();
		uint32_t payRaid(uint32_t rings);
		uint32_t payRush(uint32_t rings);
		uint32_t getRushToday();
		bool isRushUnlocked();
		bool announceRush();
		bool isLuckyRingOpen();
		uint32_t payLuckyRing();
		void payBonus(uint32_t rings);

		bool hasTheme(int theme);				// Also true for those that aren't a prize
		bool hasPrank(int prank);
		int findPrize(Prize::Kind kind, int value);		// Its index, or -1

		void update(float timeElapsed);			// Saves now and then, and counts the minutes
		void save();							// Also at exit
	}
}

#endif
