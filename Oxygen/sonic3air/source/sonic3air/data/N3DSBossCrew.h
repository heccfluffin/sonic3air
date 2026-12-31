/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Two of the Act Machine's bosses that work without Robotnik: Sandopolis' guardian and Ice Cap's Big Icedus.
*	Sometimes they're a bit different from what you know
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSBossMachines.h"


namespace n3ds
{
	// The same functions as in N3DSBossMachines, which calls these if it's their turn
	namespace bosscrew
	{
		void setVariant(int roll);			// 0 to 99, before anything else
		const char* getName(bossmachines::Kind kind);
		void prepare(bossmachines::Kind kind);
		void begin(bossmachines::Kind kind, float left, float right);
		void clear();
		void updateEntrance(bossmachines::Body& body);
		void update(bossmachines::Body& body);
		void updateRest();
		bossmachines::Touch getTouch(const bossmachines::Body& body);
		void onHit();
		void onBeaten();
		void draw(bool isWhite);
	}
}

#endif
