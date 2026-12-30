/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: bushes, columns and more for Wawario's Castle. All of it stands in the game's own zones, and gets drawn from the player's ROM
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace castleart
	{
		void connect();			// From now on, the castle's painter asks here first
		void release();			// When it's done
	}
}

#endif
