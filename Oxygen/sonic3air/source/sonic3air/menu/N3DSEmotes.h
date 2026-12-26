/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the faces of the emotes that friends nearby send each other, drawn right here for Sonic, Tails and Knuckles
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <cstdint>


namespace n3ds
{
	namespace emotes
	{
		enum class Face : uint8_t { SONIC = 0, TAILS, KNUCKLES };

		// "characters" as the game counts them (0 Sonic & Tails, 1 Sonic, 2 Tails, 3 Knuckles, 4 Knuckles & Tails); any other, from a
		// mod with more characters, gets Sonic's face
		Face getFace(uint8_t characters);

		const char* getText(uint8_t emote);			// Like "NICE!"

		// Into "size" x "size" pixels, ABGR8888 with straight alpha. "emote" from 0 to friends::NUM_EMOTES - 1
		// A look that's set makes it Sonic's in other colors
		void paint(uint32_t* outPixels, int size, Face face, uint8_t emote, const Look& look = Look());
	}
}

#endif
