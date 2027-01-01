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
			DESK,
			FILES,
			PILE, PILE_LAST = PILE + 3,
			WINDOW,
			WINDOW_BROKEN,
			SHARD, SHARD_LAST = SHARD + 3,
			PORTRAIT,
			LAMP,
			STAMP,
			SHREDDER,
			BOOKS,
			GOLD,
			PAPER,
			PORTAL, PORTAL_LAST = PORTAL + 5,
			TRAY, TRAY_LAST = TRAY + 1,
			OUTFIT, OUTFIT_LAST = OUTFIT + 3,
			FOLDER, FOLDER_LAST = FOLDER + 1,
			FLY, FLY_LAST = FLY + 2,
			COIN, COIN_LAST = COIN + 2,
			CUP,
			POT,
			NUM_PICTURES
		};
		static const Vec2i OUTFIT_CORNER(12, 16);		// Where the corner of the inspector himself is in his outfit

		Vec2i getSize(int picture);
		void paint(int picture, Bitmap& outBitmap);
	}
}

#endif
