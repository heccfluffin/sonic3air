/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: puts the Chaos Emeralds won in the Chaos Challenge into one of the Data Select saves.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <string>
#include <vector>


namespace n3ds
{
	namespace saveemeralds
	{
		static const int NUM_EMERALDS = 7;

		struct Save
		{
			int mSlot = 0;				// 0 to 7, as in Data Select
			std::string mCharacters;	// Like "Sonic & Tails"
			std::string mPlace;			// Like "Hydrocity" or "Completed"
			int mEmeralds = 0;			// How many it has already
		};

		// The saves that are still missing Chaos Emeralds (empty ones left out)
		std::vector<Save> getSaves();

		// Gives a save the Chaos Emeralds it's missing, and leaves everything else in it as it was. Only to be called while no game is running.
		bool fill(int slot);
	}
}

#endif
