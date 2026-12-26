/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the passerby log (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSPassersby.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFriends.h"

#include <3ds.h>
#include <inttypes.h>
#include <stdio.h>
#include <algorithm>


namespace n3ds
{
	namespace passersby
	{
		namespace
		{
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_passersby.txt";
			const char* const FIRST_LINE = "passersby 1";
			const uint32_t DAY = 24 * 60;

			Log gLog;
			bool gLoaded = false;
			float gSaveIn = 0.0f;		// 0 for nothing to save

			uint32_t getMinutes()
			{
				return (uint32_t)(osGetTime() / 60000);
			}

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;
				FILE* file = fopen(FILE_PATH, "rb");
				if (nullptr == file)
					return;
				std::string text(64 * 1024, 0);
				text.resize(fread(&text[0], 1, text.size(), file));
				fclose(file);
				gLog.fromText(text);
			}
		}

		Person* Log::access(uint64_t id)
		{
			for (Person& person : mPeople)
			{
				if (person.mId == id)
					return &person;
			}
			return nullptr;
		}

		const Person* Log::find(uint64_t id) const
		{
			return const_cast<Log*>(this)->access(id);
		}

		Meeting Log::onSeen(const friends::Note& note, uint32_t now)
		{
			if (note.mId == 0)
				return Meeting::NONE;
			Meeting meeting = Meeting::NONE;
			Person* person = access(note.mId);
			if (nullptr == person)
			{
				if (mPeople.size() >= MAX_PEOPLE)
				{
					// Of the older half, the one met least
					const auto first = mPeople.begin() + mPeople.size() / 2;
					mPeople.erase(std::min_element(first, mPeople.end(), [](const Person& a, const Person& b) { return (a.mMeetings != b.mMeetings) ? (a.mMeetings < b.mMeetings) : (a.mLastMet < b.mLastMet); }));
				}
				Person newPerson;
				newPerson.mId = note.mId;
				newPerson.mFirstMet = now;
				newPerson.mCharacters = note.mCharacters;
				newPerson.mLook = note.mLook;
				mPeople.insert(mPeople.begin(), newPerson);
				person = &mPeople.front();
				meeting = Meeting::FIRST;
			}
			else if (now >= person->mLastSeen + MEETING_PAUSE || now + DAY < person->mLastSeen)		// Or the clock was changed
			{
				std::rotate(mPeople.begin(), mPeople.begin() + (person - mPeople.data()), mPeople.begin() + (person - mPeople.data()) + 1);
				person = &mPeople.front();
				meeting = Meeting::AGAIN;
			}
			if (meeting != Meeting::NONE)
			{
				person->mLastMet = person->mLastSeen = now;
				person->mMeetings = (uint16_t)std::min(person->mMeetings + 1, 9999);
				mChanged = true;
			}
			else if (now >= person->mLastSeen + 10)
			{
				person->mLastSeen = now;		// Not with each note, that would be a lot of saving
				mChanged = true;
			}
			else
			{
				// It's saved along with the next change
				person->mLastSeen = std::max(person->mLastSeen, now);
			}

			const bool complete = (note.mActivity != friends::Activity::SWAPPING_GHOSTS && note.mActivity != friends::Activity::FINDING_TEAM && note.mActivity != friends::Activity::RACING);
			const uint16_t medalLevel = complete ? std::max(note.mMedalLevel, person->mMedalLevel) : person->mMedalLevel;
			const uint8_t characters = complete ? note.mCharacters : person->mCharacters;
			const Look& look = complete ? note.mLook : person->mLook;
			if (person->mName != note.mName || person->mMedalLevel != medalLevel || person->mCharacters != characters || person->mLook != look)
			{
				person->mName = note.mName;
				person->mMedalLevel = medalLevel;
				person->mCharacters = characters;
				person->mLook = look;
				mChanged = true;
			}
			return meeting;
		}

		void Log::onEvent(uint64_t id, Event event)
		{
			Person* person = access(id);
			if (nullptr == person)
				return;
			uint16_t* const COUNTERS[] = { &person->mGiftsSent, &person->mGiftsGot, &person->mPranksSent, &person->mPranksGot, &person->mRacesWon, &person->mRacesLost, &person->mRacesDrawn };
			uint16_t& counter = *COUNTERS[(size_t)event];
			counter = (uint16_t)std::min(counter + 1, 9999);
			mChanged = true;
		}

		std::string Log::toText() const
		{
			std::string text = std::string(FIRST_LINE) + "\n";
			for (const Person& person : mPeople)
			{
				char line[200];
				snprintf(line, sizeof(line), "%016" PRIx64 " %u %u %u %u %u %u %u %u %u %u %u %u %u ", person.mId, (unsigned)person.mCharacters, (unsigned)person.mFirstMet, (unsigned)person.mLastMet, (unsigned)person.mLastSeen,
						 (unsigned)person.mMeetings, (unsigned)person.mMedalLevel, (unsigned)person.mGiftsSent, (unsigned)person.mGiftsGot, (unsigned)person.mPranksSent, (unsigned)person.mPranksGot,
						 (unsigned)person.mRacesWon, (unsigned)person.mRacesLost, (unsigned)person.mRacesDrawn);
				text += line + person.mName + "\n";		// The name goes last, it can have spaces
				if (person.mLook.isSet())
				{
					// Builds before b134 don't know these lines and leave them out
					snprintf(line, sizeof(line), "look %06x %u %u %u ", (unsigned)person.mLook.mHash, (unsigned)person.mLook.mColors[0], (unsigned)person.mLook.mColors[1], (unsigned)person.mLook.mColors[2]);
					text += line + person.mLook.mName + "\n";
				}
			}
			return text;
		}

		void Log::fromText(const std::string& text)
		{
			mPeople.clear();
			mChanged = false;
			size_t position = text.find('\n');
			if (position == std::string::npos || text.compare(0, std::char_traits<char>::length(FIRST_LINE), FIRST_LINE) != 0)
				return;
			++position;
			bool lookFollows = false;
			while (position < text.size() && (mPeople.size() < MAX_PEOPLE || lookFollows))
			{
				const size_t end = text.find('\n', position);
				if (end == std::string::npos)
					break;			// Cut off
				std::string line = text.substr(position, end - position);
				position = end + 1;
				if (!line.empty() && line.back() == '\r')
					line.pop_back();

				int nameStart = 0;
				if (line.compare(0, 5, "look ") == 0)
				{
					// Of the one in the line before
					unsigned hash = 0;
					unsigned colors[3] = { 0 };
					if (lookFollows && sscanf(line.c_str() + 5, "%x %u %u %u%n", &hash, &colors[0], &colors[1], &colors[2], &nameStart) == 4 && colors[0] > 0 && colors[0] <= 0xffff && colors[1] <= 0xffff && colors[2] <= 0xffff)
					{
						Look& look = mPeople.back().mLook;
						look.mHash = hash & 0xffffff;
						for (int k = 0; k < 3; ++k)
							look.mColors[k] = (uint16_t)colors[k];
						if (line.size() > (size_t)nameStart + 6)
							look.setName(line.substr((size_t)nameStart + 6));
					}
					lookFollows = false;
					continue;
				}
				lookFollows = false;
				if (mPeople.size() >= MAX_PEOPLE)
					break;

				Person person;
				unsigned values[13];
				if (sscanf(line.c_str(), "%" SCNx64 " %u %u %u %u %u %u %u %u %u %u %u %u %u%n", &person.mId, &values[0], &values[1], &values[2], &values[3], &values[4], &values[5], &values[6], &values[7], &values[8],
						   &values[9], &values[10], &values[11], &values[12], &nameStart) != 14 || nameStart <= 0 || (size_t)nameStart + 1 >= line.size() || person.mId == 0 || nullptr != access(person.mId))
					continue;
				person.mName = line.substr((size_t)nameStart + 1, 31);
				person.mCharacters = (uint8_t)values[0];
				person.mFirstMet = values[1];
				person.mLastMet = values[2];
				person.mLastSeen = values[3];
				uint16_t* const COUNTERS[] = { &person.mMeetings, &person.mMedalLevel, &person.mGiftsSent, &person.mGiftsGot, &person.mPranksSent, &person.mPranksGot, &person.mRacesWon, &person.mRacesLost, &person.mRacesDrawn };
				for (size_t k = 0; k < 9; ++k)
					*COUNTERS[k] = (uint16_t)std::min(values[4 + k], 9999u);
				person.mMeetings = std::max<uint16_t>(person.mMeetings, 1);
				mPeople.push_back(person);
				lookFollows = true;
			}
		}

		bool Log::takeChanged()
		{
			const bool changed = mChanged;
			mChanged = false;
			return changed;
		}


		std::string describeDate(uint32_t minutes)
		{
			// Days since 1900, as the 3DS counts them; first to days since March 1st of the year 0, so leap days come last in a year
			static const char* const MONTHS[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
			const uint32_t days = minutes / DAY + 693901;
			const uint32_t era = days / 146097;
			const uint32_t dayOfEra = days % 146097;
			const uint32_t yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
			const uint32_t dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
			const uint32_t shifted = (5 * dayOfYear + 2) / 153;
			const uint32_t day = dayOfYear - (153 * shifted + 2) / 5 + 1;
			const uint32_t month = (shifted < 10) ? (shifted + 2) : (shifted - 10);		// From 0
			const uint32_t year = yearOfEra + era * 400 + ((month <= 1) ? 1 : 0);
			return std::string(MONTHS[month]) + " " + std::to_string(day) + ", " + std::to_string(year);
		}

		const Log& get()
		{
			load();
			return gLog;
		}

		Meeting onSeen(const friends::Note& note)
		{
			load();
			return gLog.onSeen(note, getMinutes());
		}

		void onEvent(uint64_t id, Event event)
		{
			load();
			gLog.onEvent(id, event);
		}

		void update(float timeElapsed)
		{
			if (!gLoaded)
				return;
			if (gLog.takeChanged() && gSaveIn <= 0.0f)
				gSaveIn = 3.0f;
			if (gSaveIn <= 0.0f)
				return;
			gSaveIn -= timeElapsed;
			if (gSaveIn <= 0.0f)
			{
				gSaveIn = 1.0f;		// Still to be saved
				save();
			}
		}

		void save()
		{
			const bool changed = gLog.takeChanged() || gSaveIn > 0.0f;
			gSaveIn = 0.0f;
			if (!gLoaded || !changed)
				return;
			const std::string text = gLog.toText();
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("Passersby: could not save " << FILE_PATH);
			});
		}
	}
}

#endif
