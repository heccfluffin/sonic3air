/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a script between two kinds of character mods
*	The characters of MISC mods (Metal Madness, Eggman Rampage...) and those of the Extra Character Framework (Amy, Mighty, Ray...) use the same numbers
*	after the game's own ones, so Act Select and Data Select only show those of whichever mod is above the others. With this script on top of them all, the
framework's characters follow after the others. It also takes care of the empty places in the Standalone Characters Framework
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <string>
#include <vector>

namespace lemon
{
	class Module;
}


namespace n3ds
{
	namespace modbridge
	{
		// What these mods need, empty if it's nothing. That's known from the names of their functions
		std::string getScript(const std::vector<lemon::Module*>& modules);

		// The compiler reads it from the SD card. Returns the file name, or nothing if that didn't work
		std::wstring writeScript(const std::string& script);
	}
}

#endif
