/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how to get from one of the Act Machine's acts to the next. There's more than one way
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
	namespace transit
	{
		enum class Kind : uint8 { CANNON = 0, TORNADO, RING, HOLE, TAXI, BALLOONS, WHIRLWIND, ROCKET, RUN, GEYSER, _NUM };
		Kind pick(uint32 random, int last);		// Not the same again, and nothing that doesn't fit to the character

		void prepare(Kind kind);				// Its pictures; that takes a moment
		int getStartHeight(Kind kind);			// They arrive from that far above the ground, if the act is high enough
		void leave(Kind kind);					// From where the character is now, on the ground
		void arrive(Kind kind, int x);			// In the next act, onto the ground there
		void clear();
		bool isRunning();						// Somebody else has the character
		bool isGone();							// They left: time for the next act
		void update();							// Before each frame of the game
		void draw();							// After it
		void render(Drawer& drawer, int width, int height, int pictureTop);
	}
}

#endif
