/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: ziplines and ski lifts in the Act Machine's snow zone. Hold on to the handle and go down the cable, faster and faster;
*	or get scooped up by one of the chairs that never stop
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace maderides
	{
		void prepare(const madeact::Act& act);
		void restart(const madeact::Act& act);
		void update(const madeact::Act& act);		// Before each frame of the game
		void draw(const madeact::Act& act, int cameraX, int cameraY);
		void clear();
	}
}

#endif
