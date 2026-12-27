/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Robotnikland, the best amusement park on earth (says its owner). As an act of the Act Machine, and as a prank
*
*	The golden statue is an homage to the one in Sonic CD's Wacky Workbench: whoever touches it gets a rain of spike balls.
*	It's the game's own Robotnik, made of gold at runtime; a "statue.png" in the savedata folder on the SD card takes its place.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace robotnikland
	{
		// In a made-up act
		void restart();
		void update(const madeact::Act& act);			// Before each frame of the game
		void draw(const madeact::Act& act, int cameraX, int cameraY);

		// The prank: a hallway that starts over after 2048 pixels, with one of everything
		void updatePark();
		void drawPark(int frames, int cameraX, int cameraY);

		// Only his statue, anywhere
		void prepareStatue();
		void drawStatueAt(int x, int ground, int cameraX, int cameraY);

		const std::string& getAnnouncement();			// What the loudspeakers say right now, mostly nothing
		void render(Drawer& drawer, int width, int height, bool playing);		// The same, over the picture
	}
}

#endif
