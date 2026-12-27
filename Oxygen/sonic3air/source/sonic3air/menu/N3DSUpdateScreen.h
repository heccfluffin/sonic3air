/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the page for updating the port itself, on top of the main menu or the 3DS menu: what's new in the new build,
*	and while it downloads, Sonic runs through a zone and collects a ring for each percent (see N3DSUpdater for the work behind it).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace updatescreen
	{
		// Shows the update if one's known already, otherwise looks for one first
		void open();
		bool isOpen();

		// While it's open, the menu below gets no input
		void update(float timeElapsed);
		void render(int width, int height);

		// Tells about each new build once, like an achievement: when it was found, or when a friend has it already. Call it once per frame
		void announce();
	}
}

#endif
