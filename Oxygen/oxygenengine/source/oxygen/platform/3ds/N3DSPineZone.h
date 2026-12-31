/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how the Act Machine's snow zone looks. The way Sonic 3 paints things: few colors, hard edges, faces that catch the
*	light, and no checkerboards. All of it is painted here, nothing comes from the game
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSnowZone.h"


namespace n3ds
{
	namespace pinezone
	{
		// The same as in "N3DSTuneZone", for the forest and the cave
		const uint16_t* getColors(bool isCave, bool isDark);
		std::vector<uint8_t> paintTexture(bool isCave, int simple);
		uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isDeep, bool isCave, int simple, const std::vector<uint8_t>& texture);
		uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isCave);
		uint8_t getHangingColor(int x, int down, bool isCave);

		snowzone::Picture paintDecor(int kind, bool isCave);
		snowzone::Layer paintLayer(int index, bool isCave);

		// What the ziplines and the ski lifts are made of
		enum class RidePart : uint8_t { WOOD = 0, WOOD_TOP, STEEL, STEEL_TOP, WHEEL, WHEEL_TURNED, CHAIR, _NUM };
		snowzone::Picture paintRidePart(RidePart part, int& outX, int& outY);		// Where its middle is; for the ones that hang on it, that's the cable
		static const int MAST_HEIGHT = 32;				// Of a piece of wood or steel, they repeat themselves
		snowzone::Picture paintCable(int down);			// 16 pixels to the right, and so many down (or up, if it's less than 0). The middle is where it begins
	}
}

#endif
