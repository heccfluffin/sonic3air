/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: agreeing on a race with a friend nearby. Both consoles only tell what they want in their notes (see N3DSFriends),
*	for as long as they want it, so it doesn't matter if some of these get lost. Once both agree, the one who invited opens the network
*	for the race and the other one joins (see N3DSRace). No 3DS code in here (see the host test); times are in milliseconds.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>


namespace n3ds
{
	namespace racetalk
	{
		// What's in the notes
		struct Sign
		{
			enum class Phase : uint8_t
			{
				NONE = 0,
				INVITE,
				ACCEPT,
				DECLINE,
				HOST,			// Only in the beacon of the race's own network: "I'm here, join me"
				_NUM
			};
			Phase mPhase = Phase::NONE;
			uint8_t mAct = 0;			// See "n3ds::chaos::getAct"
			uint32_t mNumber = 0;		// The invitation's, random
			uint64_t mTo = 0;
		};

		enum class State : uint8_t
		{
			IDLE = 0,
			INVITING,		// Waiting for an answer
			INVITED,		// It's this player's turn to answer
			JOINING,		// Said yes, now the other one's network has to show up
			READY_TO_HOST,
			READY_TO_JOIN
		};

		enum class News : uint8_t
		{
			NONE = 0,
			INVITED,
			DECLINED,
			NO_ANSWER,
			CANCELLED,		// The other one doesn't want to any more
			LOST			// Said yes, but the other console never showed up
		};

		class Talk
		{
		public:
			static const uint64_t INVITE_TIME = 150 * 1000;		// Long enough to meet someone who's only on the air every 2 minutes
			static const uint64_t JOIN_TIME = 45 * 1000;

		public:
			bool invite(uint64_t to, uint8_t act, uint32_t number, uint64_t now);
			bool accept(uint64_t now);
			void decline(uint64_t now);
			void cancel(uint64_t now);

			void onSign(uint64_t myId, uint64_t from, const Sign& sign, uint64_t now);
			void update(uint64_t now);
			Sign getSign(uint64_t now) const;

			inline State getState() const		{ return mState; }
			inline uint64_t getPartner() const	{ return mPartner; }
			inline uint8_t getAct() const		{ return mAct; }
			inline uint32_t getNumber() const	{ return mNumber; }
			int getSecondsLeft(uint64_t now) const;
			News takeNews();
			bool takeStart(bool& outIsHost, uint64_t now);		// Once both agreed: true one time, and then it's idle again

		private:
			void change(State state, uint64_t now)	{ mState = state; mSince = now; }

		private:
			State mState = State::IDLE;
			uint64_t mSince = 0;
			uint64_t mPartner = 0;
			uint8_t mAct = 0;
			uint32_t mNumber = 0;
			uint32_t mAnswered = 0;			// The last invitation that's done with, it can still be in the air for a while
			News mNews = News::NONE;
			Sign mLastSign;					// Stays for a moment after everything's over
			uint64_t mLastSignUntil = 0;
		};
	}
}

#endif
