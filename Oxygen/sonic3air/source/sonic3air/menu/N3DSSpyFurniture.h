/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what stands around in the airship of Eggspionage: Robotnik's poster, crates, bombs, bookshelves, showers...
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace spygame
	{
		namespace furniture
		{
			void unpack();		// What comes from the ROM. May be done on the side
			void release();
			void paint(Bitmap& target, int x, int y, int room);		// x and y: the room's upper left corner
		}
	}
}

#endif
