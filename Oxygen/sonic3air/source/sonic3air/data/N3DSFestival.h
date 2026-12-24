/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge's holiday modifiers - Robotnik as Santa dropping presents, fireworks, hearts, painted eggs,
*	chili dogs, pumpkins; and the weather that goes with them.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChaos.h"

#include <rmxbase.h>


namespace n3ds
{
	namespace festival
	{
		void start(chaos::Holiday holiday);		// With "NONE", nothing happens at all
		void stop();
		bool isRunning();

		void beginTry();						// A new life
		void clear();							// All of it gone at once, e.g. while the act gets loaded again
		void update(bool paused);				// Before each new frame of the game, while the character is alive (some things run the game's own scripts); paused in boss fights and cutscenes
		void draw();							// After each frame of the game

		void drawPresent(int variant, int x, int y);		// Just the picture of a present on the screen, at any time of the year; variants 0 to 3

		void paintIcon(uint32* pixels, int width, int height, chaos::Modifier modifier);	// For the menu

		// The snow and its likes: from the right half of the shared picture (see "gpu::setImage"), over the finished frame
		void paintPixels(uint32* pixels, int width, int height);
		void render(int width, int height, int pictureTop, int frames);
	}
}

#endif
