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
		// Before the act gets loaded. False if it can't be built (not the right ROM). With another act's seed for the name, it's a part of the same
		// zone; the number is the one on the title card, or -1 for that of the act the pieces are from
		bool install(int theme, uint32 seed, uint32 nameSeed = 0, bool hasArena = false, int number = -1, bool isDuel = false);
		bool installPrison(int prison, uint32 seed, int theme = -1, int hue = 0);	// See "madeact::Prison"; in any zone
		bool holdInPrison();							// Before each frame, after "update". True if the character had to be moved
		void leavePrison();								// Back to the act that was there before, if there was one
		int getGround(int x);
		// The level's own data only fits where the camera is, this also works far away. The numbers of the shapes are those for both layers
		uint16 getBlock(int x, int y, uint8* outShapes);
		bool isCalm(int x, int y);				// Nobody and nothing that could be in the way there
		void moveGate(int x);							// The way out, always a bit further
		void remove();
		bool isInstalled();
		uint16 getZoneAct();
		const std::string& getName();

		void onLoading(uint16 zoneAndAct);		// The level is about to get loaded (from its start, or from a star post)
		void update();							// Before each frame of the game: the act's borders
		void swapPatches();						// To see the game's own colors for a moment. Call it again right after that
		bool isAtGate(int x);
		int getWidth();							// Up to the gate
		int getStartX();
		void setArrivalHeight(int height);		// The next time it gets loaded, it starts that far above the ground...
		void endArrivalHeight();				// ...but only once

		// A boss waits at the end: the gate only comes after that
		int getGuestKind(int index);			// The badniks from other zones in this act; -1 for none
		bool hasArena();
		int getArenaFrom();
		int getArenaTo();
		bool isInArena();						// The camera has arrived, and stays there
		void openArena();						// Beaten
		void drawWhirlwind(int x, int top, int bottom, float alpha);		// One more of them, in the zone's colors. Positions in the level
		void onGate();							// Made it: a little celebration
		void draw();							// After each frame of the game: the gate
	}
}

#endif
