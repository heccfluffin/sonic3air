/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the nastier pranks. Mixed-up buttons, a crash that isn't one, hiccups, somebody at the light switch, bees,
*	and a marker on the loose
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
	namespace mischief
	{
		enum class Kind { NONE, BUTTONS, CRASH, HICCUPS, DARK, BEES, SCRIBBLES, DROWNING };

		void start(Kind kind, const std::string& from);
		bool update(int frame, int left);		// Before each frame of the game, once it started. False when it's over early
		void draw(int frame, int left);			// After it, in the level
		void render(Drawer& drawer, int width, int height, int frame, int left);		// On top of everything
		void stop();
	}
}

#endif
