/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Escape Zone at the end of a Doom challenge - a way out of the exploding Death Egg, built from the pieces
*	of its first act (see N3DSEscapeMaps). The game loads its layout, objects and rings the same way as those of a mod.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxbase.h>


namespace n3ds
{
	namespace escapezone
	{
		static const uint16 ZONE_ACT = 0x0b00;		// Takes the place of Death Egg 1 while it's installed

		void install(int theme, uint32 seed);		// Before the act gets loaded
		void remove();

		// The same for acts that come from somewhere else (NUM_ROWS rows of "columns" pieces each); lists as in the ROM, without their ends
		static const int NUM_ROWS = 32;		// Like Death Egg 1
		void installPieces(const std::vector<uint8>& pieces, int columns, std::vector<uint8> objects, const std::vector<uint8>& ringPositions);

		// The pillars are from Red Eye's room and made for the colors of that fight. This gives them the right ones, and puts them behind the character
		void repaintPillars();		// In each frame, as the act can get loaded again

		int getWidth();			// In pixels
		int getGateX();			// Out in the open: made it
		int getLastStretchX();
		int getMeltdownX();		// Halfway
		bool isNearSpringOrSpikes(int x, int y);
	}
}

#endif
