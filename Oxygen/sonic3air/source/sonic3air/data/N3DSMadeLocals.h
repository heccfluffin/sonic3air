/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: enemies and things that only live in the zones made up for the Act Machine: Chimewood, Frostpine, Wawario's Castle and Robotnikland
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"


namespace n3ds
{
	namespace madelocals
	{
		// They're among the act's visitors, so all of this gets called by "madevisitors"
		void clear();
		void restart(const madeact::Act& act);
		void prepare(const madeact::Act& act);
		void update(const madeact::Act& act);
		void draw(const madeact::Act& act, int cameraX, int cameraY);
	}
}

#endif
