/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Doom challenge, the rarest and hardest kind of Chaos Challenge. An alarm, a dark red sky and Big Arms'
*	theme; attacks that take turns, each with a warning; and after the act, 60 seconds to get out of the exploding Death Egg.
*	(Mecha Sonic is in N3DSEggRobos and the twins are in N3DSShadow.)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChaos.h"

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace doom
	{
		enum class Result
		{
			NONE,
			DIE,			// Out of time
			ESCAPED
		};

		void start(const chaos::Daily& daily, bool escape);
		void stop();
		bool isRunning();
		bool isEscape();

		void beginTry();						// A new life
		Result update(bool bossFight);			// Before each new frame of the game, while the character is alive (hits run the game's own scripts)
		void updateAlways();					// The same, also while losing a life: only what's on the screen
		void updateWhileDying();				// Instead of "update": all that's still around goes away
		void clear();							// At once, e.g. while the act gets loaded again
		void onActCompleted();					// It all calms down; it's not over yet
		void onSuperReady();					// Enough rings to go super
		void draw();							// After each frame of the game

		bool hasOwnMusic();						// Big Arms' theme is playing because of this, not because of him
		bool isIntroOver();						// The rules are shown from here on...
		int getRulesFrame();					// ...for this many frames

		// The pictures for all of it, in their part of the shared picture (see chaosmode and "gpu::setImage"). The texts are painted by
		// themselves, from the left end of that part; all the rest goes right into the pixels of the whole picture.
		static const int PICTURE_X = 244;
		static const int PICTURE_WIDTH = 268;
		static const int PICTURE_HEIGHT = 236;
		void paintTexts(Drawer& drawer);
		void paintPixels(uint32* pixels, int width, int height);

		// Over the finished frame, by the GPU
		void render(int width, int height, int pictureTop, bool visible);
		void renderPaused();		// Behind the pause menu
		void getEffects(uint32& tint, bool& flipX, bool& flipY);
	}
}

#endif
