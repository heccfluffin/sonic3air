/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what's wrong with the zone that Wawario kicked somebody to. It gets quiet there, and then dark, and then there's a headlight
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
	namespace wawarioroad
	{
		void open(const std::string& place);
		bool update();				// Before each frame there. False once they got hit hard enough to fly all the way back
		void draw();				// After it, in the level
		void render(Drawer& drawer, int width, int height);
		void close();

		// Back where they came from, they have to land first
		void startLanding();
		bool updateLanding();		// Before each frame, false if nobody is landing
		void drawLanding();
	}
}

#endif
