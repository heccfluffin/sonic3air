/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: One of the Act Machine's bosses, Wawario's circus. He rides a motorbike, and has a burning lasso
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBossMachines.h"


namespace n3ds
{
	// The same functions as in N3DSBossMachines, which calls these if it's his turn
	namespace circusboss
	{
		void prepare();
		void begin(float left, float right);
		void clear();
		void updateEntrance(bossmachines::Body& body);
		void update(bossmachines::Body& body);
		void updateRest();
		bossmachines::Touch getTouch(const bossmachines::Body& body);
		void onHit();
		void onBeaten();
		void draw(bool isWhite);
		void drawArena();
	}
}

#endif
