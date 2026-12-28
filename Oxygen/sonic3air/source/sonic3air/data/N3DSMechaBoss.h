/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the fight against Mecha Sonic in the Act Machine's arena, after the one that Knuckles has at the end of his story.
*	First he has his moves from Sky Sanctuary. Then the Master Emerald makes him golden, and nothing gets through to him until its power
*	is used up. He and all of his effects come from the ROM, and the song is by celi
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
	namespace mechaboss
	{
		void plan(uint32 seed, bool isDuel);	// Both parts, or only the first one
		void begin(float left, float right);	// The character is there; the borders of the picture
		void clear();							// The act gets loaded again. Whoever got to the second part before starts there
		bool isRunning();
		bool isBeaten();
		int getSeconds();						// How long the fight took, all of its attempts together
		void update();							// Before each frame of the game
		void draw();							// After it
		void render(Drawer& drawer, int width, int height, int pictureTop);
	}
}

#endif
