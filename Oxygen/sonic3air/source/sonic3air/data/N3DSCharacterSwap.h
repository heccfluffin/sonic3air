/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: turns the character that's being played into another one, in the middle of an act, and back again
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace characterswap
	{
		// The game itself still thinks it's the one the act was started with: the way through the act, saving and everything else
		// go by that. Only the character's own code is the other one's, with all the moves
		bool canSwap();				// Not while Super, for example
		bool canSwapTo(uint8 character);	// Tails also has to wait for the other Tails to have his hands free: that one leaves for the time being
		bool canBecome(uint8 character);	// Whether that's any different from now. For somebody from a mod, it always is
		uint8 pick();				// 0 Sonic, 1 Tails, 2 Knuckles; not the one it is, and not Tails when he's there anyway
		bool canSwapInBonusStage();		// The slot machine has own code for the characters, there it only works for Sonic
		void swapTo(uint8 character);
		bool isSwapped();
		bool isNow(uint8 character);	// Because of a swap, that is. Also for a mod's character turned into the one it's based on
		bool hidesModCharacter();	// They were one from a mod, whose colors may still be where the game's own character has them
		void swapBack();		// Also for swapTo with the character it already is: that turns a mod's character into the one it's based on

		// Before each new frame of the game. A loaded state or rewinding can bring a swap back that's over by now
		void onControls(bool isGoingOn);
	}
}

#endif
