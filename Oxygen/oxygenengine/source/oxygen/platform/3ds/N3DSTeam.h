/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Team Challenge, an optional daily challenge for two. Two players pair up by local wireless (see
*	N3DSNearby) and get the same three big goals; what both do that day counts together. They don't stay connected: each plays
*	on their own, and they meet again to tell each other how far they got. Stored in "savedata/3ds_team.txt".
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChallenges.h"

#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace team
	{
		static const int NUM_GOALS = 3;
		static const uint32_t GOAL_XP = 100;			// For each goal, with a voucher (as much as for the Chaos Challenge)
		static const uint32_t ALL_GOALS_XP = 200;	// For all three on top, with a bonus box

		enum class GoalType : uint8_t
		{
			BADNIKS = 0,		// Destroy badniks
			MONITORS,			// Break monitors
			STEPS,				// Run Sonic's steps
			RINGS,				// Bring rings to the end of acts
			ACTS,				// Finish acts
			ACTS_NO_HIT,		// Finish acts without losing rings to a hit
			_NUM
		};

		struct Goal
		{
			GoalType mType = GoalType::BADNIKS;
			uint32_t mTarget = 0;		// For both together
			uint32_t mMine = 0;
			uint32_t mPartners = 0;		// As far as it came over from them
			bool mDone = false;
		};

		struct Data
		{
			uint32_t mDate = 0;				// YYYYMMDD of the team
			uint64_t mPartnerId = 0;		// 0 without a partner today
			std::string mPartnerName;
			Goal mGoals[NUM_GOALS];
			int mLastMeeting = 0;			// Minutes after midnight
			uint32_t mTeamsWon = 0;			// Days with all three goals reached, in total
		};

		const Data& get();			// Without a partner again once the day is over
		inline bool hasPartner()	{ return get().mPartnerId != 0; }
		void save();				// Writes the file if something changed; also called at exit

		// What each of the two has to do at least: a quarter of the target
		uint32_t getMinimumShare(const Goal& goal);
		bool areAllGoalsDone();

		// For the meeting: this player's side, and what came from the other one
		std::vector<uint8_t> makeMessage(uint64_t myId, const std::string& myName);
		enum class MeetingResult
		{
			PAIRED,				// A new team
			UPDATED,			// Met again
			OTHER_DATE,			// The consoles' clocks have different days
			HAS_PARTNER,		// One of the two is in another team today
			BROKEN				// Not a valid message
		};
		MeetingResult onMessage(uint64_t myId, uint64_t partnerId, const std::vector<uint8_t>& message, std::string& outName, int& outGoalsReached);

		// The progress also comes along with the notes friends nearby send all the time (see "N3DSFriends.h"), without a meeting
		uint8_t getDay();													// Of today's team, 0 without one
		uint16_t getProgress(int goal);
		bool onProgress(uint64_t partnerId, uint8_t day, const uint16_t* progress);		// True if a goal was reached with it
		bool takeNews(std::string& outName, std::string& outText);			// A goal reached while playing, to be shown once

		// The game tells the same as for the other daily challenges; true if a goal was reached just now
		bool onFrame(const challenges::Frame& frame);
		bool onActCompleted(const challenges::ActResult& result);

		std::string describe(const Goal& goal);		// Like "Destroy 150 badniks together"
		const char* getUnit(const Goal& goal);		// Like "badniks"
	}
}

#endif
