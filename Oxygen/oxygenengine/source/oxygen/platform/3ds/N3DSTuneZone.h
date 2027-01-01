/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's zone made of music - a garden with piano keys below the grass, and the inside of a giant
*	music box. Its ground gets built like the one of the snow zone, see there; what's in here is how it looks
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSnowZone.h"


namespace n3ds
{
	namespace tunezone
	{
		const uint16_t* getColors(bool isBox, bool isDark);
		std::vector<uint8_t> paintTexture(bool isBox);		// 64 x 64, for the inside of the ground; in the garden, there are two of them that take turns, a third one for deep down and boards for where no whole block has room
		int getSheet(int x, int y, int simple);				// Which one of them: 0, 1, or 3 for the boards
		int getBoxSheet(int x, int y, int simple);			// The same for the two of the music box

		// One pixel each: by how far it is to the open air, see "N3DSSnowZone"
		// What the garden's ground is made of in one place
		enum Wood : uint8_t { WOOD_DEEP = 0x01, WOOD_BOARDS = 0x02, WOOD_LEFT_OF_BLOCK = 0x04, WOOD_ON_BLOCK = 0x08, WOOD_IN_SHADOW = 0x10 };
		uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isBox, uint8_t wood, int simple, const std::vector<uint8_t>& texture);
		uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isBox);
		uint8_t getHangingColor(int x, int down, bool isBox);

		snowzone::Picture paintDecor(int kind, bool isBox);
		snowzone::Layer paintLayer(int index, bool isBox);

		// What the hills' owner has as platforms: 64 x 64, put together from patterns that get used more than once
		static const int FIRST_DRUM_PATTERN = 1;
		static const int NUM_DRUM_PATTERNS = 24;
		std::vector<uint8_t> paintDrumPatterns(bool isBox);		// 32 bytes each

		// The ground is a piano: which of its keys is there, from 0 to 6
		int getKey(int x);
	}
}

#endif
