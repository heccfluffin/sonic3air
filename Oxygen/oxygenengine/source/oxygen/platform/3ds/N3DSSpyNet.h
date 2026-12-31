/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Eggspionage with several consoles, over local wireless.
*
*	One console opens a ship, and the others come aboard. All of them run the whole game: the same seed, and the same inputs in the same
*	tick. The host decides which inputs those are, so it never has to wait for anybody. The others get them a moment later. So nobody has
*	to send where everyone is, what they know and what they say. CPUs take over from those who leave, and if the host leaves, everybody
*	goes on alone from right there.
*	"Session" has no 3DS code in it, so the tests can run it.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS) || defined(N3DS_HOST_TEST)

#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSGuests.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"
#else
	#include "N3DSSpyGame.h"
#endif

#include <cstdint>
#include <deque>
#include <string>
#include <vector>


namespace n3ds
{
	namespace spynet
	{
		static const int MAX_HUMANS = 6;				// As many as the smallest group has

		// Where somebody is. Only for Hide and Seek inside of the zones: there, everybody's own console moves them
		struct Place
		{
			enum Flag : uint8_t { ON_GROUND = 0x01, FACES_LEFT = 0x02, ATTACKS = 0x04 };
			uint16_t mX = 0;			// The feet; all zero for not there yet
			uint16_t mY = 0;
			uint8_t mFlags = 0;
			uint8_t mKind = 0;			// What to turn into, up to 7
			uint16_t mSprite = 0;		// How it looks like right now
			uint8_t mTurn = 0;
			bool operator==(const Place& other) const	{ return mX == other.mX && mY == other.mY && mFlags == other.mFlags && mKind == other.mKind && mSprite == other.mSprite && mTurn == other.mTurn; }
			bool operator!=(const Place& other) const	{ return !(*this == other); }
		};

		// What one of them does in one tick
		struct Frame
		{
			spygame::Input mInput;
			spygame::Command mCommand;
			Place mPlace;

			bool hasPresses() const;
		};

		struct Settings
		{
			uint8_t mCast = 0;			// 0 Sonic and friends, 1 badniks, 2 both, with twice as many characters
			uint8_t mSize = 0;
			uint8_t mRole = 0;
			uint8_t mSpecials = 1;		// Special roles
			uint8_t mMap = 0;			// NUM_MAPS: any. More than that: Hide and Seek inside of the zones
			uint8_t mSpot = 0;			// Of a round in there: the host has chosen it
			bool operator==(const Settings& other) const	{ return mSpot == other.mSpot && mCast == other.mCast && mSize == other.mSize && mRole == other.mRole && mSpecials == other.mSpecials && mMap == other.mMap; }
		};

		struct Person
		{
			uint64_t mId = 0;
			std::string mName;
			uint8_t mCharacter = 0;
			uint8_t mHat = 0;			// Only for the looks, see "N3DSSpyHats.h"
			uint8_t mLevel = 1;
			guests::Look mLook;
			bool mIsLoaded = false;		// For the current round
		};

		class Session
		{
		public:
			static const uint64_t LOST_AFTER = 8000;		// Milliseconds

			Session() {}
			Session(bool isHost, uint64_t myId, const std::string& myName, uint32_t number, uint8_t character);

			inline bool isHost() const						{ return mIsHost; }
			inline uint32_t getNumber() const				{ return mNumber; }

			// The lobby. The host comes first
			const std::vector<Person>& getPeople() const	{ return mPeople; }
			bool isAboard() const;							// Guest: the host knows about us
			bool isTaken(uint8_t character) const;			// By somebody else
			void setCharacter(uint8_t character);			// Guests get it if it's still free
			// Characters from mods: only those that everybody here has. The seat stays, it's only for the looks
			void setKnownGuests(const std::vector<uint32_t>& ids);
			void takeGuestsFrom(const Session& other)		{ mKnownGuests = other.mKnownGuests; mLook = other.mLook; }
			const std::vector<uint32_t>& getCommonGuests() const	{ return mCommonGuests; }
			void setLook(const guests::Look& look);
			bool isTaken(const guests::Look& look) const;
			void setHat(uint8_t hat, uint8_t level);
			const std::vector<guests::Look>& getRoundLooks() const	{ return mRoundLooks; }		// Of all seats, also the CPUs'
			void setSettings(const Settings& settings)		{ mSettings = settings; }
			const Settings& getSettings() const				{ return mSettings; }

			// A round
			void startRound(uint32_t seed);					// Only the host
			inline uint8_t getRound() const					{ return mRound; }		// Changes with each one, 0 before the first
			const std::vector<Person>& getRoundPeople() const	{ return mRoundPeople; }
			const Settings& getRoundSettings() const		{ return mRoundSettings; }
			inline uint32_t getSeed() const					{ return mSeed; }
			int getMyIndex() const;							// In the round, -1 for not being in it
			void setLoaded()								{ mLoadedRound = mRound; }
			bool isEverybodyLoaded(uint64_t now) const;		// The host waits for that
			bool isInRound() const;							// Guest: false if the host goes on without us
			void endRound()									{ mIsPlaying = false; }

			// Its ticks
			std::vector<Frame> addStep(const Frame& own, uint64_t now);		// The host's: what everybody does in this one
			void setInput(const Frame& own);				// The guest's, whenever there's something new
			bool takeStep(std::vector<Frame>& outFrames);	// False if it hasn't arrived yet
			inline int getNumWaiting() const				{ return (int)mSteps.size(); }
			void addChecksum(uint32_t tick, uint32_t checksum);
			static const uint32_t CHECK_EVERY = 60;			// Ticks

			// The connection
			void onPacket(const uint8_t* data, size_t size, uint64_t now);
			std::vector<uint8_t> makePacket(uint64_t now);
			inline bool isPlaying() const					{ return mIsPlaying; }
			bool isLost(uint64_t now) const;				// Guest: nothing from the host anymore
			void leave()									{ mIsLeaving = true; }

			// For the logfile and the tests
			std::vector<std::string> takeNews();

		private:
			struct Guest
			{
				Person mPerson;
				uint8_t mWish = 0;
				guests::Look mLookWish;
				std::vector<uint32_t> mKnown;
				uint64_t mLastPacket = 0;
				uint32_t mPacketCount = 0;
				uint8_t mLoadedRound = 0;
				uint32_t mNextTick = 0;			// The first one it still needs
				uint8_t mHeld = 1;
				Place mPlace;
				uint32_t mNextPress = 0;		// Those before have arrived
				std::deque<Frame> mPresses;
			};
			struct Check { uint32_t mTick = 0; uint32_t mChecksum = 0; };
			struct Step
			{
				uint8_t mPresent = 0;			// A bit for each one with something new
				std::vector<uint8_t> mBytes;
			};
			Guest* findGuest(uint64_t id);
			int findRoundIndex(uint64_t id) const;
			void drop(int roundIndex, const char* reason);
			void updatePeople();
			void updateCommonGuests();
			uint8_t getNumCharacters() const		{ return (uint8_t)(spygame::MAX_PLAYERS * ((mSettings.mCast == 2) ? 2 : 1)); }
			void onGuestPacket(uint64_t sender, const uint8_t* data, size_t size, uint8_t flags, uint8_t round, uint64_t now);
			void onHostPacket(const uint8_t* data, size_t size, uint8_t flags, uint8_t round);

		private:
			bool mIsHost = false;
			uint64_t mMyId = 0;
			std::string mMyName;
			uint32_t mNumber = 0;
			uint8_t mCharacter = 0;
			uint8_t mHat = 0;
			uint8_t mLevel = 1;
			guests::Look mLook;
			std::vector<uint32_t> mKnownGuests;
			std::vector<uint32_t> mCommonGuests;
			bool mIsLeaving = false;
			uint32_t mPacketCount = 0;
			uint64_t mStart = 0;
			uint64_t mLastPacket = 0;
			uint32_t mTheirCount = 0;
			bool mHostLeft = false;

			Settings mSettings;
			std::vector<Person> mPeople;
			std::vector<Guest> mGuests;				// Only the host has them

			uint8_t mRound = 0;
			bool mIsPlaying = false;
			uint32_t mSeed = 0;
			Settings mRoundSettings;
			std::vector<Person> mRoundPeople;
			std::vector<guests::Look> mRoundLooks;
			uint8_t mGone = 0;						// A bit for each one of the round
			uint8_t mAnnounced = 0;					// The game knows about it
			uint8_t mLoadedRound = 0;
			uint64_t mRoundStart = 0;

			// Host
			std::deque<Step> mHistory;				// What somebody still needs
			uint32_t mHistoryStart = 0;
			std::deque<Check> mChecks;
			// Guest
			std::deque<std::vector<Frame>> mSteps;
			uint32_t mNextTick = 0;					// The next one to receive
			uint8_t mHeld[MAX_HUMANS] = { 0 };		// By everybody, at that one
			uint8_t mMyHeld = 1;
			Place mPlaces[MAX_HUMANS];				// The same for where they are
			Place mMyPlace;
			std::deque<Frame> mMyPresses;
			uint32_t mFirstPress = 0;
			Check mMyCheck;

			std::vector<std::string> mNews;
		};

	#if defined(PLATFORM_3DS)

		enum class LinkState : uint8_t { OFF = 0, STARTING, SEARCHING, JOINING, CONNECTED, FAILED };

		struct Ship
		{
			uint32_t mNumber = 0;
			std::string mName;			// The host's
			int mPeople = 0;
			bool mIsPlaying = false;
			bool mOtherBuild = false;
		};

		void open(uint64_t myId, const std::string& myName, uint8_t character);		// A ship of our own
		void search(uint64_t myId, const std::string& myName, uint8_t character);
		std::vector<Ship> getShips();
		void join(uint32_t number);
		void end();						// Tells the others, but doesn't wait
		void stop();					// Waits until it's over

		LinkState getLinkState();
		std::string getProblem();
		uint64_t getTime();

		struct LockedSession
		{
			LockedSession();
			~LockedSession();
			Session* operator->();
		};
	#endif
	}
}

#endif
