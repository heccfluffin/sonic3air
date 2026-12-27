/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's acts, one after the other: a zone with a boss, or a gauntlet
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSChaos.h"
#include "oxygen/platform/3ds/N3DSMachine.h"

class Drawer;


namespace n3ds
{
	namespace journey
	{
		void prepare(machine::Journey kind, int theme);		// From the menu; -1 for any theme
		void cancel();
		chaos::Daily getAct();						// The one that comes next, with its rules
		bool install();								// Builds it
		void start();								// It gets loaded
		void stop();								// The act is left, unless it's for the next one

		bool isRunning();
		bool isBusy();								// On the way from one act to another, or fighting: no visitors
		bool isDone();								// Through the gate: time to read what's on the card
		bool isArriving();
		void onLoading();							// Each frame in which the level isn't there yet (again)
		bool update(uint8 baseState);				// Each new frame in the act. True if the character isn't the player's
		void onGate();
		void draw();								// After each frame of the game

		enum class Wish { NOTHING, NEXT_ACT, LEAVE };
		Wish render(Drawer& drawer, int width, int height, int pictureTop, bool inLevel);		// Once the picture is dark, there may be something to do

		const char* getTitle();
		std::string getSubtitle(const char* zoneName);
	}
}

#endif
