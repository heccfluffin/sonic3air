/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSCastleArt.h"
#include "sonic3air/menu/N3DSRomSprites.h"
#include "oxygen/platform/3ds/N3DSCastleZone.h"


namespace n3ds
{
	namespace castleart
	{
		namespace
		{
			using castlezone::Real;

			// Where they are: zone, act, position and size
			struct Place
			{
				uint8 mZone, mAct;
				int16 mX, mY, mWidth, mHeight;
			};
			const Place PLACES[(int)Real::_NUM] =
			{
				{ 2, 0,  4864,  30, 128, 98 },		// A big bush between two stumps, in the Marble Garden
				{ 2, 0,  8736, 176,  72, 58 },		// The same kind, alone
				{ 0, 0, 10112, 584, 118, 50 },		// Angel Island's hedges
				{ 0, 0, 10496, 550, 262, 66 },
				{ 0, 0,  8098, 544,  72, 48 },
				{ 2, 0,  4608, 1072, 64, 80 },		// They look at everybody who walks by
				{ 2, 0,  5504, 1792, 58, 160 },
				{ 2, 0,  5522, 128,  94, 72 }
			};

			Bitmap gBitmaps[3];		// Per zone, only while painting

			bool paint(Real what, snowzone::Picture& outPicture)
			{
				// Unpacking a zone takes a while, so everything from the same one gets painted together
				const Place& place = PLACES[(int)what];
				if (gBitmaps[place.mZone].empty())
				{
					romsprites::LevelPiece pieces[(int)Real::_NUM];
					int number = 0, width = 1, height = 0;
					for (const Place& other : PLACES)
					{
						if (other.mZone != place.mZone)
							continue;
						pieces[number].mSourceX = other.mX;
						pieces[number].mSourceY = other.mY;
						pieces[number].mTarget = Recti(0, height, other.mWidth, other.mHeight);
						height += other.mHeight;
						width = std::max<int>(width, other.mWidth);
						++number;
					}
					Bitmap& target = gBitmaps[place.mZone];
					if (!romsprites::drawLevelPieces(place.mZone, place.mAct, pieces, (size_t)number, width, height, target, 0) || target.getWidth() < width || target.getHeight() < height)
					{
						target.clear();
						return false;
					}
				}
				const Bitmap& bitmap = gBitmaps[place.mZone];
				int top = 0;
				for (const Place* other = PLACES; other != &place; ++other)
					top += (other->mZone == place.mZone) ? other->mHeight : 0;
				outPicture.mWidth = place.mWidth;
				outPicture.mHeight = place.mHeight;
				outPicture.mPixels.resize((size_t)(place.mWidth * place.mHeight));
				for (int y = 0; y < place.mHeight; ++y)
				{
					for (int x = 0; x < place.mWidth; ++x)
						outPicture.mPixels[(size_t)(y * place.mWidth + x)] = bitmap.getPixel(x, top + y);
				}
				return true;
			}
		}

		void connect()  { castlezone::setRealArt(&paint); }

		void release()
		{
			for (Bitmap& bitmap : gBitmaps)
				bitmap.clear();
		}
	}
}

#endif
