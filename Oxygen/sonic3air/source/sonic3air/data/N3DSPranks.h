/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pranks from friends nearby. They come while playing an act, look and sound silly for some seconds, and never cost
*	anything: no rings, no lives. The one that looks like a gift comes with the gifts (see N3DSGiftDrop).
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
	namespace pranks
	{
		const char* getName(uint8 prank);			// See n3ds::friends::Prank
		const char* getDescription(uint8 prank);	// For the one who sends it

		// What Robotnik does when he visits someone
		enum class Job : uint8 { BOUNTY = 0, BOMBS, CAGE, RAY, CLAW, VACUUM, TICKETS, PAINT, KARAOKE, BALLOONS, DISCO, SNOW, PIZZA, FISHING, STATUES, STAND_IN, COACH, ICE_CREAM, MAGICIAN, BUBBLES, REMOTE, CHICKS, _NUM };		// From VACUUM on, see N3DSVisitJobs. The stand-in isn't Robotnik at all, and nobody can ask for it

		void add(uint8 prank, const std::string& from, uint64 fromId, uint8 job = 0);		// Waits for a good moment in the next act
		void update(bool inGame, bool inMainMenu);			// Not while a frame of the game is made
		bool isAway();										// In a stage somebody sent the player to
		bool isGone();			// Away from the act right now, on a trip or banished. It gets continued later
		bool isBanished();
		bool isFalseAlarm();								// The music of a miniboss, without one
		void onControls(bool allowed, bool allowedInExtras, bool onlyBosses = false);	// Before each new frame of the game. The extras are bonus and special stages
		void onPostFrame();									// After it: draws
		void render(Drawer& drawer, int width, int height, bool playing);		// Over the picture. After the Chaos Challenge's, which sets the same effects
	}
}

#endif
