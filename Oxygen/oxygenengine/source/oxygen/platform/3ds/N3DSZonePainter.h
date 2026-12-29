/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the Act Machine's own zones are painted with
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSnowZone.h"

#include <algorithm>


namespace n3ds
{
	namespace snowzone
	{
		struct Dice
		{
			uint32_t mState;
			explicit Dice(uint32_t seed) : mState((seed ^ 0x736e6f77u) * 2654435761u | 1)  { for (int k = 0; k < 4; ++k) next(); }
			uint32_t next()
			{
				mState ^= mState << 13;
				mState ^= mState >> 17;
				mState ^= mState << 5;
				return mState >> 4;
			}
			int get(int range)					{ return (int)(next() % (uint32_t)range); }
			int between(int from, int to)		{ return from + get(to - from + 1); }
		};

		inline uint32_t rgb(int r, int g, int b)  { return 0xff000000u | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r; }

		struct Canvas
		{
			Picture& mPicture;
			bool mWraps;

			void create(int width, int height)
			{
				mPicture.mWidth = width;
				mPicture.mHeight = height;
				mPicture.mPixels.assign((size_t)(width * height), 0);
			}
			void set(int x, int y, uint32_t color)
			{
				if (mWraps)
					x = (x % mPicture.mWidth + mPicture.mWidth) % mPicture.mWidth;
				if (x >= 0 && y >= 0 && x < mPicture.mWidth && y < mPicture.mHeight)
					mPicture.mPixels[(size_t)(y * mPicture.mWidth + x)] = color;
			}
			uint32_t get(int x, int y) const
			{
				if (mWraps)
					x = (x % mPicture.mWidth + mPicture.mWidth) % mPicture.mWidth;
				return (x >= 0 && y >= 0 && x < mPicture.mWidth && y < mPicture.mHeight) ? mPicture.mPixels[(size_t)(y * mPicture.mWidth + x)] : 0;
			}
			// A dark line all around it
			void outline(uint32_t color)
			{
				const std::vector<uint32_t> before = mPicture.mPixels;
				const auto isThere = [&](int x, int y)  { return x >= 0 && y >= 0 && x < mPicture.mWidth && y < mPicture.mHeight && before[(size_t)(y * mPicture.mWidth + x)] != 0; };
				for (int y = 0; y < mPicture.mHeight; ++y)
				{
					for (int x = 0; x < mPicture.mWidth; ++x)
					{
						if (!isThere(x, y) && (isThere(x - 1, y) || isThere(x + 1, y) || isThere(x, y - 1) || isThere(x, y + 1)))
							set(x, y, color);
					}
				}
			}
			// From one color to the next one, in steps like on the Mega Drive, with a pattern in between
			void gradient(const uint32_t* colors, int count, int height)
			{
				for (int y = 0; y < height; ++y)
				{
					const float position = (float)y / (float)height * (float)(count - 1);
					const int first = std::min((int)position, count - 2);
					const float rest = position - (float)first;
					for (int x = 0; x < mPicture.mWidth; ++x)
					{
						static const float PATTERN[4][4] = { { 0.03f, 0.53f, 0.16f, 0.66f }, { 0.78f, 0.28f, 0.91f, 0.41f }, { 0.22f, 0.72f, 0.09f, 0.59f }, { 0.97f, 0.47f, 0.84f, 0.34f } };
						set(x, y, colors[(rest > 0.25f + PATTERN[y & 3][x & 3] * 0.5f) ? (first + 1) : first]);
					}
				}
			}
		};
	}
}

#endif
