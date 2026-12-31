/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's snow zone - a forest of snowy pine trees, and the ice cave behind it. It borrows how IceCap's
*	land goes up and down, but all of what there is to see is painted here, pixel by pixel: ground, trees, crystals and backgrounds
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMadeAct.h"

#include <functional>


namespace n3ds
{
	namespace snowzone
	{
		// The zone made of music gets built in here as well, but with the looks from "N3DSTuneZone"
		inline bool isTune(madeact::Act::Snow look)  { return look == madeact::Act::Snow::GARDEN || look == madeact::Act::Snow::BOX; }
		inline bool isCastle(madeact::Act::Snow look)  { return look == madeact::Act::Snow::COURTYARD || look == madeact::Act::Snow::TOWER; }

		static const int FIRST_BLOCK = 1;
		static const int LAST_BLOCK = 0x2ff;

		// The act's blocks as the zone knows them: how much of a pixel column is solid from the bottom up (negative: from the top down)
		struct Source
		{
			const int8_t* mSolid = nullptr;			// 16 for each of the 0x400 blocks
			const uint8_t* mShapes = nullptr;		// The number of the shape for each block, two bytes each (for both ways through a loop)
			const std::vector<bool>* mUsedPatterns = nullptr;	// Not to be touched
		};

		// Paints the land. All blocks get replaced: afterwards, they're only good together with the act's new patterns, shapes and colors
		bool paintLand(madeact::Act& act, const Source& source, madeact::Act::Snow look);

		// What stands around there
		void addDecors(madeact::Act& act, uint32_t seed, madeact::Act::Snow look);

		// Springs, monitors and the like are flat, but the hills aren't: they move to the flattest place around, and snow piles up where there's still a gap
		void seatObjects(madeact::Act& act);

		// Ziplines and ski lifts, wherever there's a free way for them. Nobody needs them to get to the goal
		bool addCables(madeact::Act& act, uint32_t seed);		// False if there's a chasm that nobody could get across
		int getChainRoom(const madeact::Act& act, const madeact::Cable& cable, int x);		// How much of a zipline's chain can be out there, up to CABLE_CHAIN

		struct Picture
		{
			int mWidth = 0, mHeight = 0;
			std::vector<uint32_t> mPixels;			// 0xaabbggrr
		};
		static const int NUM_DECORS = 12;		// For each of the two acts. The last three are only in the castle
		static const int NUM_USUAL_DECORS = 10;
		static const int SNOWMAN = 8;				// Only in the forest
		static const int DRIFT = 9;					// Not in the other zones made this way. It's in front of what stands in it
		Picture paintDecor(int kind, madeact::Act::Snow look);	// Stands on the middle of its lower edge

		// The background, from the back to the front
		static const int NUM_LAYERS = 4;
		struct Layer
		{
			Picture mPicture;						// Starts over after its width
			int mY = 0;								// On a screen of 256 pixels
			int mSpeed = 0;							// Of 256, compared to the foreground
		};
		Layer paintLayer(int index, madeact::Act::Snow look);

		const uint16_t* getColors(madeact::Act::Snow look, bool isDark);		// 16 of them, as the Mega Drive wants them
	}
}

#endif
