/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the secret prank. Whoever has met Wawario in Eggspionage can send him to a friend: he runs into their level with
*	a song of his own, does something silly to them, laughs about it and leaves. Nobody loses anything, except for their dignity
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
	namespace wawarioprank
	{
		void start(uint8 gag);			// 0 for any
		bool update(int left);			// Before each frame of the game, false once he's gone
		bool hasHappened();
		void draw();					// After it, in the level
		void render(Drawer& drawer, int width, int height);		// On top of everything
		void stop();
		void refusePause();				// START was pressed, and he doesn't like that at all

		// The other one: they can't move, he comes, and kicks them into a special stage's ring
		void startKick();
		bool wantsTrip();				// They're in there. Everything's back in its place then, as if he had never been here
		int getRing(Vec2f& outPosition, float& outScale);		// How long it's been there, 0 if it isn't

		// And the one with the paperwork: through a portal, into his office. See "N3DSWawarioTaxes"
		void startTaxes();
		bool wantsTaxes();

		// The same portal, but there's a ring behind it. See "N3DSBoxing"
		void startRing();
		bool wantsRing();

		// He's brought a window, and throws them through it. Then he kicks them to that place. See "N3DSWawarioWindow.h"
		void startWindow(const std::string& place);
		bool wantsWindow();

		// He needs a pin, and then he bowls. See "N3DSWawarioPin.h"
		void startPin();

		uint64 getPicture(int prop);	// One of the "spygame::props", for his other appearances
		void prepareSong();				// It plays instead of the act's song from now on...
		void holdSong();				// ... as long as this gets called before each frame
	}
}

#endif
