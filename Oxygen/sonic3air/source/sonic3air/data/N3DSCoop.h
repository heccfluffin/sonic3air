/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: co-op, the part that keeps two worlds the same. Each console plays its own game, and the game numbers all rings and
*	objects of an act: "ring 37 is gone" is all the other one has to know. The connection and everything around it is in N3DSLiveRace.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>

#include "oxygen/platform/3ds/N3DSRace.h"


class Drawer;


namespace n3ds
{
	namespace coop
	{
		static const uint8 INVITE_FLAG = 0x80;			// In an invitation's act: it's for co-op, not for a race
		static const uint16 FIRST_BUILD = 153;			// Builds before this one wouldn't know what to do with it

		// What can be played together: the game's acts, and those of the Act Machine
		int getNumChoices();
		bool isZoneChoice(int choice);					// Both acts, with a boss at the end
		bool isMadeChoice(int choice);
		bool isGoalChoice(int choice);					// A hidden goal to find, see "secretgoal"
		std::string getChoiceText(int choice);

		void begin(int choice, uint32 number);			// The invitation's number: both make the same acts out of it
		uint16 chooseAct(uint32 round);					// Returns zone and act
		void install();									// Once the game has started, but before the act gets loaded: a new game clears away all made acts
		void end();
		bool isRunning();
		bool isMadeAct();
		const std::string& getActName();				// Of a made act; otherwise empty

		void onControls();								// Before each frame of the game
		bool isAtGoal();								// Of a made act
		bool isCelebrationOver();

		void onStarted();								// The act's first frame
		bool isArriving();								// Somebody still brings the character
		void onReady(race::Session& session);			// The act is loaded, and stands still until "go"
		void onFrame(race::Session& session, bool levelRunning);		// After each frame of the game
		void onOtherFrame(uint32 number);				// Of the other one's frames, the one that's shown now
		bool hasHiddenGoal();							// Found for both at the same time
		void onOtherPosition(const Vec2i& position);
		void onFrameDrawn();
		void render(Drawer& drawer, int width, int height);

		// What there is to tell the player
		enum class News { NONE, STAR_POST, LOST_TRY, OTHER_ACT, BOSS, BOSS_DOWN };
		News takeNews();

		struct Score
		{
			uint32 mRings = 0;
			uint32 mOtherRings = 0;
			uint32 mBadniks = 0;
			uint32 mOtherBadniks = 0;
			uint32 mBossHits = 0;
			uint32 mOtherBossHits = 0;
		};
		const Score& getScore();

		// To the star post the other one has reached
		bool isPastTheirPost(const race::Session& session);		// By another way, maybe
		bool canCatchUp(const race::Session& session);
		void catchUp(const race::Session& session);
	}
}

#endif
