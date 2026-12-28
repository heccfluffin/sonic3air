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

		// Whether "mod" says itself that one of the others has to be loaded before it, so it makes no sense to try it as the first one
		bool needsOthersFirst(const Mod& mod, const std::vector<const Mod*>& others);

		// Something to make an own character from, and not meant to be played with: it only causes script errors
		bool isTemplate(const Mod& mod);
	}
}

#endif
