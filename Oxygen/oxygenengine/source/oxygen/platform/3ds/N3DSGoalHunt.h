/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Secret Goal, a hunt for a goal that is hidden somewhere in an act: where it can be, clues, stars and the record. What it looks
*	like is in N3DSSecretGoal
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <stdint.h>
#include <string>


namespace n3ds
{
	namespace goalhunt
	{
		static const int NUM_ROUNDS = 3;				// Acts in a row
		static const int MOVE_FRAMES = 150 * 60;		// Then the goal gets bored and goes elsewhere. So it's never stuck where somebody can't get to
		static const int CLUE_FRAMES = 22 * 60;			// The photo gets clearer that often, by itself
		static const int NUM_CLUES = 5;					// How clear it can be: 0 for hardly anything
		static const int REVEAL_DISTANCE = 120;			// From there on, the goal shows itself
		static const uint32_t PAID_HUNTS = 3;			// A day

		enum Who : uint8_t { ANYONE_ELSE = 1, KNUCKLES = 2, BOTH = 3 };		// Who gets there
		struct Spot
		{
			uint16_t mX = 0;
			uint16_t mY = 0;			// Of the ground there
			uint8_t mWho = BOTH;
		};
		struct Act
		{
			uint8_t mZone = 0;
			uint8_t mAct = 0;
			uint16_t mEndX = 0;			// It's never further than that
			const Spot* mSpots = nullptr;
			int mNumSpots = 0;
		};
		int getNumActs();
		const Act& getAct(int index);

		struct Plan
		{
			int mActs[NUM_ROUNDS] = { 0, 1, 2 };		// Three different zones
			uint32_t mSeed = 1;
		};
		Plan makePlan(uint32_t random);

		// Where it is after it has moved that often: never the same place again before it has been everywhere. "who" are all who have to get there
		const Spot& getSpot(int act, uint32_t seed, int moves, uint8_t who, int part = -1);		// With 0 to 2, the first one is close to the start, in the middle or far away
		int getPart(uint32_t planSeed, int round);			// One of each in the three rounds, in any order

		// How close it is
		enum class Heat : uint8_t { FREEZING = 0, COLD, WARM, HOT, BURNING };
		Heat getHeat(float distance);
		float getWarmth(float distance);				// From 0 to 1, for a thermometer
		int getBeepPause(float distance);				// Frames from one beep of the detector to the next one, 0 for none

		int getPhotoBlock(int clue);					// How many pixels are one in the photo
		int getStars(int frames);						// 1 to 3 for a goal
		uint32_t getRings(int stars);

		// What's saved
		struct Record
		{
			uint32_t mFound = 0;						// Goals
			uint32_t mHunts = 0;						// All three found
			uint32_t mBest = 0;							// Frames for all three, 0 for never
			uint32_t mMostStars = 0;
			uint32_t mTogether = 0;						// Goals found in co-op
			uint32_t mDate = 0;							// Of the last one that was paid
			uint32_t mPaid = 0;							// On that day

			std::string toText() const;
			void fromText(const std::string& text);
			bool onHunt(uint32_t date, int found, int stars, uint32_t frames);		// Returns if there are rings for it. "frames" only counts if all were found
		};
		const Record& getRecord();
		uint32_t onHunt(int found, int stars, uint32_t frames, uint32_t rings);		// Saves it and returns how many rings went to the Ring Bank
		void onFoundTogether();
	}
}

#endif
