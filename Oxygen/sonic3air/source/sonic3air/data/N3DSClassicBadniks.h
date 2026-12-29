/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: badniks from Sonic 1, drawn in the style of Sonic 3 by T.I.S. They come by parachute (see N3DSDropPranks)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace classicbadniks
	{
		enum Kind { MOTOBUG, CRABMEAT, BUZZ_BOMBER, SPLATS, ROLLER, BURROBOT, BATBRAIN, NUM_KINDS };

		void prepare();
		bool isFlying(int kind);
		int drawFalling(int kind, int x, int y, uint16 queue);		// On the screen, with its feet there. Returns its height
		void drop(int kind, float x, float y);			// Off it goes
		void update();									// Before each frame of the game
		void draw();									// After it
		void clear(bool withPuff);
	}
}

#endif
