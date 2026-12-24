/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Ring Bank, Robotnik's machine in the Sonic Gear. Every ring collected goes into its tank as well, and so do
*	those of friends nearby. Each time the tank is full, a few kicks make it give up a prize.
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
			inline uint64_t getTotal(uint64_t own) const  { return own + mFromFriends; }
			bool isFull(uint64_t own) const;
			void getLevel(uint64_t own, uint64_t& outRings, uint64_t& outSize) const;		// What's in the tank right now, never more than fits
			bool isTaken(Prize::Kind kind, int value) const;

			uint32_t onFriend(uint64_t id, uint64_t rings, uint32_t day);		// Their total; returns how many of them are new
			bool take(uint64_t own, Prize& outPrize);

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

		bool hasTheme(int theme);				// Also true for those that aren't a prize
		bool hasPrank(int prank);
		int findPrize(Prize::Kind kind, int value);		// Its index, or -1

		void update(float timeElapsed);			// Saves now and then
		void save();							// Also at exit
	}
}

#endif
