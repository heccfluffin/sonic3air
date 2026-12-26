/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the passerby log. Everyone met over local wireless (see N3DSFriends), since when, how often, and what was going
*	on between them and this player. It stays on this console's SD card.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace friends { struct Note; }

	namespace passersby
	{
		struct Person
		{
			uint64_t mId = 0;
			std::string mName;
			uint8_t mCharacters = 0;		// As in the notes
			Look mLook;						// The same
			uint32_t mFirstMet = 0;			// In minutes, of the 3DS's clock
			uint32_t mLastMet = 0;			// When the last meeting started
			uint32_t mLastSeen = 0;
			uint16_t mMeetings = 0;
			uint16_t mMedalLevel = 0;
			uint16_t mGiftsSent = 0;
			uint16_t mGiftsGot = 0;
			uint16_t mPranksSent = 0;
			uint16_t mPranksGot = 0;
			uint16_t mRacesWon = 0;			// By this player
			uint16_t mRacesLost = 0;
			uint16_t mRacesDrawn = 0;
		};

		enum class Event : uint8_t { GIFT_SENT, GIFT_GOT, PRANK_SENT, PRANK_GOT, RACE_WON, RACE_LOST, RACE_DRAWN };
		enum class Meeting : uint8_t
		{
			NONE,			// Still the same one
			AGAIN,
			FIRST			// Never seen before
		};

		class Log
		{
		public:
			static const size_t MAX_PEOPLE = 100;			// Then those met least and longest ago make room
			static const uint32_t MEETING_PAUSE = 60;		// Gone for this long (in minutes), it's a new meeting

		public:
			Meeting onSeen(const friends::Note& note, uint32_t now);
			void onEvent(uint64_t id, Event event);
			const Person* find(uint64_t id) const;
			inline const std::vector<Person>& getPeople() const  { return mPeople; }		// The one met last comes first

			std::string toText() const;
			void fromText(const std::string& text);		// Skips what it can't read

			bool takeChanged();			// Something worth saving

		private:
			Person* access(uint64_t id);

		private:
			std::vector<Person> mPeople;
			bool mChanged = false;
		};

		std::string describeDate(uint32_t minutes);			// Like "Dec 24, 2026"

		// The one on the SD card; loaded with the first use, and saved in the background a moment after a change
		const Log& get();
		Meeting onSeen(const friends::Note& note);
		void onEvent(uint64_t id, Event event);
		void update(float timeElapsed);
		void save();		// Right now, if something changed (at exit)
	}
}

#endif
