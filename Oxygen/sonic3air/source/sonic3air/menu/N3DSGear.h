/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear, a page for the bottom screen while playing: a radar with the friends nearby, emotes, gifts
*	and pranks for them, live races, and a log of everyone met. Also shows on the top screen what comes in.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>
#include "oxygen/platform/3ds/N3DSBottomScreen.h"
#include "oxygen/platform/3ds/N3DSFriends.h"

class Drawer;


namespace n3ds
{
	namespace gear
	{
		void open();
		void lendScreen(bottomscreen::Page* page);				// Something else is there until it's called with null
		void onActCompleted();									// Once in a while someone robs the Ring Bank then
		void setCharacters(uint8 characters, const Look& look);	// This player's, for the emotes' faces
		uint8 getCharacters();
		bool isBusy();											// Something other than its first page is open
		bool isDefending();										// The vault, against the badniks
		Look getLook();
		void update(float timeElapsed);							// Each frame, before the bottom screen
		void render(Drawer& drawer, int width);					// Over everything else on the top screen
		void showNotice(const std::string& name, const std::string& text);		// The name of a friend, and what happened

		std::string getSparkLine(uint32 count);					// What the hidden spark says to whoever found it, for the so-manieth time

		void setStatus(const std::string& text);				// A problem, for the line in the Gear itself

		// Like "Hydrocity 1"; empty for a zone the game doesn't know, e.g. from a mod
		std::string getZoneText(uint8 zone, uint8 act);
	}
}

#endif
