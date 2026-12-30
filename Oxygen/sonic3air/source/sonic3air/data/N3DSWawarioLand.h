/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: whoever hides from Wawario in a bonus or special stage finds out that he knows the way there, too. And whoever he
*	catches there gets to see Wawario Land, for a while. Idea by heccfluffin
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
	namespace wawarioland
	{
		// ----- In a bonus stage or the Blue Spheres -----

		enum class Chase { GOES_ON, CAUGHT, GAVE_UP };
		void startChase(bool isBlueSpheres, bool isKick = false);		// The second one: he makes everything blue, and there's no way to dodge him
		Chase updateChase();			// Before each frame of the game
		void drawChase();				// After it
		bool updateCaught();			// After he's got them, false once it's time to go
		void renderChase(Drawer& drawer, int width, int height);		// On top of everything
		void stopChase(bool withMusic);
		void refusePause(bool inLand);	// START was pressed
		uint64 getSongBefore();			// The one he interrupted

		// ----- And his land, in a hallway without an end -----

		static const int LAND_TICKS = 50 * 60;
		void openLand();
		bool updateLand();				// False once they may leave
		void drawLand();
		void renderLand(Drawer& drawer, int width, int height, const std::string& from);
	}
}

#endif
