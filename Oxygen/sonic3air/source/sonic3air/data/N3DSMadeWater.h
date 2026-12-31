/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: made-up acts that are partly under water. The game's own water does all the work, also in acts that never had any
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace madewater
	{
		void update(const madeact::Act& act);		// In each frame of the act
		void beginDraw(const madeact::Act& act, int cameraY);			// What's drawn after this gets the water's color as soon as it's below the surface...
		void endDraw(const madeact::Act& act, int cameraX, int cameraY);	// ... up to here, and then the surface itself comes
	}
}

#endif
