/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Hide and Seek inside of the zones (heccfluffin's idea). A real act, with the real character in it, where whoever hides
*	turns into something that belongs there. The rules and the CPU players are in N3DSZoneHunt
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
	namespace zonehuntshow
	{
		static const int ANYWHERE = -1;
		static const int MACHINE = 0x40;	// An act from the Act Machine; plus 1 and up for the zone it builds

		void prepare(uint8 characters, int zone);	// A new round comes with the next act that gets started; or ANYWHERE

		// With friends: everything's in the session of N3DSSpyNet, whose lobby this shares with Eggspionage
		int getNumChoices();				// Of places
		const char* getChoiceName(int choice);
		bool isChoiceOpen(int choice);
		int getChoiceZone(int choice);		// For "prepare"
		int findChoice(int zone);
		uint8 chooseSpot(int choice);		// The host's: exactly where the next round is
		int getGroupSize(int size);			// Of those that the lobby has
		bool isTogether();
		void prepareTogether(int firstChoice);	// The session's current round, whose settings have the choice after the maps

		uint16 getStartZoneAct();
		uint8 getCharacters();				// Whoever plays, always alone: a partner would give everything away
		void onGameStarts();
		void onReturnToMenu();
		bool isRunning();					// Until the menu comes back
		bool isInMadeAct();		// One from the Act Machine
		void onLoading(uint16 zoneAndAct);	// Before an act gets loaded: where to start in there
		void onControls(bool allowed);		// Before each frame of the game
		void onPostFrame();					// After it
		bool onActCompleted();				// True if that was in here: nothing else counts it then
		void render(Drawer& drawer, int width, int height, bool playing);
	}
}

#endif
