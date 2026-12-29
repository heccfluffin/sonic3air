/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the maps of Eggspionage look like
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSRomSprites.h"
#include "oxygen/platform/3ds/N3DSSpyGame.h"


namespace n3ds
{
	namespace spygame
	{
		// Which places from the acts the rooms of a map are made of
		struct MapArt
		{
			struct Batch
			{
				uint8 mZone;
				uint8 mAct;
				const romsprites::LevelPiece* mPieces;
				size_t mCount;
				int mRooms[6];			// Below each other in the bitmap
				int mNumRooms;
			};
			const Batch* mBatches;
			size_t mNumBatches;
			uint8 mSkyZone;
			uint8 mSkyAct;
			const romsprites::LevelPiece* mSky;		// 512 x 128
			uint32 mWalls;							// Their color
			bool mHasStars;
		};
		const MapArt& getMapArt(int index);
		romsprites::LevelPiece getBody(uint8 zone, uint8 act);		// 128 x 128 of what's inside of its ground
	}
}

#endif
