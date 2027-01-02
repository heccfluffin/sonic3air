/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: friends nearby and what they're playing, by local wireless (no Internet needed). Each console tells
*	what its player is doing in a small note (in the beacon of a network nobody joins) and listens for the others' notes.
*	To save the battery, that can happen for just some seconds every 2 minutes. Both have to be at it at the same time, so it goes
*	by the 3DS's clock, and consoles that met follow each other's rhythm from then on, however far off their clocks are. While
*	the Friends page is open, or as LIVE is chosen, it goes on all the time.
*	The notes also carry emotes and gifts to the others, and receipts for the ones that came, so a lost note doesn't matter.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"
#include "oxygen/platform/3ds/N3DSRaceTalk.h"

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
			RACING,				// Against someone nearby. Never in a note, only from the race's own network: b119 would refuse the note
			_NUM
		};

		// More about Activity::MENU, only since b139 (older builds don't look at it)
		enum class Place : uint8_t
		{
			NONE = 0,
			MODS,				// The Mods menu
			MOD_BROWSER,		// These need the Internet, so there's no local wireless while that takes
			MOD_DOWNLOAD,
			UPDATE,
			QUIZ,				// Robotnik's
			VAULT_DEFENSE,
			SPYGAME,			// These two with what's going on there in the note's "mAct", see "packRound". Since b168
			HIDE_AND_SEEK,
			_NUM
		};
		inline bool needsInternet(Place place)  { return place >= Place::MOD_BROWSER && place <= Place::UPDATE; }

		// When to tell others and look for them while playing (on the Friends page, it's always)
		enum class Visibility : uint8_t
		{
			OFF = 0,
			SAVER,				// Every 2 minutes
			LIVE,				// All the time
			ONLINE				// Not nearby at all: friends by friend code, over the Internet (see N3DSOnline)
		};

		static const uint8_t NUM_EMOTES = 6;
		enum Gift : uint8_t
		{
			GIFT_RINGS = 0,
			GIFT_SHIELD,
			GIFT_PARTNER,		// Somebody who helps for 3 minutes. Only known since b142
			NUM_GIFTS
		};

		enum Prank : uint8_t
		{
			PRANK_BOX = 0,		// Looks just like a gift, until it's opened
			PRANK_PIE,			// Onto the screen
			PRANK_FLIP,			// The world on its head for a moment
			PRANK_WOBBLE,		// Or at sea
			PRANK_SQUEAK,		// Shoes that squeak with each jump
			PRANK_VISIT,		// Robotnik comes to look at them
			PRANK_RAIN,			// A little cloud that follows them. This one and the next are prizes of the Ring Bank
			PRANK_GOLD,			// Rings that aren't real
			PRANK_WARP,			// Off to a special or bonus stage
			PRANK_BANISH,		// Somewhere without a way out, for 2 minutes. This one and the next are only known since b131
			PRANK_DISGUISE,		// A mustache, and glasses
			PRANK_ALARM,		// For nothing at all
			PRANK_VINES,		// Mushroom Hill's sticky vines, wherever they stand
			PRANK_BOUNCE,		// Robotnik again, but bouncy
			PRANK_SPRINGS,		// Out of the ground
			PRANK_WEIGHT,		// 1000 tons
			PRANK_SHRINK,		// Very small for a while
			PRANK_TIMBER,		// Hey Ho and his axe. This one and the next two are only known since b139
			PRANK_STRIKE,		// Bowling
			PRANK_HAND,			// The big one, out of the ground
			PRANK_SWAP,			// They play somebody else for a while. This one and the next are only known since b142
			PRANK_KNUCKLES,		// & Knuckles. Many of them
			PRANK_BANANA,		// Peels on the ground. This one and the next are only known since b149
			PRANK_BADNIKS,		// With parachutes
			PRANK_BUTTONS,		// Left is right. This one and all that follow are only known since b160
			PRANK_CRASH,		// It only looks like one
			PRANK_HICCUPS,
			PRANK_DARK,			// Somebody's at the light switch
			PRANK_BEES,
			PRANK_SCRIBBLES,	// A marker on the screen
			PRANK_WAWARIO,		// He comes himself. Only for those who've met him in Eggspionage, and only known since b162
			PRANK_KICK,			// He kicks them into a special stage, and from there into Wawario Land. Only known since b169. The news have no room for more than that
			NUM_PRANKS,
			SHOWN_WAWARIO_BOSS = NUM_PRANKS,	// Only on the prank page: it's sent as PRANK_WAWARIO with a job of its own, WAWARIO_BOSS_JOB
			SHOWN_WAWARIO_TAXES,				// The same, with WAWARIO_TAXES_JOB
			SHOWN_WAWARIO_WINDOW,				// And with WAWARIO_WINDOW_JOB
			SHOWN_WAWARIO_PIN,					// WAWARIO_PIN_JOB
			SHOWN_NO_AIR,						// PRANK_ALARM with NO_AIR_JOB
			SHOWN_WAWARIO_RING					// WAWARIO_RING_JOB
		};
		static const uint8_t WAWARIO_BOSS_JOB = 20;		// He waits for the boss, and takes over
		static const uint8_t WAWARIO_TAXES_JOB = 21;	// Somebody has to do them. Builds from before that take it for one of his usual visits
		static const uint8_t WAWARIO_WINDOW_JOB = 22;	// He's brought one along
		static const uint16_t WAWARIO_TAXES_BUILD = 177;	// Both of them
		static const uint8_t WAWARIO_PIN_JOB = 23;		// He goes bowling
		static const uint8_t NO_AIR_JOB = 7;			// Of a false alarm: a countdown instead. Builds from before that just do the alarm
		static const uint16_t WAWARIO_PIN_BUILD = 178;	// This one and the one before
		static const uint8_t WAWARIO_RING_JOB = 24;		// Ninety seconds in the ring with him
		static const uint16_t WAWARIO_RING_BUILD = 179;

		// How a prank went, for whoever sent it
		enum class PrankResult : uint8_t
		{
			CAUGHT = 0,
			DODGED,
			WAITING,			// They're somewhere without pranks right now
			WENT_OFF,			// For all the others, once it really happened. This one and the next are only known since b148
			LOST,				// Something was always in the way
			_NUM
		};
		inline uint8_t makePrankNews(uint8_t prank, PrankResult result)  { return (uint8_t)((prank & 0x1f) | ((uint8_t)result << 5)); }
		inline bool readPrankNews(uint8_t value, uint8_t& outPrank, PrankResult& outResult)
		{
			outPrank = value & 0x1f;
			outResult = (PrankResult)(value >> 5);
			return outPrank < NUM_PRANKS && outResult < PrankResult::_NUM;
		}

		// An emote, a gift or a prank on its way
		struct Message
		{
			enum class Kind : uint8_t { NONE = 0, EMOTE, GIFT, PRANK, RAID, RAID_RESULT, PRANK_NEWS };		// Raids since b129, news since b140
			Kind mKind = Kind::NONE;
			uint8_t mValue = 0;				// Which emote, gift or prank; the squad or the result, see "n3ds::heists"
			uint32_t mNumber = 0;			// Random, for receipts
			uint64_t mTo = 0;				// Whose ID; 0 for everyone (emotes only)
		};

		struct Note
		{
			uint64_t mId = 0;				// The journal's swap ID
			std::string mName;
			Activity mActivity = Activity::MENU;
			uint8_t mZone = 0;				// As the game counts them
			uint8_t mAct = 0;
			Place mPlace = Place::NONE;		// In the menus
			uint8_t mCharacters = 0;		// 0 Sonic & Tails, 1 Sonic, 2 Tails, 3 Knuckles, 4 Knuckles & Tails
			uint16_t mMedalLevel = 0;		// 0 for unknown
			uint64_t mTeamPartner = 0;		// Today's, 0 for none
			uint8_t mTeamDay = 0;			// Day of the month of that team, 0 if the progress isn't known (builds before b131)
			uint16_t mTeamProgress[3] = { 0 };		// Their own part of the three goals
			uint32_t mRhythm = 0;			// Where in the 2 minutes the sender is
			bool mHasRhythm = false;
			bool mTakesMessages = false;	// Builds before b119 don't
			bool mLive = false;				// Is on the air all the time
			bool mHasMods = false;			// Their stage or character may be a different one
			bool mCanRace = false;			// Builds before b120 can't, and don't know pranks
			bool mTakesPranks = false;		// A setting
			bool mKnowsMorePranks = false;	// Builds before b131 don't: PRANK_BANISH and what comes after it
			bool mKnowsBossPranks = false;	// Builds before b139 don't: PRANK_TIMBER and what comes after it
			bool mKnowsPartners = false;	// Builds before b142 don't: PRANK_SWAP and what comes after it, and GIFT_PARTNER
			bool mKnowsWawario = false;		// Builds before b162 don't
			bool mKnowsKick = false;		// Builds before b169 don't
			bool mKnowsWawarioBoss = false;	// Builds before b170 don't
			bool mKnowsMischief = false;	// Builds before b160 don't: PRANK_BUTTONS and what comes after it, and Robotnik's jobs after the stand-in
			bool mKnowsGolden = false;		// Builds before b159 don't: a Switcheroo with a choice
			bool mKnowsMoreJobs = false;	// Builds before b149 don't: PRANK_BANANA and what comes after it, and Robotnik's jobs from the sixth one on
			bool mKnowsPrankNews = false;	// Builds before b148 don't: PrankResult::WENT_OFF and what comes after it
			uint16_t mBuild = 0;			// Which one they have; 0 for unknown, as in builds before b146
			bool mTakesWarps = false;		// Builds before b124 don't know that prank
			bool mHasBank = false;			// Builds before b121 don't have the Ring Bank and its pranks
			uint32_t mRings = 0;			// All they ever collected, for the Ring Bank
			bool mTakesRaids = false;		// Builds before b129 don't have them
			uint32_t mDailyScore = 0;		// Their best in the heist of the day
			uint16_t mDailyDate = 0;		// Month and day of that
			uint16_t mPet = 0;				// Their badnik, see "n3ds::pet::Look"; 0 for none
			Look mLook;						// Of a character from a mod; not set for the game's own, and in builds before b134
			racetalk::Sign mRace;			// An invitation to a race, or the answer to one
			std::vector<Message> mMessages;		// Up to MAX_MESSAGES
			std::vector<uint32_t> mReceipts;	// The numbers of messages that arrived, up to MAX_RECEIPTS
		};

		static const size_t NOTE_SIZE = 196;		// A beacon has room for 200
		static const size_t B145_NOTE_SIZE = 194;	// Without the build's number
		static const size_t B141_NOTE_SIZE = 193;	// Without the last byte: one bit for each thing a build knows
		static const size_t B133_NOTE_SIZE = 178;	// Without the look
		static const size_t B130_NOTE_SIZE = 172;	// Without the progress of the team
		static const size_t B121_NOTE_SIZE = 166;	// Without the heist of the day
		static const size_t B120_NOTE_SIZE = 162;	// Without the Ring Bank
		static const size_t B119_NOTE_SIZE = 148;	// Without races
		static const size_t OLD_NOTE_SIZE = 72;		// Up to b118, without messages
		static const size_t MAX_MESSAGES = 3;
		static const size_t MAX_RECEIPTS = 8;
		std::vector<uint8_t> makeNote(const Note& note);
		bool readNote(const uint8_t* data, size_t size, Note& outNote);		// Also understands the beacons of "N3DSNearby"

		// Instead of a note, there's something else in the same place now and then: a page for N3DSFlickbook. Builds before b172 ignore those
		struct Page
		{
			uint64_t mId = 0;				// Whose it is
			std::string mName;				// These two are from their last note
			uint8_t mCharacters = 0;
			std::vector<uint8_t> mData;
		};
		static const size_t MAX_PAGE_SIZE = NOTE_SIZE - 16;
		std::vector<uint8_t> makePage(uint64_t id, const std::vector<uint8_t>& data);
		bool readPage(const uint8_t* data, size_t size, uint64_t& outId, std::vector<uint8_t>& outData);

		Note toOnlineNote(const Note& note);			// What's different over the Internet, on the way out and in
		Note fromOnlineNote(const Note& note);

		// When to be on the air. "clock" is the 3DS's clock in milliseconds.
		class Rhythm
		{
		public:
			static const uint32_t PERIOD = 120 * 1000;
			static const uint32_t ON_AIR = 20 * 1000;
			static const uint32_t QUICK_PERIOD = 15 * 1000;		// As long as somebody is nearby: messages shouldn't take minutes
			static const uint32_t QUICK_ON_AIR = 6 * 1000;

		public:
			uint32_t getPosition(uint64_t clock) const;
			bool isOnAir(uint64_t clock, bool someoneNearby = false) const;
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
			uint64_t mNearbyTime = 0;		// How long they count as nearby after that
		};

		// Who was seen, the ones there now first
		class List
		{
		public:
			static const size_t MAX_FRIENDS = 8;
			static const uint64_t NEARBY_TIME = 5 * 60 * 1000;			// Missing two check-ins is nothing special
			static const uint64_t NEARBY_TIME_LIVE = 75 * 1000;			// If both are on the air all the time. Through a wall, much of it gets lost
			static const uint64_t AWAY_TIME = 15 * 60 * 1000;			// If they said they're off to the Internet
			static const uint64_t FORGET_TIME = 24 * 60 * 60 * 1000;
			static const uint64_t CLOCK_SLACK = 2 * 60 * 60 * 1000;		// The clock may have been set back a bit, e.g. for winter time

		public:
			bool onNote(const Note& note, uint64_t now, bool live = false, bool online = false);		// True for someone who wasn't nearby before; "live" if this console is
			void update(uint64_t now);
			std::vector<uint8_t> save(uint64_t now, uint64_t clock) const;		// For the next time the game runs. "clock" goes on while it doesn't
			void load(const std::vector<uint8_t>& data, uint64_t now, uint64_t clock);		// Nobody of them counts as nearby
			inline const std::vector<Friend>& getFriends() const  { return mFriends; }
			static bool isNearby(const Friend& other, uint64_t now)  { return now < other.mLastSeen + other.mNearbyTime; }

		private:
			std::vector<Friend> mFriends;
		};

		// What goes out and what came in. All times in milliseconds
		class Mailbox
		{
		public:
			static const uint64_t EMOTE_TIME = 150 * 1000;			// Long enough to meet someone who's only on the air every 2 minutes
			static const uint64_t GIFT_TIME = 15 * 60 * 1000;		// They might be out of reach for a while
			static const size_t MAX_FOR_ONE = 6;					// On their way at once to the same friend. If they don't all fit into a note, they take turns
			static const size_t MAX_ON_THEIR_WAY = 14;				// And to all of them together. One whose console doesn't answer shouldn't be in everybody else's way
			static const uint64_t EMOTE_PAUSE = 1500;
			static const uint64_t GIFT_PAUSE = 3 * 60 * 1000;		// For each friend
			static const uint64_t PRANK_PAUSE = 60 * 1000;			// Also for each, and not the same as for gifts
			static const uint64_t BIG_PRANK_PAUSE = 3 * 60 * 1000;	// After a trip or a banishment
			static const uint64_t BANISH_PAUSE = 10 * 60 * 1000;	// Until the next banishment. Anything else is fine sooner
			static const uint64_t RAID_PAUSE = 5 * 60 * 1000;
			static const size_t MAX_WAITING = 6;					// Of those that came in

			struct Received
			{
				Message mMessage;
				uint64_t mFrom = 0;
				std::string mName;
				uint8_t mCharacters = 0;
				Look mLook;
			};
			struct Delivery
			{
				Message mMessage;
				uint64_t mBy = 0;			// Who got it
				bool mArrived = false;		// Otherwise it's a gift or prank nobody took in time
			};

		public:
			bool send(Message::Kind kind, uint8_t value, uint64_t to, uint32_t number, uint64_t now);	// False if it's too early for another one
			uint64_t getWait(Message::Kind kind, uint64_t to, uint64_t now, uint8_t value = 0) const;		// Until the next gift or this prank for this friend
			std::vector<Message> cancelPranks();					// Gives back those that were still on their way. The next ones can go out right away
			void onNote(uint64_t myId, const Note& note, uint64_t now);
			void update(uint64_t now);
			void addTo(Note& mine) const;
			bool isBusy() const  { return !mOutbox.empty(); }
			bool isWaitingForReceipt() const;		// For something that's only for one friend
			void nextTurn()  { mTurn += MAX_MESSAGES - 1; }			// Before each time on the air
			bool takeReceived(Received& outReceived);
			size_t getNumReceived() const  { return mReceived.size(); }
			bool takeDelivery(Delivery& outDelivery);

		private:
			struct Outgoing
			{
				Message mMessage;
				uint64_t mSent = 0;
				std::vector<uint64_t> mGotBy;
			};
			struct LastSent
			{
				Message::Kind mKind = Message::Kind::NONE;
				uint8_t mValue = 0;
				uint64_t mTo = 0;
				uint64_t mTime = 0;
			};

		private:
			static uint64_t getPause(Message::Kind kind, uint8_t sent, uint8_t next);

			std::vector<Outgoing> mOutbox;
			std::vector<LastSent> mLastSent;
			std::vector<uint32_t> mReceipts;		// The latest last
			std::vector<uint32_t> mKnown;			// More than there are receipts for, so nothing comes twice
			std::vector<Received> mReceived;
			std::vector<Delivery> mDeliveries;
			uint64_t mNextEmote = 0;
			size_t mTurn = 0;
		};

		// Setting (off by default)
		Visibility getVisibility();			// OFF as well while the 3DS extras are off
		Visibility getVisibilitySetting();
		void setVisibility(Visibility visibility);
		bool areWelcomePranks();		// Another one, on by default: others can only prank who wants that
		void setWelcomePranks(bool welcome);
		int getGearTheme();				// The colors of the Sonic Gear, see "gear::getTheme"
		void setGearTheme(int theme);

		// To a friend's ID, or 0 for everyone nearby (emotes only). False if it's too early for another one
		bool sendEmote(uint8_t emote, uint64_t to);
		bool sendGift(uint8_t gift, uint64_t to);
		std::vector<Message> cancelPranks();
		bool sendPrank(uint8_t prank, uint64_t to, uint8_t job = 0);		// The job, from 0 to 31, is for Robotnik's visit: see "getJob"
		// It's in the number, so older builds don't mind. There were only four at first: for those, the fifth one looks like the third
		static const uint32_t FIFTH_JOB = 0xaa;
		// From the sixth one on (since b149), there's a mark in two places of the number. Older builds take one of the first four for that
		static const uint32_t MORE_JOBS = 0x5e0000c0, MORE_JOBS_MASK = 0xff0000e0;
		inline uint8_t getJob(const Message& message)
		{
			return ((message.mNumber & MORE_JOBS_MASK) == MORE_JOBS) ? (uint8_t)(message.mNumber & 0x1f) : ((message.mNumber & 0xff) == FIFTH_JOB) ? 4 : (uint8_t)(message.mNumber & 3);
		}
		// A Switcheroo can come with a choice, as its job: that's the golden one, for Play Coins. The free one has job 0
		enum GoldenSwap : uint8_t { GOLDEN_SONIC = 8, GOLDEN_TAILS, GOLDEN_KNUCKLES, GOLDEN_NORBERT, GOLDEN_END };
		inline bool isGolden(uint8_t prank, uint8_t job)	{ return prank == PRANK_SWAP && job >= GOLDEN_SONIC && job < GOLDEN_END; }
		inline uint32_t makeJobNumber(uint32_t random, uint8_t job)
		{
			if (job >= 5)
				return (random & ~MORE_JOBS_MASK & ~0x1fu) | MORE_JOBS | 0x100 | (job & 0x1f);
			uint32_t number = (random & ~3u) | 0x100 | (job & 3);
			if (job == 4)
				number = (number & ~0xffu) | FIFTH_JOB;
			else if ((number & 0xff) == FIFTH_JOB)
				number ^= 0x10;
			if ((number & MORE_JOBS_MASK) == MORE_JOBS)
				number ^= 0x01000000;
			return number;
		}
		bool sendRaid(uint8_t squad, uint64_t to, uint32_t number = 0);		// The number is for "n3ds::raids"
		bool sendPrankNews(uint8_t prank, PrankResult result, uint64_t to);		// The same here. True as well if their build doesn't know that result
		bool sendRaidResult(uint8_t result, uint64_t to);		// False if there's no room right now
		uint64_t getGiftWait(uint64_t to);
		uint64_t getPrankWait(uint64_t to, uint8_t prank = 0);
		uint64_t getRaidWait(uint64_t to);
		bool takeReceived(Mailbox::Received& outReceived);
		bool takeDelivery(Mailbox::Delivery& outDelivery);

		// Races: agreeing on one, see "racetalk::Talk"
		struct Race
		{
			racetalk::State mState = racetalk::State::IDLE;
			uint64_t mPartner = 0;
			std::string mPartnerName;
			uint8_t mAct = 0;
			uint32_t mNumber = 0;
			int mSecondsLeft = 0;
			bool mIsHost = false;		// Only from "takeRaceStart"
		};
		bool inviteToRace(uint64_t to, uint8_t act);
		void answerRace(bool accept);
		void cancelRace();
		Race getRace();
		racetalk::News takeRaceNews(Race& outRace);
		bool takeRaceStart(Race& outRace);		// Both agreed: time to connect (see N3DSRace)

		// Called every frame. "blocked" is while the wireless is needed for something else, like the Internet
		void update(const Note& mine, bool blocked);
		void setPageOpen(bool open);
		bool isPageOpen();
		void setGearOpen(bool open);		// The Sonic Gear on the bottom screen: on the air as well, unless the visibility is OFF
		bool isBlocked();
		const char* describePlace(Place place);		// Like "Browsing mods"; empty for NONE
		std::string describePlace(const Note& note);	// With more about it, like "Eggspionage: meeting, Egg Carrier"

		enum class Round : uint8_t { LOBBY = 0, PLAYING, MEETING, OVER };
		uint8_t packRound(Round round, int map);		// The map can be -1

		// Before the wireless goes to the Internet: is there anyone to tell it, and did they get to hear it?
		bool shouldSayGoodbye();
		bool isGoodbyeSaid();

		void refresh();					// Off the air and on again right away, whatever went wrong before
		bool isRefreshing();
		void saveSeen();				// At exit: who was seen, with their last status

		// The 3DS has either the Internet or local wireless: nothing goes on the air here while the game's sockets are open. So the main
		// thread asks each frame if the wireless is wanted, closes the sockets then if nothing needs them, and tells how it is.
		bool isWirelessWanted();
		bool isWirelessHeld();			// Something the player does right now needs it, like a race
		void setInternetOpen(bool open);
		void requestStop();			// As soon as it's clear that the game exits: getting off the air takes a moment. There's no way back
		void stop();				// At exit

		// For N3DSOnline, from its thread: the notes are the same
		void setPages(const std::vector<std::vector<uint8_t>>& pages);		// They take turns, for as long as somebody's there
		bool takePage(Page& outPage);
		void onOnlinePage(uint64_t id, const std::vector<uint8_t>& data);

		std::vector<uint8_t> makeOnlineNote();
		void onOnlineNote(const Note& note);
		bool isInAHurry();				// Something is on its way, or just came
		bool isOnline();				// The chosen one is ONLINE

		std::vector<Friend> getFriends();
		uint64_t getTime();			// The time "mLastSeen" is in
		bool isOnAir();
		bool isUnavailable();		// Wireless is off, or doesn't work
		bool isWirelessStuck();		// Something else keeps it for itself, until the 3DS is restarted
		bool isRadioOn();
		uint32_t startRadio(uint32_t sharedMemorySize, bool (*isStillWanted)() = nullptr);		// Like udsInit (and ended by udsExit), but never waits for a system module that isn't running
		std::string getRadioReport();						// What the wireless did so far, in a few words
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
