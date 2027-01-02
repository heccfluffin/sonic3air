/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the CPU players of Eggspionage are called this time
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace spygame
	{
		// New names for some of those who can change theirs, each name only once. The same seed always gives the same ones: with friends, all
		// the 3DSes have to agree who's who
		void drawNames(uint32 seed, const std::vector<bool>& canChange, std::vector<std::string>& names);
	}
}

#endif
