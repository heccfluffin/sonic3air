/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts inside of Flying Battery - not hills, but rooms and corridors, each of them a place in the zone's own acts
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace maderooms
	{
		struct Source
		{
			const uint8_t* mRom = nullptr;
			size_t mRomSize = 0;
			const uint8_t* mPieces = nullptr;	// 256 of them, 128 bytes each
			const int8_t* mSolid = nullptr;		// For each block's 16 pixel columns: how high it is
		};

		// Fills in everything but the mood (colors, song, weather) and the layout. Always the same for the same seed; false if it didn't work out with this one
		bool build(madeact::Act& act, uint32_t seed, const Source& source, bool hasArena);

		bool isPlayable(const madeact::Act& act, std::string* outProblem = nullptr);
	}
}

#endif
