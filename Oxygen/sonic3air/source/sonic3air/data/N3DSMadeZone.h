/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts (see N3DSMadeAct) while they're being played. The game loads one instead of the zone's own act,
*	the same way as those of a mod.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace madezone
	{
		bool install(int theme, uint32 seed);	// Before the act gets loaded. False if it can't be built (not the right ROM)
		bool installPrison(int prison, uint32 seed, int theme = -1);	// See "madeact::Prison"; in any zone
		bool holdInPrison();							// Before each frame, after "update". True if the character had to be moved
		void leavePrison();								// Back to the act that was there before, if there was one
		int getGround(int x);
		void moveGate(int x);							// The way out, always a bit further
		void remove();
		bool isInstalled();
		uint16 getZoneAct();
		const std::string& getName();

		void onLoading(uint16 zoneAndAct);		// The level is about to get loaded (from its start, or from a star post)
		void update();							// Before each frame of the game: the act's borders
		bool isAtGate(int x);
		void onGate();							// Made it: a little celebration
		void draw();							// After each frame of the game: the gate
	}
}

#endif
