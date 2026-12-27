/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the "& Knuckles" prank. One comes along, more and more of them fill the act, and then the real one from the
*	Hidden Palace wants a fight, with all of his moves (see boss_hpz_knuckles.lemon). He doesn't take any rings, though
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace knucklesshow
	{
		static const int LONGEST = 85 * 60;		// Frames

		void start(const std::string& from);	// "from" is for the popups
		bool update();							// Before each new frame of the game, while the character is alive. False once it's over
		void draw();							// After it
		void clear();
		bool hasOwnMusic();						// It isn't the fight of the act then
	}
}

#endif
