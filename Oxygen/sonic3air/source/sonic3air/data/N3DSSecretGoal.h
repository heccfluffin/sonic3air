/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Secret Goal. A goal is hidden somewhere in an act, and nothing but a blurry photo of the place and a detector
*	help to find it. Three acts alone, or one after the other in co-op (heccfluffin's idea)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace secretgoal
	{
		// Alone
		void prepare(uint8 characters);		// A new hunt comes with the next act that gets started
		uint16 getStartZoneAct();
		void onGameStarts();				// Whatever starts: either the hunt goes on with it, or it's over
		void onReturnToMenu();
		bool isRunning();					// Until the menu comes back
		void onControls(bool allowed);		// Before each frame of the game; "allowed" while the game is still in the mode it was started in
		void onPostFrame();					// After it, also in co-op
		bool onActCompleted();				// True if that was in a hunt: nothing else counts it then
		void render(Drawer& drawer, int width, int height, bool playing);

		// In co-op: the same goal for both, whoever finds it finds it for both
		uint16 chooseTogether(uint32 random);			// Returns zone and act
		void startTogether();
		void updateTogether(int frames);				// Before each frame of the game, with the time that's the same for both
		void setOther(const Vec2i& position);			// For their part of the display
		bool isFound();
		void onOtherFound();
		bool isShowOver();
		void renderTogether(Drawer& drawer, int width, int height);
		void endTogether();
	}
}

#endif
