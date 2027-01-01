/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's tax office. Whoever gets kicked in there does his taxes for two minutes, and he watches.
*	What there is to do is in "N3DSTaxForms", here is how it looks and sounds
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
	namespace wawariotaxes
	{
		uint64 getPicture(int picture);		// One of "taxart::Picture", as a sprite

		void openOffice();
		bool updateOffice();				// Before each frame of the game, false once they may leave
		void drawOffice();					// After it
		void renderOffice(Drawer& drawer, int width, int height, const std::string& from);		// On top of everything
		void refusePause();
		int closeOffice();					// Returns what's in it for them, in rings
	}
}

#endif
