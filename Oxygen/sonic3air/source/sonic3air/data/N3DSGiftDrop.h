/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: gifts from friends nearby. Tails flies by in the Tornado and drops them on a parachute, and they float right to
*	the character: that doesn't depend on the ground, so it works in the levels of mods as well.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace giftdrop
	{
		static const uint8 SURPRISE = 100;					// Not a gift: a prank that looks like one
		void add(uint8 gift, const std::string& from);		// See n3ds::friends::Gift, or SURPRISE; waits for a good moment in the next act
		void onControls(bool allowed);						// Before each new frame of the game
		void onPostFrame();									// After it: draws
		void preparePlane();								// For others who'd like a lift
		void drawPlane(const Vec2i& position, int age);		// On the screen
		bool isWaiting();									// There's one that didn't get to the player yet
	}
}

#endif
