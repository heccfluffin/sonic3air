/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the maps of the Escape Zone, the way out of the exploding Death Egg at the end of a Doom challenge. Each one
*	is put together from rooms made by hand out of the 128 x 128 pixel pieces ("chunks") of Death Egg 1.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstdint>
#include <vector>


namespace n3ds
{
	namespace escapemaps
	{
		static const int NUM_THEMES = 5;
		static const int NUM_ROWS = 32;			// Like Death Egg 1
		static const int NUM_ROOMS = 20;

		struct Object
		{
			int16_t mX, mY;
			uint8_t mType;			// In S&K's object list
			uint8_t mSubtype;
		};
		struct Ring
		{
			int16_t mX, mY;
		};
		struct Map
		{
			const char* mName = "";
			int mColumns = 0;
			std::vector<uint8_t> mPieces;		// Row by row
			std::vector<Object> mObjects;		// From left to right, like the rings
			std::vector<Ring> mRings;
			std::vector<int> mRooms;
			int mGateX = 0;						// Out in the open: made it
			int mLastStretchX = 0;
			int mMeltdownX = 0;					// Halfway: from there on, it gets worse
		};

		// The game has 4 KB for a layout. Rows that are the same only need to be there once
		static const int MAX_LAYOUT_SIZE = 0x1000;
		static const int BACKGROUND_COLUMNS = 3;
		static const int BACKGROUND_ROWS = 2;
		int getLayoutSize(const std::vector<uint8_t>& pieces, int columns);

		Map build(int theme, uint32_t seed);
		int getThemeOfDay(uint32_t date);		// YYYYMMDD: another one each month, as Doom days are about that rare
	}
}

#endif
