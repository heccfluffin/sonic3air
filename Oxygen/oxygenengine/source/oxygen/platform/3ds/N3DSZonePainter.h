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
#include <cmath>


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
			// The last step for what stands around: only colors the Mega Drive has, and around it each part's own dark shade instead of one line for all of it
			void finish()
			{
				for (uint32_t& pixel : mPicture.mPixels)
				{
					if (pixel == 0)
						continue;
					uint32_t result = pixel & 0xff000000;
					for (int shift = 0; shift < 24; shift += 8)
						result |= std::min((((pixel >> shift) & 0xff) + 17) / 34, (uint32_t)7) * 34 << shift;
					pixel = result;
				}
				const std::vector<uint32_t> before = mPicture.mPixels;
				const auto get = [&](int x, int y)  { return (x >= 0 && y >= 0 && x < mPicture.mWidth && y < mPicture.mHeight) ? before[(size_t)(y * mPicture.mWidth + x)] : 0; };
				for (int y = 0; y < mPicture.mHeight; ++y)
				{
					for (int x = 0; x < mPicture.mWidth; ++x)
					{
						if (get(x, y) != 0)
							continue;
						uint32_t next = 0;
						for (const uint32_t pixel : { get(x, y - 1), get(x - 1, y), get(x + 1, y), get(x, y + 1) })
						{
							if (next == 0)
								next = pixel;
						}
						if (next == 0)
							continue;
						uint32_t result = next & 0xff000000;
						const uint32_t strongest = std::max(std::max((next >> 16) & 0xff, (next >> 8) & 0xff), std::max(next & 0xff, (uint32_t)1));
						for (int shift = 0; shift < 24; shift += 8)
						{
							// As strong as the others: that's gray, and its shadow is blue like the chrome in the game
							const uint32_t part = (next >> shift) & 0xff;
							result |= ((part * 10 < strongest * 6) ? 0 : (shift == 16) ? 68 : 34) << shift;
						}
						set(x, y, result);
					}
				}
			}
			// A box made of planks: a light edge on each of them, a dark gap to the next one, and short streaks in the wood
			template<typename SHADES>
			void planks(int x, int y, int width, int height, int size, bool isUpright, const SHADES& shades, int seed = 0)
			{
				const int length = isUpright ? height : width, across = isUpright ? width : height;
				const auto put = [&](int along, int line, uint32_t color)  { set(x + (isUpright ? line : along), y + (isUpright ? along : line), color); };
				for (int line = 0; line < across; ++line)
				{
					const int plank = line / size, inside = line % size, thick = std::min(size, across - plank * size);
					for (int along = 0; along < length; ++along)
						put(along, line, (inside == 0) ? shades.mBright : (inside == thick - 1) ? shades.mDeep : (inside == thick - 2) ? shades.mDark : shades.mMiddle);
					if (inside < 2 || inside > thick - 4)
						continue;
					uint32_t state = (uint32_t)(seed * 31 + line * 7 + 5) * 2654435761u;
					for (int along = 2 + (int)((state >> 20) % 9); along < length - 4; )
					{
						state = state * 1664525u + 1013904223u;
						const int streak = 3 + (int)((state >> 24) % 9);
						for (int k = 0; k < streak && along + k < length - 2; ++k)
							put(along + k, line, ((state >> 16) & 3) ? shades.mDark : shades.mBright);
						along += streak + 5 + (int)((state >> 12) % 12);
					}
				}
			}
			// Thick teeth, a ring around it, holes to make it lighter, and a hub with a bolt
			template<typename SHADES, typename OTHER>
			void cog(int middle, int center, float radius, int teeth, float turn, const SHADES& shades, const OTHER& bolt)
			{
				const int reach = (int)radius + 2;
				const float tooth = std::max(radius * 0.19f, 2.5f);
				const int holes = (radius > 24.0f) ? 5 : 4;
				for (int y = -reach; y <= reach; ++y)
				{
					for (int x = -reach; x <= reach; ++x)
					{
						const float away = std::sqrt((float)(x * x + y * y));
						const float angle = std::atan2((float)y, (float)x) + turn;
						const float side = std::cos(angle * (float)teeth);
						if (away > ((side > -0.05f - 0.25f * (radius - away) / tooth) ? radius : (radius - tooth)))
							continue;
						const float light = (away < 0.5f) ? 0.0f : -((float)x * 0.64f + (float)y * 0.77f) / away;		// Of an edge that looks outward here
						const auto edge = [&](float facing)  { return (facing > 0.55f) ? shades.mLight : (facing > 0.0f) ? shades.mBright : (facing > -0.55f) ? shades.mDark : shades.mDeep; };
						uint32_t color = ((float)x + (float)y < -radius * 0.25f) ? shades.mBright : ((float)x + (float)y < radius * 0.75f) ? shades.mMiddle : shades.mDark;
						const float share = away / radius;
						if (away > radius - 1.5f)
							color = edge(light);
						else if (away > radius - tooth && side < 0.35f)
							color = shades.mDark;
						else if (share > 0.70f && share < 0.70f + 1.3f / radius)
							color = edge(-light);
						else if (share > 0.24f && share < 0.70f)
						{
							const float pace = 6.2831853f / (float)holes;
							const float near = std::floor((angle + 10.0f * pace) / pace + 0.5f) * pace - 10.0f * pace - turn;
							const float holeX = (float)x - std::cos(near) * radius * 0.47f, holeY = (float)y - std::sin(near) * radius * 0.47f;
							const float hole = std::sqrt(holeX * holeX + holeY * holeY), size = radius * 0.17f;
							if (radius > 12.0f && hole < size + 1.2f)
								color = (hole >= size) ? ((holeX + holeY > 0.0f) ? shades.mLight : shades.mDark) : (holeX + holeY < -size * 0.35f) ? shades.mDeep : shades.mDark;
						}
						else if (share <= 0.24f)
						{
							const float hub = away / (radius * 0.24f);
							color = (hub > 0.72f) ? shades.mDeep : (light * hub > 0.25f) ? bolt.mLight : (light * hub > -0.2f) ? bolt.mBright : bolt.mDark;
						}
						set(middle + x, center + y, color);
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
