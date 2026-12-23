/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: one of the Chaos Challenge's dangers - the act only counts with 100 rings, and there's a slot machine to get them
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace slotmachine
	{
		static const int GOAL = 100;		// Rings to have at once
		static const int START_RINGS = 20;

		void start();						// A new challenge
		void beginTry();					// A new life: what's paid stays paid
		void update(bool bossFight);		// Once per frame of the game. The last chance: in the boss fight, it's free
		bool isPaid();
		void render(int width, int pictureTop, int pictureHeight, bool leftSide);

		void paintTexts(Drawer& drawer);	// Into the challenge's shared picture, at the bottom of its left half
		void paintPixels(uint32* pixels, int width, int height);		// ... and on its right side at the bottom
		bool getSevenPixel(int x, int y, uint32& outColor);				// 18 x 18, for the menu as well
	}
}

#endif
