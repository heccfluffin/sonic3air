/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures of Wawario's tax office, see "N3DSWawarioTaxes". Painted by a script
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace taxart
	{
		enum Picture
		{
			WALL,
			DESK,
			FILES,
			PILE, PILE_LAST = PILE + 3,
			WINDOW,
			PORTRAIT,
			LAMP,
			STAMP,
			SHREDDER,
			BOOKS,
			PAPER,
			PORTAL, PORTAL_LAST = PORTAL + 5,
			OUTFIT, OUTFIT_LAST = OUTFIT + 3,
			NUM_PICTURES
		};
		static const Vec2i OUTFIT_CORNER(12, 16);		// Where the corner of the inspector himself is in his outfit

		Vec2i getSize(int picture);
		void paint(int picture, Bitmap& outBitmap);
	}
}

#endif
