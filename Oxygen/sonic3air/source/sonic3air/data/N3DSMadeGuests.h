/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the made-up acts (see N3DSMadeZone) have besides the zone's own pieces: badniks from other zones, some
*	weather, and what shows behind the foreground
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
	namespace madeguests
	{
		void prepare(const madeact::Act& act);		// Unpacks the badniks' pictures. That takes a moment
		void restart(const madeact::Act& act);		// All of them are back
		void update(const madeact::Act& act);		// Before each frame of the game
		void draw(const madeact::Act& act, int cameraX, int cameraY);
		void clear();
	}
}

#endif
