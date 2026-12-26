/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a live race against a friend nearby, in the game: both start the same act, wait for each other, count down, and
*	run, with the other one as a ghost. See N3DSRace for the wireless part.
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
	namespace liverace
	{
		enum class Phase
		{
			NONE,
			CONNECTING,
			LOADING,
			WAITING,		// For the other one, and then the countdown
			RACING,
			FINISHED		// This player is there
		};

		// For the Sonic Gear
		struct View
		{
			Phase mPhase = Phase::NONE;
			std::string mName;				// The other one's
			uint16 mZoneAndAct = 0;
			uint8 mCharacter = 1;			// 1 Sonic, 2 Tails, 3 Knuckles; or one of a mod, see "extrachars"
			uint8 mOtherCharacter = 1;		// Never one of a mod: see the look
			Look mOtherLook;
			std::string mCharacterName;
			std::string mOtherCharacterName;
			uint32 mTime = 0;				// In frames
			uint32 mFinish = 0;				// 0 for not there yet
			uint32 mOtherFinish = 0;
			race::Outcome mOutcome = race::Outcome::NONE;
			std::vector<Vec2i> mWay;		// Where they went, in the level
			std::vector<Vec2i> mOtherWay;
		};
		const View& getView();

		// The one to race with, 1 to 3 or one of a mod
		uint8 getCharacter();
		void setCharacter(uint8 character);

		std::string getTimeText(uint32 frames);		// Like "1:23.45"

		void update(float timeElapsed);				// Each time something gets drawn, also outside of the game
		void onPostFrame();							// After each frame of the game
		void onGameStarts();						// Whatever it is: if it's not the race's act, that's it for the race
		void onGameLeft();							// Back to the menu
		void onActCompleted(uint8 zone, uint8 act);
		void render(Drawer& drawer, int width, int height);
		void leave();								// Back to the menu, once there is a result
		void cancel();								// By the player, at any time
		inline bool isActive()  { return getView().mPhase != Phase::NONE; }
		bool isInAct();								// So nothing else gets in the way there, like gifts
	}
}

#endif
