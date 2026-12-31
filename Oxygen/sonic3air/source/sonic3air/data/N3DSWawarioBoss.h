/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario waits until a boss shows up, beats it up, and takes over. Nobody asked him to.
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
	namespace wawarioboss
	{
		bool isBossThere();
		uint16 getShownAct();							// Of the title card
		uint32 getBossKind();							// Another number for each one there's a fight for, 0 without a boss					// One of the game's own, ready for a fight, and he can do something with it
		void start(bool takesOver);			// Either one of these gets replaced, or it was his fight from the start
		bool update();						// Before each frame of the game. False once it's all over
		bool isRunning();
		bool isBeaten();
		bool isMoreToCome();		// He runs from this one, only to be back for the next part (Death Egg's last boss)
		void draw();						// After it, in the level
		void render(Drawer& drawer, int width, int height);		// On top of everything
		bool updateArson();					// Instead of update(), while the jungle of Angel Island is about to burn. False if it isn't
		void drawArson();
		void renderArson(Drawer& drawer, int width, int height);
		void stop();						// Everything's back in its place
	}
}

#endif
