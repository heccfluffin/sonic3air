/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the little faces the Flickies in Eggspionage show each other
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

class Drawer;


namespace n3ds
{
	namespace spygame
	{
		namespace emotes
		{
			static const int SIZE = 22;

			uint32 getPixel(int emote, int x, int y);		// 0xrrggbb, or -1 for nothing
			void draw(Drawer& drawer, int emote, float centerX, float centerY, float scale, float alpha);
			void forget();									// The texture
		}
	}
}

#endif
