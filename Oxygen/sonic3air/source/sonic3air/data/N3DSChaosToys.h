/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: two of the Chaos Challenge's dangers - loose bumpers that float through the act, and a hot floor
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace chaostoys
	{
		void clear();
		void updateBumpers(bool quiet);		// Once per frame of the game; none new while it's quiet (boss fights and such)
		void updateHotFloor(bool quiet);
		void render(int pictureTop);

		void paintPixels(uint32* pixels, int width, int height);		// Into the challenge's shared picture, on its right side at the bottom
		void paintBumper(uint32* pixels, int width, int height, int centerX, int centerY, float radius);	// For the menu
	}
}

#endif
