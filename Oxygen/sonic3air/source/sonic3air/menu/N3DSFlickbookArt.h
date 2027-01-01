/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the emojis and small pictures of FLICKBOOK, painted in code
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>


namespace n3ds
{
	namespace flickbookart
	{
		// After the emojis, as they're numbered in "flickbook::Emoji"
		enum Sign { THUMB_UP = 100, THUMB_DOWN, BUBBLE, ENVELOPE, PEN, FEED, PERSON, DICE, FRAME, GLOW, OMOCHAO_FACE, WAWARIO_FACE, BELL };

		// Into "size" x "size" pixels, ABGR8888 with straight alpha. A color other than 0 (0xRRGGBB) is for the signs
		void paint(uint32_t* outPixels, int size, int what, uint32_t color = 0);
	}
}
