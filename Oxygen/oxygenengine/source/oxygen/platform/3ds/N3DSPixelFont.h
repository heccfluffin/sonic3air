/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a blocky little font with 8 pixels high capitals, for the Sonic Gear and the bottom loading screen. It needs
*	nothing from the game's files, so it's there from the very start.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>


namespace n3ds
{
	namespace pixelfont
	{
		static const int LETTER_HEIGHT = 8;

		int getWidth(const char* text);		// Small letters are shown as capitals; what the font doesn't have as a gap

		// Into an image with "width" x "height" pixels in ABGR8888, "x" and "y" are the top left of the first letter. "outline" goes one
		// pixel around the letters, 0 for none
		void draw(uint32_t* pixels, int width, int height, int x, int y, const char* text, uint32_t color, uint32_t outline);
	}
}
