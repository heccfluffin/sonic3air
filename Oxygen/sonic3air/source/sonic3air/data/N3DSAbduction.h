/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how the Doom Challenge gets from the beaten act to the Escape Zone. Doctor Robotnik doesn't take it well, a beam
*	from the sky pulls the character up, and high above the clouds the Death Egg is waiting. Then he turns on its self-destruction.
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
	namespace abduction
	{
		static const int ACT_FRAMES = 330;		// The part in the act. The results are still being shown then, so the game itself doesn't go on to anything

		void start();					// The act is beaten
		void stop();
		bool isRunning();

		// In the act
		void update();					// Before each new frame of the game
		void draw();					// After it
		void renderAct(Drawer& drawer, int width, int height, int pictureTop);

		// Above the clouds, with the game stopped, instead of its picture. Returns false once it's over; A and START skip it
		bool renderScene(Drawer& drawer, int width, int height);
	}
}

#endif
