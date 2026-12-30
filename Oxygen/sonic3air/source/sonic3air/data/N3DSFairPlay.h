/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Where the challenges' own enemies and attacks have to hold back, so every act stays beatable.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace fairplay
	{
		// The character is in a loop (or running along a wall or a ceiling): a hit or a push there would throw them into the walls,
		// which are different ones on the way in and on the way out
		bool isInLoop();

		// The act makes the character wait, or takes them somewhere: pushing something, hanging on something, standing on a lift,
		// or the sand is rising in Sandopolis
		bool isWaiting();

		// Something makes the character hop that the player didn't ask for: is there room to land? Not while rolling, crouching, charging a spin dash
		// or pushing something, and not with spikes, badniks, a loop or a pit where the hop could end
		bool isSafeToHop();
	}
}

#endif
