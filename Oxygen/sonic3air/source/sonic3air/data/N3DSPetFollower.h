/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the pet comes along in the acts, right behind the character, and helps a little once it knows how
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace petfollower
	{
		void onControls(bool allowed, bool helps);		// Before each new frame of the game. "helps" is whether it may bring rings
		void onPostFrame();								// After it: draws

		// For others who help. Badniks are known by their address in the game's memory
		bool isBadnik(uint32 address);
		uint32 findBadnik(const Vec2f& position, float reach);		// The closest one, or 0
		void bop(uint32 address);
	}
}

#endif
