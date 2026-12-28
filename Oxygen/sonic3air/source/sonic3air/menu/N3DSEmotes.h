/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the faces of the emotes that friends nearby send each other, drawn right here for Sonic, Tails, Knuckles and
*	the characters that mods add most often
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <cstdint>
#include <string>


namespace n3ds
{
	namespace emotes
	{
		enum class Face : uint8_t { SONIC = 0, TAILS, KNUCKLES, AMY, MIGHTY, RAY, CREAM, ROUGE, METAL, MECHA, FANG, EGGMAN, SHADOW, SILVER, BLAZE, ESPIO, VECTOR, NORBERT, _NUM };

		// "characters" as the game counts them (0 Sonic & Tails, 1 Sonic, 2 Tails, 3 Knuckles, 4 Knuckles & Tails); any other, from a
		// mod with more characters, gets Sonic's face
		Face getFace(uint8_t characters);

		// By a name as mods write it, like "JUWL-Mighty", "CHARACTER_3D2DSHADOW" or "MISCfit Cream". SONIC if it's nobody with a face of
		// their own here
		Face findFace(const std::string& name);
		const char* getName(Face face);
		uint32_t getMainColor(Face face);			// ABGR8888

		const char* getText(uint8_t emote);			// Like "NICE!"

		// Into "size" x "size" pixels, ABGR8888 with straight alpha. "emote" from 0 to friends::NUM_EMOTES - 1
		// A look that's set makes it the face that belongs to its name, or else Sonic's in other colors
		void paint(uint32_t* outPixels, int size, Face face, uint8_t emote, const Look& look = Look());

		// The same with a little picture that a mod has for its character (ABGR8888, usually 16 x 16), in a frame
		void paintPortrait(uint32_t* outPixels, int size, const uint32_t* picture, int width, int height, uint8_t emote, uint32_t frameColor);
	}
}

#endif
