/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what one can hide behind in "Eggspionage"'s hide and seek
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxmedia.h>


namespace n3ds
{
	namespace spygame
	{
		namespace things
		{
			Vec2i getSize(int kind);					// See "hunt::Kind"
			void paint(Bitmap& target, int kind);
		}
	}
}

#endif
