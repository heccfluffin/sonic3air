/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Chaos Challenge while it's being played - what its modifiers do to the game (what's drawn and saved for
*	the day is in N3DSChaos)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMachine.h"

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace chaosmode
	{
		void start(uint8 characters);	// Today's challenge begins (the act gets loaded right after)
		uint16 getStartZoneAct();		// The act to load for it
		static const int PRACTICE_RANDOM = -1;
		static const int PRACTICE_ESCAPE = -2;
		void preparePractice(int act);	// Doom practice comes next instead of today's challenge: an act as in "chaos::getAct", a random one, or only the escape
		void prepareMadeAct(int theme, machine::Journey kind = machine::Journey::SINGLE);	// The same for the Act Machine: a new made-up act of a theme (see N3DSMadeAct), or any with -1; or more than one
		void cancelPractice();
		void stop();
		void skipLevelIntro();					// For both, while the level gets loaded: Sonic's long flight to Angel Island
		int takeGiantRings(bool removeStars);	// Also for the Ring Rush: those the character touches go away without leading anywhere. Returns how many; the stars over a star post can go as well
		bool isRunning();		// Until it's beaten, or the act is left

		bool isMadeAct();		// One from the Act Machine
		bool allowsPranks();	// In there, as long as nothing else is going on
		bool wantsEggRobos();
		bool wantsShadow();
		bool wantsTwins();		// Two of him
		bool wantsMecha();		// Mecha Sonic, without the Egg Robos

		// Before each frame of the game; "allowed" while the game is still in the mode it was started in
		void onControls(bool allowed);

		// After each frame of the game: draws what's in the level
		void onPostFrame();

		// True if this beat the challenge
		bool onActCompleted(uint8 zone, uint8 act);

		// Over the game's picture: the messages and the darkness; "playing" is false while paused or in a menu. Also sets what
		// happens to the whole screen (on its head, colored)
		void render(Drawer& drawer, int width, int height, bool playing, bool paused);
	}
}

#endif
