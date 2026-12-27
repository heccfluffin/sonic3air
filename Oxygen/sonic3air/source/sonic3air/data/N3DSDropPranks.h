/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: two of the pranks (see N3DSPranks): banana peels, and badniks with parachutes
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace droppranks
	{
		enum class Kind { NONE, BANANAS, BADNIKS };

		void start(Kind kind);
		bool update(int frame, int left);		// Before each frame of the game. True when someone slipped, or when the first badnik is there
		void draw(int left);					// After it
		void stop();
	}
}

#endif
