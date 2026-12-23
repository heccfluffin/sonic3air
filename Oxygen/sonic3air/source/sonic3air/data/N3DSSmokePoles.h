/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: one of the Chaos Challenge's dangers - Lava Reef's Toxomisters, on their poles, in any act
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace smokepoles
	{
		void clear();
		bool update(bool quiet);	// Once per frame of the game; no new poles or smoke while it's quiet. True if the smoke got the character
		bool isCaught();			// The smoke has them right now
		void draw();				// After each frame of the game
	}
}

#endif
