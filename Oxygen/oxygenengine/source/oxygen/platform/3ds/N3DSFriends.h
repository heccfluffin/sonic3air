/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: friends nearby and what they're playing, by local wireless (no Internet needed). Each console tells
*	what its player is doing in a small note (in the beacon of a network nobody joins) and listens for the others' notes.
*	To save the battery, that only happens for some seconds every 2 minutes. Both have to be at it at the same time, so it goes
*	by the 3DS's clock, and consoles that met follow each other's rhythm from then on, however far off their clocks are. While
*	the Friends page is open, it goes on all the time.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace friends
	{
		enum class Activity : uint8_t
		{
			MENU = 0,
			PLAYING,			// In a zone
			TIME_ATTACK,
			SPECIAL_STAGE,
			BONUS_STAGE,
			FRIENDS_PAGE,		// Looking at who's nearby, too
			SWAPPING_GHOSTS,	// Waiting for someone in Time Attack
			FINDING_TEAM,		// Waiting for someone for the Team Challenge
			_NUM
		};

		struct Note
		{
			uint64_t mId = 0;				// The journal's swap ID
			std::string mName;
			Activity mActivity = Activity::MENU;
			uint8_t mZone = 0;				// As the game counts them
			uint8_t mAct = 0;
			uint8_t mCharacters = 0;		// 0 Sonic & Tails, 1 Sonic, 2 Tails, 3 Knuckles, 4 Knuckles & Tails
			uint16_t mMedalLevel = 0;		// 0 for unknown
			uint64_t mTeamPartner = 0;		// Today's, 0 for none
			uint32_t mRhythm = 0;			// Where in the 2 minutes the sender is
			bool mHasRhythm = false;
		};

		static const size_t NOTE_SIZE = 72;		// A beacon has room for 200
		std::vector<uint8_t> makeNote(const Note& note);
		bool readNote(const uint8_t* data, size_t size, Note& outNote);		// Also understands the beacons of "N3DSNearby"

		// When to be on the air. "clock" is the 3DS's clock in milliseconds.
		class Rhythm
		{
		public:
			static const uint32_t PERIOD = 120 * 1000;
			static const uint32_t ON_AIR = 20 * 1000;

		public:
			uint32_t getPosition(uint64_t clock) const;
			bool isOnAir(uint64_t clock) const;
			void onNote(uint64_t myId, const Note& note, uint64_t clock);

		private:
			uint32_t mOffset = ON_AIR / 2;		// Around each even minute, so clocks a bit off still meet
			uint64_t mLeader = 0;				// Whose rhythm this is: always the lowest ID's
			uint64_t mLeaderSeen = 0;
			uint32_t mOldOffset = 0;			// After changing over: also in the old rhythm for a while, for those who only know that one
			uint64_t mOldUntil = 0;
		};

		struct Friend
		{
			Note mNote;
			uint64_t mLastSeen = 0;			// In milliseconds, of the time passed to the list
		};

		// Who was seen, the ones there now first
		class List
		{
		public:
			static const size_t MAX_FRIENDS = 8;
			static const uint64_t NEARBY_TIME = 5 * 60 * 1000;			// Missing two check-ins is nothing special
			static const uint64_t FORGET_TIME = 60 * 60 * 1000;

		public:
			bool onNote(const Note& note, uint64_t now);		// True for someone who wasn't nearby before
			void update(uint64_t now);
			inline const std::vector<Friend>& getFriends() const  { return mFriends; }
			static bool isNearby(const Friend& other, uint64_t now)  { return now < other.mLastSeen + NEARBY_TIME; }

		private:
			std::vector<Friend> mFriends;
		};

		// Setting: tell others while playing, too, not only on the Friends page (off by default)
		bool isVisible();
		void setVisible(bool visible);

		// Called every frame. "blocked" is while the wireless is needed for something else, like the Internet
		void update(const Note& mine, bool blocked);
		void setPageOpen(bool open);
		bool isPageOpen();

		// The 3DS has either the Internet or local wireless: nothing goes on the air here while the game's sockets are open. So the main
		// thread asks each frame if the wireless is wanted, closes the sockets then if nothing needs them, and tells how it is.
		bool isWirelessWanted();
		void setInternetOpen(bool open);
		void stop();				// At exit

		std::vector<Friend> getFriends();
		uint64_t getTime();			// The time "mLastSeen" is in
		bool isOnAir();
		bool isUnavailable();		// Wireless is off, or doesn't work
		std::string getProblem();	// Why, for the player to read
		bool isWirelessOff();		// Switched off in the HOME Menu (or with the switch)
		std::string describeProblem(uint32_t result);	// The same for a failed call of the wireless service

		// Whoever else needs local wireless (from their own thread) holds one of these: waits until this is off the air and the Internet is closed
		struct WirelessHold
		{
			WirelessHold();
			~WirelessHold();
		};
	}
}

#endif
