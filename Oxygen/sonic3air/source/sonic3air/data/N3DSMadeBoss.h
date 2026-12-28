/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the bosses of the Act Machine. It builds them as well: Robotnik in his Egg Mobile, with two weapons nobody has seen together before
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
	namespace madeboss
	{
		enum class Who : uint8 { ANYONE, MECHA_SONIC, DUEL };		// The duel is the whole fight against him
		void plan(uint32 seed, int level, Who who = Who::ANYONE);		// Which one it's going to be; each level makes it a bit tougher, from 0 on
		const std::string& getName();
		void begin(int arenaFrom, int arenaTo);	// The character is there
		void clear();
		bool isRunning();						// Until it's gone for good
		bool isBeaten();
		void update();							// Before each frame of the game
		void draw();							// After it
		void render(Drawer& drawer, int width, int height, int pictureTop);		// What's left of it
	}
}

#endif
