/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's castle that belongs to Wawario - a crooked courtyard by night, and the inside of its clock tower.
*	Its ground gets built like the one of the snow zone, see there; what's in here is how it looks
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSnowZone.h"


namespace n3ds
{
	namespace castlezone
	{
		// The same as in "N3DSTuneZone", for the courtyard and the tower
		const uint16_t* getColors(bool isTower, bool isDark);
		std::vector<uint8_t> paintTexture(bool isTower, int simple);		// Two of them, the second one is for where "isOther" says so
		bool isOther(int x, int y, bool isTower, int simple);

		// The yard's stones or the tower's plates, in blocks of 16 pixels. They repeat after "outSize" pixels (but with "simple" 2 only from left to right)
		struct Stone { int8_t mX, mY, mWidth, mHeight; };
		const Stone* getStones(bool isTower, int simple, int& outNumber, int& outSize);

		uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isTower, int simple, const std::vector<uint8_t>& texture);
		uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isTower);
		uint8_t getHangingColor(int x, int down, bool isTower);
		std::vector<uint8_t> paintBarrelPatterns(bool isTower);

		// What the game itself has got for such a place: only the player's ROM can show it. Without it, there's something painted instead
		enum class Real : uint8_t { BIG_BUSH, BUSH, HEDGE, LONG_HEDGE, FERN, MASK_PILLAR, COLUMN, PALM, _NUM };
		typedef bool (*RealArt)(Real what, snowzone::Picture& outPicture);
		void setRealArt(RealArt function);

		snowzone::Picture paintDecor(int kind, bool isTower);
		snowzone::Layer paintLayer(int index, bool isTower);
	}
}

#endif
