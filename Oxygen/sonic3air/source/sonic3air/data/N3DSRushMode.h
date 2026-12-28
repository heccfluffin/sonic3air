/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Ring Rush while it's being played. Three golden acts full of rings, against the clock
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
	namespace rushmode
	{
		void prepare(uint8 characters);		// A new one comes with the next act that gets started
		uint16 getStartZoneAct();			// That's the one
		void onGameStarts();				// Whatever starts: either the rush goes on with it, or it's over
		bool isRunning();					// Until the menu comes back
		bool isInVault();

		// Before each frame of the game; "allowed" while the game is still in the mode it was started in
		void onControls(bool allowed);
		void onPostFrame();					// After it: draws the rings
		bool onActCompleted();				// True if that was in a rush: nothing else counts it then

		// Over the game's picture, and the results; "playing" is false while paused or in a menu
		void render(Drawer& drawer, int width, int height, bool playing);
	}
}

#endif
