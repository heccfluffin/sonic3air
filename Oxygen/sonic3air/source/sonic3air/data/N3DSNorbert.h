/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Norbert the Hedgehog, Sonic's cousin from accounting. The slowest thing alive. He comes with the Switcheroo prank
*	for a whole act (or until a life is lost); surviving that as Sonic unlocks him, and then he can be played whenever Sonic could be.
*
*	The game's code stays Sonic's. What makes him Norbert happens between the frames: he trips, gets a stitch, is allergic to rings...
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <rmxbase.h>

class Drawer;


namespace n3ds
{
	namespace norbert
	{
		struct Record
		{
			bool mMet = false;			// Has been him at least once
			bool mUnlocked = false;
			bool mChosen = false;		// He plays whenever it would be Sonic
			uint32 mActs = 0;			// Finished as him
			uint32 mFees = 0;			// Rings he kept, and brought to the Ring Bank
			uint32 mAudits = 0;
			uint32 mTrips = 0;			// Over his own shoelaces
		};
		const Record& get();
		void setChosen(bool chosen);

		bool canTakeOver();				// For the prank
		void takeOver();
		bool isTakingOver();			// He is there because of the prank

		bool isPlaying();				// Now, for whatever reason
		const Look& getLook();			// For friends

		// Before each new frame of the game. Not allowed in races, for example. He goes along to bonus stages, and is back in the act afterwards
		void onControls(bool allowed, bool tripsAllowed, bool banished);
		void reset();					// The game starts from the menu
		void onPostFrame();				// After it: puts his pictures in the place of Sonic's
		void render(Drawer& drawer, int width, int height, bool playing);		// What he says
		void onActCompleted();
		bool takeUnlockNotice();		// True once, when he just got unlocked
	}
}

#endif
