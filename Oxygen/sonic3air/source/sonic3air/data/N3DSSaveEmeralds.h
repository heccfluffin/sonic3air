/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: puts the Chaos and Super Emeralds won in the Chaos Challenge into one of the Data Select saves.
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
			int mSuperEmeralds = 0;		// How many of them are Super Emeralds
			bool mHandedIn = false;		// Some were handed in at Hidden Palace: no Super form anymore until all seven are Super Emeralds
		};

		// The saves that are still missing Chaos Emeralds (empty ones left out)
		std::vector<Save> getSaves();

		// Gives a save the Chaos Emeralds it's missing, and leaves everything else in it as it was. Only to be called while no game is running.
		bool fill(int slot);

		// The saves a Super Emerald can go into: only those with all seven Chaos Emeralds, and one of them handed in at Hidden Palace with no Super Emerald for it yet.
		// With a single Super Emerald, the game takes all the Chaos Emeralds for handed in, so in any other save it would end the Super form.
		std::vector<Save> getSavesForSuper();

		// Turns one of the emeralds handed in into a Super Emerald. Returns how many the save has now, or 0 if it didn't work. Again, not while a game is running.
		int addSuper(int slot);
	}
}

#endif
