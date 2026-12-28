/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: shows on the bottom screen how far loading the mods is, as that can take a minute or more.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <cstdint>
#include <string>


namespace n3ds
{
	namespace modprogress
	{
		enum class Part { PICTURES, DATA, SOUNDS, SCRIPTS, _NUM };

		// Everything on the main thread. Without "begin", the others don't do anything
		void begin(const std::string& note);		// Once for each round; the note says why there's another one
		void end();									// The bottom screen gets drawn again
		void onMod(Part part, uint64_t modHash);	// See "memory::ModMeter"
		void onModDone(uint64_t modHash);
		void pulse();								// Every now and then during the work, it's fine to call this very often
	}
}
