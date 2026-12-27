/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: backgrounds of other zones behind the made-up acts, in colors that go with the act
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace madebackdrop
	{
		void prepare(const madeact::Act& act);		// Draws it from the ROM; nothing if the act keeps its zone's own background
		void clear();
		void beginFrame();							// Before each frame, whatever is going on
		void draw(const madeact::Act& act, int cameraX, int cameraY);
	}
}

#endif
