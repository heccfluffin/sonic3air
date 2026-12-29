/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the framework "Extra Slots Unlimited" (ESU) has places for 255 characters, and a complete script for each of them,
*	over 6 MB of text. Most are never used, but compiling them all takes half a minute and more memory than there may be. So for a place
*	without a character, only what the framework calls directly stays, and does nothing. That's just in memory, the mod's files don't change.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <bitset>
#include <string>


namespace n3ds
{
	namespace extraslots
	{
		extern const char* const FRAMEWORK_ID;

		// Which places have a character, from the names of the pictures in the active mods
		std::bitset<256> findUsed();

		// The pieces, also used by the host test
		void addUsed(const std::string& json, std::bitset<256>& used);		// From names like "dataSel_slot164"
		int getSlot(const std::wstring& localPath);							// 164 for "charscripts/char164.lemon", or -1
		bool shorten(std::string& script);									// False if it isn't a script like expected. Then it stays the same
	}
}

#endif
