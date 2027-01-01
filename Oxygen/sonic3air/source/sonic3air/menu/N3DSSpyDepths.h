/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Glowmoss Depths of Eggspionage, with art of its own
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		static const int DEPTHS_MAP = 7;
		static const uint8 OWN_ART = 0xff;		// Instead of a zone

		// The rooms below each other, or the sky without any. The rises and drops of the ground and ceiling are given for each pixel from left to right, one room after the other
		void paintDepths(int numRooms, const int* rooms, const int8* rises, const int8* drops, Bitmap& outBitmap);
	}
}

#endif
