/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: things from other zones in the made-up acts (see N3DSMadeZone): sticky vines, bouncy mushrooms, balloons, bumpers,
*	spiked balls, mines and flames, with the game's own art
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"

#include <rmxbase.h>


namespace n3ds
{
	namespace madevisitors
	{
		void prepare(const madeact::Act& act);		// Unpacks the pictures of those that are in there
		void restart(const madeact::Act& act);
		void update(const madeact::Act& act);		// Before each frame of the game
		void draw(const madeact::Act& act, int cameraX, int cameraY);
		void clear();
		int getGate(const madeact::Act& act, int secret);		// 0 for a cave without a stone head, 1 for one that's still shut, 2 for one that isn't any more
	}
}

#endif
