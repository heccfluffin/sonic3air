/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the Glowmoss Depths of Eggspionage are made of, see "N3DSSpyDepths"
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace depthsart
	{
		static const int NUM_PICTURES = 61;
		static const int SKY = 60;

		Vec2i getSize(int picture);
		void paint(int picture, Bitmap& outBitmap);
	}
}

#endif
