/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Norbert's pictures. He's Sonic's cousin, so he's made from Sonic's sprites in the ROM while the game runs: other
*	colors, glasses around the eyes (they get found in each frame), a white shirt and a tie
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>

class PaletteBase;


namespace n3ds
{
	namespace norbertart
	{
		bool isSonic(uint64 key);						// Whether that sprite is one of Sonic's
		uint64 getKey(uint64 sonicKey);					// The same frame of Norbert. 0 if there's none
		uint64 getFrameKey(uint8 frame);				// By the game's own number

		// The colors to draw him with, above and below the water line; as dark as the screen right now
		const PaletteBase* getPalettes();				// Two of them
		bool isSonicFromBehind(uint64 key);					// In the special stages: his pictures stay, they only need the other palette
		const PaletteBase* getStagePalette();				// For those, in the first line of colors
		void updatePalettes();

		bool drawFrame(uint8 frame, Bitmap& outBitmap, Vec2i& outOrigin);		// For menus
	}
}

#endif
