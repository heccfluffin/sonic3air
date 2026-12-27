/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: puts mods in the order they need. Most say in their "mod.json" what has to be above or below them, for some others
*	it's known
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <vector>

class Mod;


namespace n3ds
{
	namespace modorder
	{
		// Highest priority last, like the active mods. Returns true if that changed something
		bool arrange(std::vector<Mod*>& mods);
	}
}

#endif
