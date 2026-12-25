/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Team Challenge (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSTeam.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSJournal.h"
#include "oxygen/platform/3ds/N3DSNotificationLight.h"
#include "oxygen/platform/3ds/N3DSProfile.h"

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>


namespace n3ds
{
	namespace team
	{
		namespace
		{
			const char* FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_team.txt";
			const uint8_t MAGIC[4] = { 'S', '3', 'T', 'M' };
			const uint8_t VERSION = 1;
			const size_t MESSAGE_SIZE = 64;
			const uint32_t STEP_DISTANCE = journal::GAME_STEP_PIXELS * 256;		// One of Sonic's steps, in 1/256 pixels
			const uint32_t MAX_PROGRESS = 1000000;

			struct GoalInfo
			{
				uint32_t mTarget;
				const char* mUnit;
				const char* mText;
			};
			// About three acts for each of the two, if they share the work
			const GoalInfo GOALS[(int)GoalType::_NUM] =
			{
				{ 100,	"badniks",			"Destroy %u badniks" },
				{ 36,	"monitors",			"Break %u monitors" },
				{ 5000,	"steps",			"Run %u of Sonic's steps" },
				{ 450,	"rings",			"Bring %u rings to the end of acts" },
				{ 6,	"acts",				"Finish %u acts" },
				{ 3,	"acts, rings kept", "Finish %u acts without losing rings" },
			};

			Data gData;
			std::string gSavedText;
			bool gLoaded = false;
			bool gDirty = false;
			uint32_t gStepDistance = 0;
			uint64_t gNextDayCheck = 0;
			uint64_t gNextSave = 0;
			std::vector<std::string> gNews;

			void put32(uint8_t* data, uint32_t value)	{ for (int k = 0; k < 4; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			void put64(uint8_t* data, uint64_t value)	{ for (int k = 0; k < 8; ++k) data[k] = (uint8_t)(value >> (k * 8)); }
			uint32_t get32(const uint8_t* data)			{ uint32_t value = 0; for (int k = 0; k < 4; ++k) value |= (uint32_t)data[k] << (k * 8); return value; }
			uint64_t get64(const uint8_t* data)			{ uint64_t value = 0; for (int k = 0; k < 8; ++k) value |= (uint64_t)data[k] << (k * 8); return value; }

			uint32_t today()
			{
				const n3ds::profile::LocalTime now = n3ds::profile::getLocalTime();
				return (uint32_t)(now.mYear * 10000 + now.mMonth * 100 + now.mDay);
			}

			// No line breaks or other control characters: names come from another console, and go into the file
			std::string cleanName(const std::string& name)
			{
				std::string result;
				for (const char ch : name.substr(0, 31))
				{
					if ((uint8_t)ch >= 0x20 && ch != 0x7f)
						result += ch;
				}
				return result.empty() ? std::string("A player") : result;
			}

			std::string toText(const Data& data)
			{
				char text[128];
				snprintf(text, sizeof(text), "date=%u\npartner=%016llx\nmeeting=%d\nteams_won=%u\n", (unsigned)data.mDate, (unsigned long long)data.mPartnerId, data.mLastMeeting, (unsigned)data.mTeamsWon);
				std::string result = text;
				if (data.mPartnerId != 0)
				{
					result += "name=" + data.mPartnerName + "\n";
					for (const Goal& goal : data.mGoals)
					{
						snprintf(text, sizeof(text), "goal=%d %u %u %d\n", (int)goal.mType, (unsigned)goal.mMine, (unsigned)goal.mPartners, goal.mDone ? 1 : 0);
						result += text;
					}
				}
				return result;
			}

			void clearTeam()
			{
				const uint32_t teamsWon = gData.mTeamsWon;
				gData = Data();
				gData.mTeamsWon = teamsWon;
				gData.mDate = today();
				gStepDistance = 0;
			}

			void load()
			{
				if (gLoaded)
					return;
				gLoaded = true;

				FILE* file = fopen(FILE_PATH, "r");
				if (nullptr != file)
				{
					char line[128];
					int numGoals = 0;
					while (nullptr != fgets(line, sizeof(line), file))
					{
						unsigned int value = 0, mine = 0, partners = 0;
						unsigned long long id = 0;
						int type = 0, done = 0;
						if (sscanf(line, "date=%u", &value) == 1)				gData.mDate = value;
						else if (sscanf(line, "partner=%llx", &id) == 1)		gData.mPartnerId = id;
						else if (sscanf(line, "meeting=%d", &type) == 1)		gData.mLastMeeting = std::max(std::min(type, 24 * 60 - 1), 0);
						else if (sscanf(line, "teams_won=%u", &value) == 1)		gData.mTeamsWon = value;
						else if (strncmp(line, "name=", 5) == 0)				gData.mPartnerName = cleanName(std::string(line + 5));
						else if (sscanf(line, "goal=%d %u %u %d", &type, &mine, &partners, &done) == 4 && numGoals < NUM_GOALS && type >= 0 && type < (int)GoalType::_NUM)
						{
							Goal& goal = gData.mGoals[numGoals++];
							goal.mType = (GoalType)type;
							goal.mTarget = GOALS[type].mTarget;
							goal.mMine = std::min<uint32_t>(mine, MAX_PROGRESS);
							goal.mPartners = std::min<uint32_t>(partners, MAX_PROGRESS);
							goal.mDone = (done != 0);
						}
					}
					fclose(file);
					if (gData.mPartnerId != 0 && numGoals < NUM_GOALS)
						clearTeam();
				}
				gSavedText = toText(gData);
			}

			void checkDay()
			{
				if (gData.mDate != today())
					clearTeam();
			}

			// The same goals for both: from the day and the two IDs, whichever way round
			void chooseGoals(uint64_t myId, uint64_t partnerId)
			{
				const uint64_t both = myId ^ partnerId;
				uint32_t random = (gData.mDate * 2654435761u) ^ (uint32_t)both ^ (uint32_t)(both >> 32) ^ 0x5eadbea7u;
				int types[(int)GoalType::_NUM];
				for (int k = 0; k < (int)GoalType::_NUM; ++k)
					types[k] = k;
				for (int k = 0; k < NUM_GOALS; ++k)
				{
					random = random * 1103515245u + 12345u;
					std::swap(types[k], types[k + (int)((random >> 8) % (uint32_t)((int)GoalType::_NUM - k))]);
					Goal& goal = gData.mGoals[k];
					goal = Goal();
					goal.mType = (GoalType)types[k];
					goal.mTarget = GOALS[types[k]].mTarget;
				}
			}

			// Checks all goals, and gives the rewards for the ones reached now
			int checkGoals()
			{
				if (gData.mPartnerId == 0)
					return 0;
				int reached = 0;
				for (Goal& goal : gData.mGoals)
				{
					const uint32_t share = getMinimumShare(goal);
					if (goal.mDone || goal.mMine + goal.mPartners < goal.mTarget || goal.mMine < share || goal.mPartners < share)
						continue;
					goal.mDone = true;
					++reached;
					char news[96];
					snprintf(news, sizeof(news), "and you did it: %u %s! +%u XP", (unsigned)goal.mTarget, GOALS[(int)goal.mType].mUnit, (unsigned)GOAL_XP);
					gNews.push_back(news);
					challenges::addXp(GOAL_XP);
					journal::addVouchers(1);
					RMX_LOG_INFO("Team challenge: reached \"" << describe(goal) << "\" with " << gData.mPartnerName);
				}
				if (reached > 0)
				{
					if (areAllGoalsDone())
					{
						++gData.mTeamsWon;
						challenges::addXp(ALL_GOALS_XP);
						journal::addBonusBox();
						gNews.push_back("and you reached ALL goals! Bonus box!");
						RMX_LOG_INFO("Team challenge: all goals reached");
					}
					n3ds::notificationlight::pulse(n3ds::notificationlight::Color::RED);
					save();
				}
				return reached;
			}

			void add(GoalType type, uint32_t count)
			{
				for (Goal& goal : gData.mGoals)
				{
					if (goal.mType == type && count > 0)
					{
						goal.mMine = std::min(goal.mMine + count, MAX_PROGRESS);
						gDirty = true;
					}
				}
			}
		}

		const Data& get()
		{
			load();
			checkDay();
			return gData;
		}

		void save()
		{
			if (!gLoaded)
				return;
			gDirty = false;
			gNextSave = 0;
			const std::string text = toText(gData);
			if (text == gSavedText)
				return;
			gSavedText = text;
			n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
			{
				if (!success)
					RMX_LOG_INFO("Team challenge: could not save " << FILE_PATH);
			});
		}

		uint32_t getMinimumShare(const Goal& goal)
		{
			return (goal.mTarget + 3) / 4;
		}

		bool areAllGoalsDone()
		{
			if (gData.mPartnerId == 0)
				return false;
			for (const Goal& goal : gData.mGoals)
			{
				if (!goal.mDone)
					return false;
			}
			return true;
		}

		std::vector<uint8_t> makeMessage(uint64_t myId, const std::string& myName)
		{
			// 0 magic, 4 version, 8 date, 12 progress of the three goals, 24 this side's partner (0 for none), 32 name (up to 31 bytes)
			load();
			checkDay();
			std::vector<uint8_t> message(MESSAGE_SIZE, 0);
			memcpy(&message[0], MAGIC, 4);
			message[4] = VERSION;
			put32(&message[8], gData.mDate);
			for (int k = 0; k < NUM_GOALS; ++k)
				put32(&message[12 + k * 4], gData.mGoals[k].mMine);
			put64(&message[24], gData.mPartnerId);
			const std::string name = cleanName(myName);
			memcpy(&message[32], name.data(), std::min<size_t>(name.size(), 31));
			(void)myId;
			return message;
		}

		MeetingResult onMessage(uint64_t myId, uint64_t partnerId, const std::vector<uint8_t>& message, std::string& outName, int& outGoalsReached)
		{
			outGoalsReached = 0;
			if (message.size() != MESSAGE_SIZE || memcmp(&message[0], MAGIC, 4) != 0 || message[4] != VERSION || partnerId == 0 || partnerId == myId)
				return MeetingResult::BROKEN;
			char name[32] = { 0 };
			memcpy(name, &message[32], 31);
			outName = cleanName(name);

			load();
			checkDay();
			if (get32(&message[8]) != gData.mDate)
				return MeetingResult::OTHER_DATE;
			const uint64_t theirPartner = get64(&message[24]);
			if ((theirPartner != 0 && theirPartner != myId) || (gData.mPartnerId != 0 && gData.mPartnerId != partnerId))
				return MeetingResult::HAS_PARTNER;

			const bool isNew = (gData.mPartnerId == 0);
			if (isNew)
			{
				gData.mPartnerId = partnerId;
				chooseGoals(myId, partnerId);
				gStepDistance = 0;
			}
			gData.mPartnerName = outName;
			const n3ds::profile::LocalTime now = n3ds::profile::getLocalTime();
			gData.mLastMeeting = now.mHour * 60 + now.mMinute;
			if (theirPartner == myId)
			{
				// Their progress only counts once they're in the team too; it never goes back
				for (int k = 0; k < NUM_GOALS; ++k)
					gData.mGoals[k].mPartners = std::max(gData.mGoals[k].mPartners, std::min(get32(&message[12 + k * 4]), MAX_PROGRESS));
			}
			outGoalsReached = checkGoals();
			gNews.clear();			// The menu shows it by itself
			save();
			RMX_LOG_INFO("Team challenge: " << (isNew ? "teamed up with " : "met ") << gData.mPartnerName);
			return isNew ? MeetingResult::PAIRED : MeetingResult::UPDATED;
		}

		uint8_t getDay()
		{
			return (get().mPartnerId == 0) ? 0 : (uint8_t)(gData.mDate % 100);
		}

		uint16_t getProgress(int goal)
		{
			return (get().mPartnerId == 0) ? 0 : (uint16_t)std::min<uint32_t>(gData.mGoals[goal].mMine, 0xffff);
		}

		bool onProgress(uint64_t partnerId, uint8_t day, const uint16_t* progress)
		{
			if (day == 0 || partnerId == 0 || day != getDay() || partnerId != gData.mPartnerId)
				return false;
			bool changed = false;
			for (int k = 0; k < NUM_GOALS; ++k)
			{
				// Never back: a note can be older than the last meeting
				if (progress[k] > gData.mGoals[k].mPartners)
				{
					gData.mGoals[k].mPartners = progress[k];
					changed = true;
				}
			}
			if (!changed)
				return false;
			const n3ds::profile::LocalTime now = n3ds::profile::getLocalTime();
			gData.mLastMeeting = now.mHour * 60 + now.mMinute;
			gDirty = true;			// Saved with the next progress, or at exit
			return checkGoals() > 0;
		}

		bool takeNews(std::string& outName, std::string& outText)
		{
			if (gNews.empty())
				return false;
			outName = gData.mPartnerName;
			outText = gNews.front();
			gNews.erase(gNews.begin());
			return true;
		}

		bool onFrame(const challenges::Frame& frame)
		{
			load();
			const uint64_t now = svcGetSystemTick();
			if (now >= gNextDayCheck)
			{
				gNextDayCheck = now + 2 * (uint64_t)SYSCLOCK_ARM11;
				checkDay();
			}
			if (gData.mPartnerId == 0)
				return false;

			add(GoalType::BADNIKS, frame.mBadniksDestroyed);
			add(GoalType::MONITORS, frame.mMonitorsBroken);
			gStepDistance += frame.mGroundSubpixels;
			if (gStepDistance >= STEP_DISTANCE)
			{
				add(GoalType::STEPS, gStepDistance / STEP_DISTANCE);
				gStepDistance %= STEP_DISTANCE;
			}

			// Progress is saved now and then, like the other daily challenges'
			const bool reached = (gDirty && checkGoals() > 0);
			if (gDirty && gNextSave == 0)
				gNextSave = now + 30 * (uint64_t)SYSCLOCK_ARM11;
			if (gDirty && now >= gNextSave)
				save();
			return reached;
		}

		bool onActCompleted(const challenges::ActResult& result)
		{
			load();
			checkDay();
			if (gData.mPartnerId == 0)
				return false;
			add(GoalType::RINGS, result.mRings);
			add(GoalType::ACTS, 1);
			if (!result.mWasHit)
				add(GoalType::ACTS_NO_HIT, 1);
			const bool reached = (checkGoals() > 0);
			save();
			return reached;
		}

		std::string describe(const Goal& goal)
		{
			char text[96];
			snprintf(text, sizeof(text), GOALS[(int)goal.mType].mText, (unsigned)goal.mTarget);
			return std::string(text) + " together";
		}

		const char* getUnit(const Goal& goal)
		{
			return GOALS[(int)goal.mType].mUnit;
		}
	}
}

#endif
