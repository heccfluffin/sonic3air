/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik watches live, through the window of his Lava Reef machine. He reacts to everything the player
*	does, and now and then he can't keep his fingers off the buttons. One of the Chaos Challenge's modifiers.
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
	namespace facecam
	{
		void start();				// With a new challenge
		void beginTry();			// With each new life
		void clear();				// The level is gone

		// Before each frame of the game, while the character is alive
		struct Situation
		{
			bool mBossFight = false;
			bool mQuiet = false;			// The rules are on screen, a cutscene, the end of the act...: he only watches
			bool mFinished = false;			// The act's time has stopped
			bool mOwnThrower = false;		// Another Robotnik throws items already, and takes care of these as well
			bool mWindy = false;			// There's wind already
		};
		void update(const Situation& situation);
		void updateWhileDying();
		void draw();				// After each frame of the game: what he threw (only without that other Robotnik)

		// What he does with his buttons
		int getWind();				// -1 to the left, or 0
		float getDisco();			// How much of the lights, from 0 to 1
		float getZoom();			// 1 for the usual size

		void render(int width, int height, int pictureTop);

		// For others: his machine with a hole for the window, and his head for in there, which is from its origin on 21 pixels
		// to the left and 2 down. The faces are 0 for calm, 1 for shocked and 2 for sooty
		bool drawMachine(Bitmap& outBitmap, Vec2i& outOrigin);
		bool drawHead(int face, Bitmap& outBitmap, Vec2i& outOrigin);
		Recti getMachineWindow();				// From the machine's origin

		// Into the right side of the challenge's shared picture (see "chaosmode")
		void paintTexts(Drawer& drawer);
		void paintPixels(uint32* pixels, int width, int height);
	}
}

#endif
