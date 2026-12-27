/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: somebody who comes along for a while, controlled by the console, like Tails does in the game. Sonic, Tails, Knuckles or
*	one of those from an installed mod; a gift from a friend, or a part of the "& Knuckles" prank
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace partner
	{
		// 0 Sonic, 1 Tails, 2 Knuckles, 3 and more for those of a mod
		uint8 pickCharacter();								// Anybody but those who are there already
		std::string getName(uint8 character);

		void start(uint8 character, int frames);			// Drops in, instead of whoever was there
		void leave();
		bool isActive();
		void onControls(bool allowed);						// Before each new frame of the game
		void onPostFrame();									// After it: draws

		// One of them, somewhere in the level. The sprites have the game's own numbers
		void drawCharacter(uint8 character, const Vec2f& position, uint8 sprite, bool facingLeft, bool inFront, uint8 rotation, uint16 frameNumber, uint32 tag, float alpha = 1.0f, const Vec2f& velocity = Vec2f());
	}
}

#endif
