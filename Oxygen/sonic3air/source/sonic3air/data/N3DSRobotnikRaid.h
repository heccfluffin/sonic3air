/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Doctor Robotnik flies in with his Egg Mobile now and then, and throws the items from Competition mode at the
*	player: bombs, bananas, springs and slow shoes (and by mistake, speed shoes). One of the Chaos Challenge's modifiers.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)


namespace n3ds
{
	namespace robotnikraid
	{
		void clear();					// Gone at once, items too
		void update(bool bossFight);	// Before each new frame of the game, while the character is alive (hits run the game's own scripts)
		void draw();					// After each frame of the game
	}
}

#endif
