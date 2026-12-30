/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Act Machine's snow zone (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSSnowZone.h"
#include "oxygen/platform/3ds/N3DSTuneZone.h"
#include "oxygen/platform/3ds/N3DSCastleZone.h"
#include "oxygen/platform/3ds/N3DSZonePainter.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>


namespace n3ds
{
	namespace snowzone
	{
		namespace
		{
			using madeact::Act;
			using madeact::BLOCK;
			using madeact::NUM_ROWS;
			const int BLOCKS = madeact::PIECE / BLOCK;

			// ----- The land -----

			// The last four change all the time on their own: only for what twinkles
			const uint16_t FOREST_COLORS[16] = { 0x000, 0xeee, 0xecc, 0xeca, 0xc86, 0x668, 0x446, 0x224, 0x202, 0x642, 0x864, 0x8ac, 0x0e8, 0x2ea, 0xe62, 0xe40 };
			const uint16_t CAVE_COLORS[16] =   { 0x000, 0xeee, 0xeec, 0xec8, 0xea4, 0xc82, 0xa42, 0x622, 0x402, 0xe8a, 0xa46, 0xece, 0x0e8, 0x2ea, 0xe62, 0xe40 };

			// The same deep down in the ground: that's where the light doesn't get to
			const uint16_t DARK_FOREST_COLORS[16] = { 0x000, 0xc86, 0xc86, 0x668, 0x446, 0x446, 0x224, 0x202, 0x202, 0x422, 0x642, 0x668, 0x446, 0x446, 0xa42, 0xa42 };
			const uint16_t DARK_CAVE_COLORS[16] =   { 0x000, 0xec8, 0xea4, 0xc82, 0xa42, 0x822, 0x622, 0x402, 0x200, 0xa46, 0x824, 0xe8a, 0xa42, 0xa42, 0xa42, 0xa42 };

			const int TEXTURE = 64;
			typedef std::vector<uint8_t> Texture;		// 64 x 64, repeats itself in all directions

			struct TextureCanvas
			{
				Texture& mTexture;
				uint8_t& at(int x, int y)  { return mTexture[(size_t)((y & (TEXTURE - 1)) * TEXTURE + (x & (TEXTURE - 1)))]; }
			};

			// Frozen earth with round stones in it
			Texture paintEarth()
			{
				Texture texture((size_t)(TEXTURE * TEXTURE), 7);
				TextureCanvas canvas { texture };
				Dice dice(11);
				for (int k = 0; k < 70; ++k)
				{
					const int x = dice.get(64), y = dice.get(64), length = dice.between(2, 5);
					for (int i = 0; i < length; ++i)
						canvas.at(x + i, y) = (k % 3 == 0) ? 6 : 8;
				}
				struct Stone { int mX, mY, mWidth, mHeight; };
				static const Stone STONES[] = { { 13, 11, 11, 8 }, { 42, 7, 9, 6 }, { 58, 22, 8, 7 }, { 31, 27, 12, 9 }, { 8, 34, 7, 6 }, { 51, 43, 11, 8 }, { 23, 49, 9, 7 }, { 3, 55, 6, 5 }, { 38, 59, 6, 4 }, { 40, 42, 3, 3 }, { 19, 24, 3, 3 }, { 58, 57, 3, 2 } };
				for (const Stone& stone : STONES)
				{
					for (int y = -stone.mHeight - 1; y <= stone.mHeight + 1; ++y)
					{
						for (int x = -stone.mWidth - 1; x <= stone.mWidth + 1; ++x)
						{
							const float across = (float)x / ((float)stone.mWidth + 0.4f), down = (float)y / ((float)stone.mHeight + 0.4f);
							const float distance = across * across * across * across * 0.35f + across * across * 0.65f + down * down * down * down * 0.35f + down * down * 0.65f;
							const float outer = (float)(x * x) / (float)((stone.mWidth + 1) * (stone.mWidth + 1)) + (float)(y * y) / (float)((stone.mHeight + 1) * (stone.mHeight + 1));
							if (distance <= 1.0f)
							{
								const float light = -across * 0.55f - down * 0.85f;
								uint8_t color = 6;
								if (light > 0.62f && distance < 0.86f)
									color = 11;
								else if (light > 0.18f || (light > 0.05f && ((x + y) & 1) == 0))
									color = 5;
								else if (light < -0.62f)
									color = 7;
								if (stone.mWidth < 5 && color == 11)
									color = 5;
								canvas.at(stone.mX + x, stone.mY + y) = color;
							}
							else if (outer <= 1.15f)
								canvas.at(stone.mX + x, stone.mY + y) = 8;
						}
					}
				}
				return texture;
			}

			// Big crystals of ice, each with its own light
			Texture paintIce()
			{
				Texture texture((size_t)(TEXTURE * TEXTURE), 6);
				// The nearest of some points decides; and the line in the middle of two of them is an edge
				static const int POINTS[][2] = { { 9, 8 }, { 34, 4 }, { 55, 15 }, { 22, 23 }, { 43, 30 }, { 4, 37 }, { 25, 45 }, { 58, 46 }, { 42, 55 }, { 11, 58 } };
				static const uint8_t SHADES[][3] = { { 5, 6, 4 }, { 6, 7, 5 }, { 5, 6, 4 }, { 6, 7, 5 }, { 5, 6, 3 }, { 6, 7, 10 }, { 5, 6, 4 }, { 6, 7, 5 }, { 10, 7, 9 }, { 5, 6, 4 } };
				const int COUNT = (int)(sizeof(POINTS) / sizeof(POINTS[0]));
				for (int y = 0; y < TEXTURE; ++y)
				{
					for (int x = 0; x < TEXTURE; ++x)
					{
						int best = 0;
						float nearest = 1e9f, second = 1e9f;
						int offsetX = 0, offsetY = 0;
						for (int k = 0; k < COUNT; ++k)
						{
							int dx = (x - POINTS[k][0] + 96) % TEXTURE - 32;
							int dy = (y - POINTS[k][1] + 96) % TEXTURE - 32;
							const float distance = std::abs((float)dx * 1.05f + (float)dy * 0.35f) + std::abs((float)dy * 0.95f - (float)dx * 0.3f);
							if (distance < nearest)
							{
								second = nearest;
								nearest = distance;
								best = k;
								offsetX = dx;
								offsetY = dy;
							}
							else
								second = std::min(second, distance);
						}
						const float edge = second - nearest;
						uint8_t color = SHADES[best][(offsetX + offsetY * 2 < 0) ? 0 : 1];
						if (edge < 1.6f)
							color = 8;
						else if (edge < 3.6f && offsetX + offsetY < 0)
							color = SHADES[best][2];
						else if (offsetX - offsetY == -3 && std::abs(offsetY) < 6)
							color = SHADES[best][2];
						texture[(size_t)(y * TEXTURE + x)] = color;
					}
				}
				// What twinkles
				TextureCanvas canvas { texture };
				static const int GLINTS[][2] = { { 31, 1 }, { 40, 25 }, { 53, 41 }, { 7, 53 } };
				for (const auto& glint : GLINTS)
				{
					canvas.at(glint[0], glint[1]) = 1;
					for (int k = -1; k <= 1; k += 2)
					{
						canvas.at(glint[0] + k, glint[1]) = 3;
						canvas.at(glint[0], glint[1] + k) = 3;
					}
				}
				return texture;
			}

			// How thick the snow is, and what hangs down from it: both repeat themselves after 64 pixels
			int getSnow(int x, bool isCave)
			{
				static const int8_t FOREST[64] = { 11, 11, 12, 13, 15, 17, 18, 18, 17, 15, 13, 12, 11, 11, 10, 10, 11, 12, 14, 15, 16, 16, 15, 13, 11, 10, 10, 10, 11, 13, 16, 19,
												   21, 22, 21, 19, 16, 13, 12, 11, 11, 11, 12, 12, 14, 16, 17, 17, 16, 14, 12, 10, 10, 9, 9, 10, 11, 13, 14, 15, 14, 13, 12, 11 };
				static const int8_t CAVE[64] = { 5, 5, 6, 6, 7, 8, 10, 8, 7, 6, 5, 5, 5, 6, 6, 7, 6, 6, 5, 5, 6, 7, 9, 12, 9, 7, 6, 5, 5, 5, 6, 6,
												 6, 6, 5, 5, 5, 6, 7, 8, 7, 6, 6, 5, 5, 6, 8, 11, 14, 11, 8, 6, 5, 5, 5, 5, 6, 7, 7, 6, 6, 5, 5, 5 };
				return isCave ? CAVE[x & 63] : (FOREST[x & 63] + 3);
			}
			int getIcicle(int x, bool isCave)
			{
				// Each of them gets thinner towards its end
				struct Icicle { int mX, mWidth, mLength; };
				static const Icicle FOREST[] = { { 5, 2, 6 }, { 12, 2, 9 }, { 21, 3, 13 }, { 28, 2, 5 }, { 37, 2, 8 }, { 45, 3, 11 }, { 52, 2, 6 }, { 59, 2, 10 } };
				static const Icicle CAVE[] = { { 4, 3, 13 }, { 11, 2, 7 }, { 18, 4, 22 }, { 26, 2, 9 }, { 33, 3, 15 }, { 40, 2, 6 }, { 48, 4, 26 }, { 55, 2, 10 }, { 61, 2, 14 } };
				const int position = x & 63;
				int length = 0;
				for (int k = 0; k < (isCave ? 9 : 8); ++k)
				{
					const Icicle& icicle = isCave ? CAVE[k] : FOREST[k];
					const int distance = std::abs(position - icicle.mX);
					if (distance <= icicle.mWidth)
						length = std::max(length, icicle.mLength * (icicle.mWidth + 1 - distance) / (icicle.mWidth + 1));
				}
				return length;
			}

			const int NONE = 99;

			// One pixel of the land, by how far it is to the open air
			uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isCave, int simple, const Texture& texture)
			{
				const int snow = getSnow((simple >= 2) ? ((x & 15) + 28) : x, isCave);
				if (fromTop < snow)
				{
					const int left = snow - fromTop;
					if (left == 1)
						return isCave ? 4 : 4;
					if (left <= 3)
						return 3;
					if (left <= (isCave ? 4 : 6))
						return ((x + y) & 1) ? 2 : (left <= 4 ? 3 : 2);
					// Little bumps in it
					if (!isCave && fromTop >= 3 && ((x * 7 + (x >> 4) * 3) & 31) < 4 && fromTop < 5)
						return 2;
					return 1;
				}
				if (fromTop == snow)
					return 8;
				if (fromBottom == 0 || fromSide == 0)
					return 8;
				if (fromBottom <= 2)
					return isCave ? 7 : 7;
				if (fromSide <= 2)
					return isLeftSide ? (isCave ? 4 : 5) : (isCave ? 6 : 7);
				if (fromSide == 3 && fromTop > snow + 3)
					return isLeftSide ? (isCave ? 5 : 6) : 8;
				uint8_t color = texture[(size_t)((y & (TEXTURE - 1)) * TEXTURE + (x & (TEXTURE - 1)))];
				// Brighter right below the snow
				const int deep = fromTop - snow;
				if (deep <= 2)
					return isCave ? 7 : 8;
				if (deep < 14 && fromTop < NONE - 30 && simple == 0)
				{
					const bool isDither = (deep >= 9) && (((x + y) & 1) != 0);
					if (!isDither)
					{
						if (isCave)
							return (color == 8) ? 7 : (color == 7) ? 6 : (color == 6) ? 5 : (color == 5) ? 4 : color;
						return (color == 8) ? 7 : (color == 7) ? 6 : (color == 6) ? 5 : color;
					}
				}
				return color;
			}

			// The ones to jump through from below: a log with snow on it, or a sheet of ice
			const int THICK = 17;
			uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isCave)
			{
				if (isCave)
				{
					if (fromTop < 3)
						return (fromTop == 2 && ((x >> 1) & 3) == 0) ? 2 : 1;
					if (fromTop < THICK - 5)
					{
						if (fromSide == 0)
							return 8;
						const int stripe = (x + fromTop * 2) & 31;
						return (fromTop == THICK - 6) ? 7 : (stripe < 3) ? 2 : (stripe < 5) ? 3 : (fromTop < 7) ? 4 : 5;
					}
					const int hanging = getIcicle(x, true) - (fromTop - (THICK - 5));
					return (hanging <= 0) ? 0 : (hanging <= 2) ? 2 : ((x & 1) ? 3 : 4);
				}
				const int snow = 4 + getSnow(x, false) / 5;
				if (fromTop < snow)
					return (snow - fromTop <= 1) ? 4 : (snow - fromTop <= 2) ? 3 : 1;
				if (fromTop < THICK)
				{
					if (fromSide == 0 || fromTop == THICK - 1)
						return 8;
					// Bark
					const int down = fromTop - 5;
					const int grain = (x * 3 + down * 11 + ((x >> 3) & 1) * 5) & 31;
					return (fromTop == snow) ? 8 : (down >= 9) ? 7 : (grain < 3) ? 8 : (grain < 7 && down < 6) ? 11 : (down < 5) ? 5 : 6;
				}
				const int hanging = getIcicle(x, false) - (fromTop - THICK) - 3;
				return (hanging <= 0) ? 0 : (hanging <= 1) ? 1 : ((x & 1) ? 2 : 3);
			}
		}

		const uint16_t* getColors(Act::Snow look, bool isDark)
		{
			if (isCastle(look))
				return castlezone::getColors(look == Act::Snow::TOWER, isDark);
			if (isTune(look))
				return tunezone::getColors(look == Act::Snow::BOX, isDark);
			const bool isCave = (look == Act::Snow::CAVE);
			return isDark ? (isCave ? DARK_CAVE_COLORS : DARK_FOREST_COLORS) : (isCave ? CAVE_COLORS : FOREST_COLORS);
		}

		static bool paintLand(Act& act, const Source& source, Act::Snow look, int simple)
		{
			const bool isCave = (look == Act::Snow::CAVE);
			const bool isMusic = isTune(look);
			const bool isOld = isCastle(look);
			const bool isBox = (look == Act::Snow::BOX || look == Act::Snow::TOWER);
			const int width = act.mColumns * BLOCKS;
			const int height = NUM_ROWS * BLOCKS;
			Texture texture = isOld ? castlezone::paintTexture(isBox) : isMusic ? tunezone::paintTexture(isBox) : isCave ? paintIce() : paintEarth();
			if (simple >= 2)
			{
				// A quarter of it, with the seams out of sight: mirrored, the patterns can be used twice
				for (int y = 0; y < TEXTURE; ++y)
				{
					for (int x = TEXTURE / 2; x < TEXTURE; ++x)
						texture[(size_t)(y * TEXTURE + x)] = texture[(size_t)(y * TEXTURE + TEXTURE - 1 - x)];
				}
				// And even upside down
				for (int y = TEXTURE / 2; y < TEXTURE && simple >= 3; ++y)
					std::copy_n(texture.begin() + (TEXTURE - 1 - y) * TEXTURE, TEXTURE, texture.begin() + y * TEXTURE);
			}

			// Below a loop, the generator doesn't know where the ground is: the way through it, followed from both sides
			std::vector<int16_t> floors(act.mGround.size(), -1);
			const auto isSolid = [&](int x, int y)
			{
				if (y < 0 || y >= height * BLOCK)
					return false;
				const uint16_t block = act.mBlocks[(size_t)(y / BLOCK * width + x / BLOCK)];
				if ((block & 0xf000) == 0)
					return false;
				int solid = source.mSolid[(size_t)((block & 0x3ff) * BLOCK + ((block & 0x400) ? (15 - x % BLOCK) : (x % BLOCK)))];
				if ((block & 0x800) != 0 && solid != 16)
					solid = -solid;
				return (solid > 0) ? (y % BLOCK >= 16 - solid) : (y % BLOCK < -solid);
			};
			for (int from = 1; from < (int)act.mGround.size(); ++from)
			{
				if (act.mGround[(size_t)from] >= 0 || act.mGround[(size_t)from - 1] < 0)
					continue;
				int to = from;
				while (to < (int)act.mGround.size() && act.mGround[(size_t)to] < 0)
					++to;
				if (to >= (int)act.mGround.size())
					break;
				int last[2] = { act.mGround[(size_t)from - 1], act.mGround[(size_t)to] };
				int reached[2] = { from, to - 1 };
				int missedAtEnd = 0;
				for (int side = 0; side < 2; ++side)
				{
					int& x = reached[side];
					int missed = 0;			// The wall of the loop comes down to the floor right after the way in
					for (; x >= from && x < to; x += (side == 0) ? 1 : -1)
					{
						int found = -1;
						for (int k = 0; k <= 28 && found < 0; ++k)
						{
							const int y = last[side] + ((k & 1) ? (k + 1) / 2 : -k / 2);
							if (isSolid(x, y) && !isSolid(x, y - 1))
								found = y;
						}
						if (found < 0)
						{
							if (side == 1 || ++missed > 48)
								break;
							floors[(size_t)x] = (int16_t)(last[side] + 8);
							continue;
						}
						missed = 0;
						last[side] = found;
						floors[(size_t)x] = (int16_t)((floors[(size_t)x] < 0) ? found : std::min<int>(floors[(size_t)x], found));
					}
					missedAtEnd += missed;
				}
				for (; missedAtEnd > 0; --missedAtEnd)
					floors[(size_t)--reached[0]] = -1;
				if (reached[0] - from < 64 || to - reached[1] < 8)		// Just a pit
				{
					std::fill(floors.begin() + from, floors.begin() + to, (int16_t)-1);
					continue;
				}
				for (int x = reached[0]; x <= reached[1]; ++x)
					floors[(size_t)x] = (int16_t)std::max(last[0], last[1]);
			}

			// What's land, as 16 bits for each column of pixels in a block. The zone only knows what's solid, and that's often just a shell
			typedef uint16_t Mask;
			struct Cell
			{
				Mask mLand[BLOCK];
				Mask mSlab[BLOCK];
			};
			struct Strip
			{
				int mX = -1000;
				std::vector<Cell> mCells;
				std::vector<uint8_t> mKinds;		// 0 is air, 1 all land, 2 something else
			};
			const auto fillStrip = [&](Strip& strip, int x)
			{
				strip.mX = x;
				strip.mCells.assign((size_t)height, Cell());
				strip.mKinds.assign((size_t)height, 0);
				if (x < 0 || x >= width)
				{
					strip.mKinds.assign((size_t)height, 3);		// Nobody gets to see that
					return;
				}
				for (int y = 0; y < height; ++y)
				{
					const uint16_t block = act.mBlocks[(size_t)(y * width + x)];
					if ((block & 0xf000) == 0 || (block & 0x3ff) == 0)
						continue;
					const bool isSlab = ((block & 0xa000) == 0);		// Only from above
					Cell& cell = strip.mCells[(size_t)y];
					for (int k = 0; k < BLOCK; ++k)
					{
						int solid = source.mSolid[(size_t)((block & 0x3ff) * BLOCK + ((block & 0x400) ? (15 - k) : k))];
						if ((block & 0x800) != 0 && solid != 16)
							solid = -solid;
						if (solid == 0)
							continue;
						const Mask mask = (solid > 0) ? (Mask)(0xffffu << (16 - solid)) : (Mask)(0xffffu >> (16 + solid));
						(isSlab ? cell.mSlab : cell.mLand)[k] = mask;
					}
				}
				const auto fillLand = [&](int column, int from, int to)
				{
					for (int y = std::max(from, 0) / BLOCK; y < height && y * BLOCK < to; ++y)
					{
						Mask mask = 0xffff;
						if (y * BLOCK < from)
							mask &= (Mask)(0xffffu << (from - y * BLOCK));
						if ((y + 1) * BLOCK > to)
							mask &= (Mask)(0xffffu >> ((y + 1) * BLOCK - to));
						strip.mCells[(size_t)y].mLand[column] |= mask;
					}
				};
				for (int k = 0; k < BLOCK; ++k)
				{
					const size_t column = (size_t)(x * BLOCK + k);
					if (column < act.mGround.size() && act.mGround[column] >= 0)
					{
						// Where there's a cave in it, only up to there: its walls are solid all around
						fillLand(k, act.mGround[column], height * BLOCK);
					}
					else if (column < floors.size() && floors[column] >= 0)
						fillLand(k, floors[column], height * BLOCK);
					for (int layer = 0; layer < 2; ++layer)
					{
						if (column < act.mSurface[layer].size() && act.mSurface[layer][column] >= 0 && act.mUnderside[layer][column] > act.mSurface[layer][column])
							fillLand(k, act.mSurface[layer][column], act.mUnderside[layer][column]);
					}
				}
				// The thin ones aren't land, not even if the generator knows them as an island
				for (int y = 0; y < height; ++y)
				{
					Cell& cell = strip.mCells[(size_t)y];
					bool isEmpty = true, isFull = true;
					for (int k = 0; k < BLOCK; ++k)
					{
						isEmpty = isEmpty && (cell.mLand[k] == 0) && (cell.mSlab[k] == 0);
						isFull = isFull && (cell.mLand[k] == 0xffff);
					}
					strip.mKinds[(size_t)y] = isEmpty ? 0 : isFull ? 1 : 2;
				}
			};
			Strip strips[3];			// The one to the left, itself, and the one to the right
			std::map<int, std::vector<uint8_t>> holes;		// Caves: there's rock painted there, but it's open behind it
			for (const madeact::Behind& front : act.mFronts)
			{
				std::vector<uint8_t>& column = holes[front.mX];
				if (column.empty())
					column.resize((size_t)height, 0);
				if (front.mY >= 0 && front.mY < height)
					column[(size_t)front.mY] = 1;
			}
			const auto isHole = [&](int x, int y)
			{
				const auto it = holes.find(x);
				return it != holes.end() && it->second[(size_t)y] != 0;
			};
			const auto loadStrip = [&](Strip& strip, int x)
			{
				fillStrip(strip, x);
				for (int y = 0; y < height && holes.count(x) != 0; ++y)
				{
					if (!isHole(x, y))
						continue;
					const uint16_t block = act.mBlocks[(size_t)(y * width + x)];
					if ((block & 0xf000) == 0)
					{
						strip.mCells[(size_t)y] = Cell();
						strip.mKinds[(size_t)y] = 0;
					}
				}
			};

			std::map<std::vector<uint8_t>, uint16_t> patterns;		// 64 pixels
			std::map<std::vector<uint16_t>, uint16_t> blocks;		// Four patterns and the shape
			std::vector<uint16_t> freePatterns;
			for (int k = 1; k < 0x340; ++k)
			{
				if (nullptr == source.mUsedPatterns || !(*source.mUsedPatterns)[(size_t)k])
					freePatterns.push_back((uint16_t)k);
			}
			// All of that is painted from left to right. What hasn't been used for a while on the way makes room for something new: nobody sees both of them
			// at the same time, see "Act::PIECES_APART"
			const int FOREVER = 0x7000;
			struct Place
			{
				int mPart = -1;				// The last one that has it
				int mLast = -1000;			// The last column of pieces it's in
				int mAge = 0;				// How often it has been something else already
			};
			std::vector<Place> patternPlaces(0x800), blockPlaces(0x400);
			std::map<uint16_t, std::vector<uint8_t>> patternKeys;
			std::map<uint16_t, std::vector<uint16_t>> blockKeys;
			int now = 0;					// The column of pieces right now
			size_t numPatterns = 0;
			int numBlocks = FIRST_BLOCK;
			const auto usePattern = [&](uint16_t number)
			{
				number &= 0x7ff;
				if (number == 0)
					return;
				Place& place = patternPlaces[number];
				place.mLast = std::max(place.mLast, now);
				act.mTileColumns[(size_t)place.mPart].second = (int16_t)place.mLast;
			};
			const auto useBlock = [&](uint16_t number)
			{
				number &= 0x3ff;
				if (number == 0)
					return;
				Place& place = blockPlaces[number];
				place.mLast = std::max(place.mLast, now);
				act.mBlockColumns[(size_t)place.mPart].second = (int16_t)place.mLast;
				for (int k = 0; k < 4; ++k)
					usePattern(blockKeys[number][(size_t)k]);
			};
			const auto forgetBlock = [&](uint16_t number)
			{
				const auto it = blockKeys.find(number);
				if (it == blockKeys.end())
					return;
				blocks.erase(it->second);
				blockKeys.erase(it);
				++blockPlaces[number].mAge;
			};
			// When all numbers are taken, the one that hasn't been there for longest is next. Looking for it every single time takes far too long, so that's done for many at once
			struct Oldest
			{
				std::vector<std::pair<int, uint16_t>> mWaiting;		// Since when, and the number: the oldest one is the last
				uint16_t pick(const std::vector<uint16_t>& all, const std::vector<Place>& places, int now)
				{
					for (int tries = 0; tries < 2; ++tries)
					{
						while (!mWaiting.empty())
						{
							const std::pair<int, uint16_t> one = mWaiting.back();
							mWaiting.pop_back();
							if (places[one.second].mLast == one.first)
								return one.second;
						}
						if (tries == 0)
						{
							for (size_t k = all.size(); k > 0; --k)
							{
								if (places[all[k - 1]].mLast + Act::PIECES_APART <= now)
									mWaiting.push_back(std::make_pair(places[all[k - 1]].mLast, all[k - 1]));
							}
							std::stable_sort(mWaiting.begin(), mWaiting.end(), [](const std::pair<int, uint16_t>& a, const std::pair<int, uint16_t>& b)  { return a.first > b.first; });
						}
					}
					return 0;
				}
			};
			Oldest oldPatterns, oldBlocks;
			std::vector<uint16_t> allBlocks;
			for (int k = FIRST_BLOCK; k <= LAST_BLOCK; ++k)
				allBlocks.push_back((uint16_t)k);
			std::vector<std::vector<uint16_t>> patternUsers(0x800);
			act.mTiles.clear();
			act.mTileNumbers.clear();
			act.mBlockData.clear();
			act.mBlockNumbers.clear();
			act.mBlockShapes.clear();
			act.mTileColumns.clear();
			act.mBlockColumns.clear();
			bool isTooMuch = false;

			const auto addPattern = [&](const uint8_t* pixels, int rowLength) -> uint16_t
			{
				std::vector<uint8_t> key(64);
				bool isEmpty = true;
				for (int k = 0; k < 64; ++k)
				{
					key[(size_t)k] = pixels[(k / 8) * rowLength + k % 8];
					isEmpty = isEmpty && (key[(size_t)k] == 0);
				}
				if (isEmpty)
					return 0;
				const auto it = patterns.find(key);
				if (it != patterns.end())
				{
					usePattern(it->second);
					return it->second;
				}
				// Turned around, it may be there already
				for (int flip = 1; flip < 4; ++flip)
				{
					std::vector<uint8_t> other(64);
					for (int k = 0; k < 64; ++k)
						other[(size_t)k] = key[(size_t)(((flip & 2) ? (7 - k / 8) : (k / 8)) * 8 + ((flip & 1) ? (7 - k % 8) : (k % 8)))];
					const auto found = patterns.find(other);
					if (found != patterns.end() && (found->second & 0x1800) == 0)
					{
						usePattern(found->second);
						return (uint16_t)(found->second | (flip << 11));
					}
				}
				uint16_t number = 0;
				if (numPatterns < freePatterns.size())
				{
					number = freePatterns[numPatterns++];
				}
				else
				{
					number = oldPatterns.pick(freePatterns, patternPlaces, now);
					if (number == 0)
					{
						isTooMuch = true;
						return 0;
					}
					patterns.erase(patternKeys[number]);
					for (const uint16_t block : patternUsers[number])
					{
						const auto user = blockKeys.find(block);
						if (user != blockKeys.end() && std::any_of(user->second.begin(), user->second.begin() + 4, [number](uint16_t one)  { return (one & 0x7ff) == number; }))
							forgetBlock(block);
					}
					patternUsers[number].clear();
				}
				patterns[key] = number;
				patternKeys[number] = key;
				patternPlaces[number].mPart = (int)act.mTileNumbers.size();
				patternPlaces[number].mLast = now;
				act.mTileColumns.push_back(std::make_pair((int16_t)now, (int16_t)now));
				act.mTileNumbers.push_back(number);
				for (int k = 0; k < 64; k += 2)
					act.mTiles.push_back((uint8_t)((key[(size_t)k] << 4) | key[(size_t)k + 1]));
				return number;
			};
			const auto addBlock = [&](const uint8_t* pixels, uint16_t shape, bool isInFront, bool isDeep) -> uint16_t
			{
				std::vector<uint16_t> key(5);
				bool isEmpty = (shape == 0);
				for (int k = 0; k < 4; ++k)
				{
					key[(size_t)k] = addPattern(pixels + (k / 2) * 8 * BLOCK + (k % 2) * 8, BLOCK);
					isEmpty = isEmpty && (key[(size_t)k] == 0);
					key[(size_t)k] |= (isDeep ? 0x6000 : 0x4000) | (isInFront ? 0x8000 : 0);		// The third row of colors; the fourth one is the same, but darker
				}
				if (isEmpty)
					return 0;
				key[4] = shape;
				const auto it = blocks.find(key);
				if (it != blocks.end())
				{
					useBlock(it->second);
					return it->second;
				}
				uint16_t number = 0;
				if (numBlocks <= LAST_BLOCK)
				{
					number = (uint16_t)numBlocks++;
				}
				else
				{
					number = oldBlocks.pick(allBlocks, blockPlaces, now);
					if (number == 0)
					{
						isTooMuch = true;
						return 0;
					}
					forgetBlock(number);
				}
				blocks[key] = number;
				blockKeys[number] = key;
				for (int k = 0; k < 4; ++k)
				{
					if ((key[(size_t)k] & 0x7ff) != 0)
						patternUsers[key[(size_t)k] & 0x7ff].push_back(number);
				}
				blockPlaces[number].mPart = (int)act.mBlockNumbers.size();
				blockPlaces[number].mLast = now;
				act.mBlockColumns.push_back(std::make_pair((int16_t)now, (int16_t)now));
				act.mBlockNumbers.push_back(number);
				for (int k = 0; k < 4; ++k)
				{
					act.mBlockData.push_back((uint8_t)(key[(size_t)k] >> 8));
					act.mBlockData.push_back((uint8_t)key[(size_t)k]);
				}
				act.mBlockShapes.push_back(shape);
				return number;
			};
			// The game turns the shape together with the block, so they need to look the other way in there
			const auto addTurnedBlock = [&](const uint8_t* pixels, uint16_t old, bool isInFront, bool isDeep) -> uint16_t
			{
				uint8_t turned[BLOCK * BLOCK];
				for (int k = 0; k < BLOCK * BLOCK; ++k)
				{
					const int x = (old & 0x400) ? (15 - k % BLOCK) : (k % BLOCK);
					const int y = (old & 0x800) ? (15 - k / BLOCK) : (k / BLOCK);
					turned[y * BLOCK + x] = pixels[k];
				}
				const uint16_t shape = ((old & 0xf000) == 0) ? 0 : (uint16_t)((source.mShapes[(size_t)((old & 0x3ff) * 2)] << 8) | source.mShapes[(size_t)((old & 0x3ff) * 2 + 1)]);
				const uint16_t number = addBlock(turned, shape, isInFront, isDeep);
				return (number == 0) ? 0 : (uint16_t)((old & 0xfc00) | number);
			};

			// What hides the secrets: the same rock as everywhere. It's drawn on its own, so it stays all the time
			now = FOREVER;
			std::map<int, uint16_t> rocks;
			for (madeact::Behind& front : act.mFronts)
			{
				const int phase = (front.mX & 3) * 4 + (front.mY & 3);
				const auto it = rocks.find(phase);
				if (it != rocks.end())
				{
					front.mBlock = it->second;
					continue;
				}
				uint8_t pixels[BLOCK * BLOCK];
				for (int k = 0; k < BLOCK * BLOCK; ++k)
					pixels[k] = texture[(size_t)(((front.mY & 3) * BLOCK + k / BLOCK) * TEXTURE + (front.mX & 3) * BLOCK + k % BLOCK)];
				front.mBlock = addBlock(pixels, 0, true, false);
				rocks[phase] = front.mBlock;
			}
			for (std::pair<int16_t, int16_t>& columns : act.mTileColumns)
				columns.first = -FOREVER;
			for (std::pair<int16_t, int16_t>& columns : act.mBlockColumns)
				columns.first = -FOREVER;
			now = 0;

			std::vector<uint16_t> result(act.mBlocks.size(), 0);
			struct Known { uint16_t mBlock; int mAge; };
			std::map<uint64_t, Known> known;		// What it looks like all around, and the block that was made from it
			const int UP = 3, DOWN = 2;				// So many blocks count above and below
			for (int k = 0; k < 2; ++k)
				loadStrip(strips[k + 1], k);
			loadStrip(strips[0], -1);
			for (int x = 0; x < width; ++x)
			{
				if (x > 0)
				{
					std::swap(strips[0], strips[1]);
					std::swap(strips[1], strips[2]);
					loadStrip(strips[2], x + 1);
				}
				if (isTooMuch)
					return false;
				now = x / BLOCKS;
				const Strip& strip = strips[1];
				for (int y = 0; y < height; ++y)
				{
					const uint16_t old = act.mBlocks[(size_t)(y * width + x)];
					// Air far away from everything?
					bool isAir = (strip.mKinds[(size_t)y] == 0);
					for (int k = 1; k <= DOWN && isAir; ++k)
						isAir = (y - k < 0) || (strip.mKinds[(size_t)(y - k)] == 0);
					if (isAir && (old & 0xf000) == 0)
						continue;
					const size_t middle = (size_t)(x * BLOCK + BLOCK / 2);
					const bool isLoop = (middle < floors.size() && floors[middle] >= 0);		// Nothing hangs into that
					// The same as somewhere else?
					uint64_t hash = 0xcbf29ce484222325ull;
					const auto addToHash = [&hash](uint64_t value)  { hash = (hash ^ value) * 0x100000001b3ull; hash ^= hash >> 29; };
					addToHash((uint64_t)((x & 3) * 4 + (y & 3) + (isLoop ? 16 : 0)));
					addToHash(((old & 0xf000) == 0) ? 0 : old);
					for (int k = -UP; k <= DOWN; ++k)
					{
						for (int side = -1; side <= 1; ++side)
						{
							if (side != 0 && (k < 0 || k > 0))
								continue;
							const Strip& other = strips[side + 1];
							const uint8_t kind = (y + k < 0) ? 0 : (y + k >= height) ? 1 : other.mKinds[(size_t)(y + k)];
							addToHash(kind);
							if (kind == 2)
							{
								const Cell& cell = other.mCells[(size_t)(y + k)];
								for (int i = 0; i < BLOCK; i += 4)
								{
									uint64_t value = 0;
									memcpy(&value, &cell.mLand[i], 8);
									addToHash(value);
									memcpy(&value, &cell.mSlab[i], 8);
									addToHash(value + 1);
								}
							}
						}
					}
					// Not if it would be a single dark block next to brighter ones
					bool isDeep = true;
					for (int side = 0; side < 3 && isDeep; ++side)
					{
						for (int k = 0; k <= UP && isDeep; ++k)
							isDeep = (y - k >= 0 && strips[side].mKinds[(size_t)(y - k)] == 1);
					}
					addToHash(isDeep ? 1 : 0);
					const auto it = known.find(hash);
					if (it != known.end() && ((it->second.mBlock & 0x3ff) == 0 || it->second.mAge == blockPlaces[it->second.mBlock & 0x3ff].mAge))
					{
						useBlock(it->second.mBlock);
						result[(size_t)(y * width + x)] = it->second.mBlock;
						continue;
					}

					const auto isLand = [&](int pixelX, int pixelY)
					{
						const int side = (pixelX < 0) ? 0 : (pixelX >= BLOCK) ? 2 : 1;
						const int row = y + ((pixelY + BLOCK * 8) / BLOCK - 8);
						if (row < 0)
							return false;
						if (row >= height || strips[side].mKinds[(size_t)row] == 3)
							return true;
						return ((strips[side].mCells[(size_t)row].mLand[pixelX & 15] >> (pixelY & 15)) & 1) != 0;
					};
					const auto isSlab = [&](int pixelX, int pixelY)
					{
						const int side = (pixelX < 0) ? 0 : (pixelX >= BLOCK) ? 2 : 1;
						const int row = y + ((pixelY + BLOCK * 8) / BLOCK - 8);
						return row >= 0 && row < height && ((strips[side].mCells[(size_t)row].mSlab[pixelX & 15] >> (pixelY & 15)) & 1) != 0;
					};
					uint8_t pixels[BLOCK * BLOCK] = { 0 };
					for (int px = 0; px < BLOCK; ++px)
					{
						int fromTop = 0;				// Of the land
						while (fromTop < UP * BLOCK && isLand(px, -1 - fromTop))
							++fromTop;
						if (fromTop >= UP * BLOCK)
							fromTop = NONE;
						int slabTop = NONE;				// How far the surface of a slab is up from the pixel; whatever is solid below it doesn't count
						int hanging = NONE;				// The same for the underside of the land
						for (int k = 1; k <= DOWN * BLOCK; ++k)
						{
							if (hanging == NONE && isLand(px, -k))
								hanging = k - 1;
							if (isSlab(px, -k))
								slabTop = k;
							if (hanging != NONE)
								break;
						}
						for (int py = 0; py < BLOCK; ++py)
						{
							const int realX = x * BLOCK + px, realY = y * BLOCK + py;
							uint8_t& pixel = pixels[py * BLOCK + px];
							if (isLand(px, py))
							{
								int fromBottom = 0;
								while (fromBottom < 4 && isLand(px, py + 1 + fromBottom))
									++fromBottom;
								int left = 0, right = 0;
								while (left < 4 && isLand(px - 1 - left, py))
									++left;
								while (right < 4 && isLand(px + 1 + right, py))
									++right;
								pixel = isOld ? castlezone::getLandColor(realX, realY, fromTop, fromBottom, std::min(left, right), left < right, isBox, simple, texture)
									  : isMusic ? tunezone::getLandColor(realX, realY, fromTop, fromBottom, std::min(left, right), left < right, isBox, simple, texture)
												: getLandColor(realX, realY, fromTop, fromBottom, std::min(left, right), left < right, isCave, simple, texture);
								fromTop = std::min(fromTop + 1, NONE);
								hanging = 0;
								slabTop = NONE;
								continue;
							}
							fromTop = 0;
							if (isSlab(px, py) && slabTop == NONE)
								slabTop = 0;
							if (slabTop != NONE)
							{
								const bool isEnd = !isSlab(px - 1, py - slabTop) || !isSlab(px + 1, py - slabTop);
								const bool isNear = isSlab(px - 1, py - slabTop + 1) && isSlab(px + 1, py - slabTop + 1);
								pixel = isOld ? castlezone::getSlabColor(realX, slabTop, (isEnd && !isNear) ? 0 : 1, isBox) : isMusic ? tunezone::getSlabColor(realX, slabTop, (isEnd && !isNear) ? 0 : 1, isBox) : getSlabColor(realX, slabTop, (isEnd && !isNear) ? 0 : 1, isCave);
								++slabTop;
							}
							if (pixel == 0 && hanging != NONE && !isLoop && (isMusic || isOld))
							{
								pixel = isOld ? castlezone::getHangingColor(realX, hanging, isBox) : tunezone::getHangingColor(realX, hanging, isBox);
							}
							else if (pixel == 0 && hanging != NONE && !isLoop)
							{
								const int left = getIcicle(realX, isCave) - hanging;
								if (left > 0)
									pixel = (left <= 2) ? 1 : (left <= 4) ? 2 : ((realX & 1) ? 3 : 4);
							}
							if (hanging != NONE)
								++hanging;
						}
					}
					const bool isInFront = (strip.mKinds[(size_t)y] != 0 && (old & 0xa000) != 0);
					const uint16_t block = addTurnedBlock(pixels, old, isInFront, isDeep);
					known[hash] = Known { block, blockPlaces[block & 0x3ff].mAge };
					result[(size_t)(y * width + x)] = block;
				}
			}

			act.mBehind.clear();
			if (isTooMuch)
				return false;
			act.mBlocks.swap(result);
			return true;
		}

		bool paintLand(Act& act, const Source& source, Act::Snow look)
		{
			// With a bit less of everything if it's too much for the Mega Drive's memory
			const std::vector<madeact::Behind> fronts = act.mFronts;
			for (int simple = 0; simple < 4; ++simple)
			{
				act.mFronts = fronts;
				if (paintLand(act, source, look, simple))
					return true;
			}
			return false;
		}

		// ----- What stands around, and the backgrounds -----

		namespace
		{
			struct TreeColors
			{
				uint32_t mDark, mMiddle, mLight, mSnow, mSnowShade, mSnowDark, mTrunk, mTrunkLight;
			};
			const TreeColors NEAR_TREE = { rgb(16, 48, 56), rgb(24, 80, 76), rgb(48, 116, 92), rgb(248, 252, 255), rgb(188, 216, 244), rgb(124, 156, 212), rgb(72, 44, 48), rgb(116, 76, 64) };

			// A pine tree: one skirt of branches above the other, with snow on each of them
			void drawPine(Canvas& canvas, int middle, int bottom, int height, int halfWidth, int tiers, const TreeColors& colors, uint32_t seed, int snowiness)
			{
				Dice dice(seed);
				const int trunk = std::max(height / 9, 4);
				const int trunkWidth = std::max(halfWidth / 7, 2);
				for (int y = bottom - trunk - 6; y < bottom; ++y)
				{
					for (int x = -trunkWidth; x <= trunkWidth; ++x)
						canvas.set(middle + x, y, (x < 0 && x > -trunkWidth) ? colors.mTrunkLight : colors.mTrunk);
				}
				const int top = bottom - height;
				const int foliage = height - trunk;
				for (int tier = tiers - 1; tier >= 0; --tier)
				{
					// The lower ones are behind the upper ones
					const float from = (float)tier / (float)tiers * 0.86f;
					const float to = (float)(tier + 1) / (float)tiers;
					const int tierTop = top + (int)((float)foliage * std::max(from - 0.09f, 0.0f));
					const int tierBottom = top + (int)((float)foliage * to);
					const float widest = (float)halfWidth * (0.30f + 0.70f * to);
					const float narrow = (tier == 0) ? 0.0f : widest * 0.22f;
					const int phase = dice.get(16);
					const int size = std::max(3, halfWidth / 5);
					for (int x = -(int)widest - 1; x <= (int)widest + 1; ++x)
					{
						const float across = std::abs((float)x) / widest;
						if (across > 1.0f)
							continue;
						// Branches bend down at their ends, with a jagged edge
						const int jag = std::abs((x + phase + 64) % (size * 2) - size);
						const int lower = tierBottom - (int)((1.0f - across) * 1.5f) - jag * 5 / (size + 1) - (int)(across * across * (float)size * 0.4f);
						const float inner = std::max((std::abs((float)x) - narrow) / std::max(widest - narrow, 1.0f), 0.0f);
						const int upper = tierTop + (int)(std::pow(inner, 1.25f) * (float)(tierBottom - tierTop - size - 1));
						const int thick = std::max(lower - upper, 1);
						const int snow = upper + std::max(2, thick * snowiness / 100) + ((x * 5 + phase) & 3) - 1 - (jag * 2) / (size + 1);
						for (int y = upper; y < lower; ++y)
						{
							uint32_t color = 0;
							const bool isRight = (x > (int)(widest * 0.18f) - (y - tierTop) / 6);
							if (y < snow)
								color = isRight ? ((y < snow - 2) ? colors.mSnowShade : colors.mSnowDark) : ((y < snow - 2) ? colors.mSnow : colors.mSnowShade);
							else
							{
								const int grain = (x * 3 + y * 5 + (x * y) % 7) & 7;
								const int left = lower - y;
								color = (left <= 2) ? colors.mDark : isRight ? ((grain < 3) ? colors.mMiddle : colors.mDark) : ((grain < 2) ? colors.mLight : (grain < 6) ? colors.mMiddle : colors.mDark);
							}
							canvas.set(middle + x, y, color);
						}
					}
				}
			}

			void drawCrystal(Canvas& canvas, int middle, int bottom, float lean, int height, int halfWidth, const uint32_t (&colors)[5])
			{
				// Three faces: light, middle and dark, with a tip that's cut at an angle
				const int tip = halfWidth * 2;
				for (int y = 0; y < height; ++y)
				{
					const int up = height - 1 - y;
					const float wide = (y < tip) ? ((float)y / (float)tip) : 1.0f;
					const int width = (int)((float)halfWidth * wide);
					const int center = middle + (int)(lean * (float)up);
					for (int x = -width; x <= width; ++x)
					{
						const float across = (float)x / (float)std::max(halfWidth, 1);
						const float edge = -0.35f + ((y < tip) ? (1.0f - wide) * 0.5f : 0.0f);
						uint32_t color = (across < edge) ? colors[1] : (across < edge + 0.75f) ? colors[2] : colors[3];
						if (std::abs(across - edge) < 0.6f / (float)std::max(halfWidth, 1) || x == -width)
							color = colors[0];
						if (x == width)
							color = colors[4];
						if (((x * 2 + y) % 23) == 5 && across > edge && y > tip)
							color = colors[1];
						canvas.set(center + x, bottom - 1 - up, color);
					}
				}
			}

			void drawCluster(Canvas& canvas, int middle, int bottom, int size, const uint32_t (&colors)[5], uint32_t seed)
			{
				Dice dice(seed);
				struct Part { float mLean; int mX, mHeight, mWidth; };
				const Part PARTS[] =
				{
					{ -0.62f, -size / 4, size * 58 / 100, size / 11 }, { 0.58f, size / 4, size * 62 / 100, size / 11 }, { -0.26f, -size / 7, size * 84 / 100, size / 9 },
					{ 0.30f, size / 7, size * 76 / 100, size / 9 }, { 0.03f, 0, size - 2, size / 7 }, { -0.45f, -size / 3, size * 34 / 100, size / 13 }, { 0.42f, size / 3, size * 30 / 100, size / 13 }
				};
				for (const Part& part : PARTS)
					drawCrystal(canvas, middle + part.mX, bottom, part.mLean, part.mHeight + dice.get(4), std::max(part.mWidth, 2), colors);
			}

			void drawSnowHeap(Canvas& canvas, int middle, int bottom, int halfWidth, int height)
			{
				for (int x = -halfWidth; x <= halfWidth; ++x)
				{
					const float across = (float)x / (float)halfWidth;
					const int up = (int)((1.0f - across * across) * (float)height + 0.8f * std::sin((float)x * 0.7f));
					for (int y = 0; y < up; ++y)
						canvas.set(middle + x, bottom - 1 - y, (up - y <= height / 2 + 1 && across < 0.45f) ? rgb(248, 252, 255) : (across < 0.65f || up - y <= 2) ? rgb(200, 224, 248) : rgb(140, 172, 224));
				}
			}
			void drawDisc(Canvas& canvas, int middle, int center, int radius)
			{
				for (int y = -radius; y <= radius; ++y)
				{
					for (int x = -radius; x <= radius; ++x)
					{
						if (x * x + y * y > radius * radius + radius / 2)
							continue;
						const float light = -(float)x * 0.6f - (float)y * 0.8f;
						canvas.set(middle + x, center + y, (light > -(float)radius * 0.15f) ? rgb(248, 252, 255) : (light > -(float)radius * 0.6f) ? rgb(196, 220, 248) : rgb(132, 164, 220));
					}
				}
			}

			const uint32_t BLUE_CRYSTAL[5] = { rgb(240, 252, 255), rgb(148, 228, 255), rgb(72, 164, 244), rgb(40, 88, 208), rgb(24, 36, 128) };
			const uint32_t VIOLET_CRYSTAL[5] = { rgb(255, 240, 255), rgb(232, 176, 255), rgb(176, 104, 240), rgb(108, 56, 192), rgb(52, 20, 112) };
			const uint32_t TEAL_CRYSTAL[5] = { rgb(236, 255, 248), rgb(148, 248, 228), rgb(56, 204, 196), rgb(24, 128, 152), rgb(12, 56, 96) };
		}

		Picture paintDecor(int kind, Act::Snow look)
		{
			if (isCastle(look))
				return castlezone::paintDecor(kind, look == Act::Snow::TOWER);
			if (isTune(look))
				return tunezone::paintDecor(kind, look == Act::Snow::BOX);
			const bool isCave = (look == Act::Snow::CAVE);
			Picture picture;
			Canvas canvas { picture, false };
			const uint32_t dark = isCave ? rgb(20, 12, 72) : rgb(12, 24, 44);
			if (!isCave)
			{
				switch (kind)
				{
					case 0:  canvas.create(100, 156);  drawPine(canvas, 50, 155, 152, 46, 6, NEAR_TREE, 3, 34);  break;
					case 1:  canvas.create(78, 118);   drawPine(canvas, 39, 117, 114, 35, 5, NEAR_TREE, 8, 40);  break;
					case 2:  canvas.create(56, 82);    drawPine(canvas, 28, 81, 78, 25, 4, NEAR_TREE, 5, 46);  break;
					case 3:  canvas.create(38, 50);    drawPine(canvas, 19, 49, 47, 16, 3, NEAR_TREE, 4, 52);  break;
					case 4:			// Slim and tall
						canvas.create(64, 150);
						drawPine(canvas, 32, 149, 146, 27, 7, NEAR_TREE, 12, 30);
						break;
					case 5:			// Two of them, close together
						canvas.create(112, 124);
						drawPine(canvas, 70, 123, 119, 36, 5, NEAR_TREE, 21, 36);
						drawPine(canvas, 28, 123, 74, 24, 4, NEAR_TREE, 22, 48);
						break;
					case 6:			// A tree stump
						canvas.create(40, 28);
						for (int y = 8; y < 27; ++y)
						{
							const int wide = 11 + ((y > 21) ? (y - 21) : 0);
							for (int x = -wide; x <= wide; ++x)
								canvas.set(20 + x, y, (x < -wide + 3) ? NEAR_TREE.mTrunkLight : ((x * 5 + (y >> 2)) & 7) < 2 ? rgb(48, 28, 36) : (x > wide - 5) ? NEAR_TREE.mTrunk : rgb(96, 62, 56));
						}
						drawSnowHeap(canvas, 20, 12, 13, 8);
						break;
					case 7:  canvas.create(64, 22);  drawSnowHeap(canvas, 24, 21, 22, 13);  drawSnowHeap(canvas, 46, 21, 15, 8);  break;
					default:		// Somebody was here
					{
						canvas.create(44, 60);
						drawDisc(canvas, 22, 46, 13);
						drawDisc(canvas, 22, 27, 9);
						drawDisc(canvas, 22, 13, 7);
						for (int k = 0; k < 9; ++k)				// Arms made of twigs
						{
							canvas.set(12 - k, 25 - k / 2, rgb(96, 62, 56));
							canvas.set(32 + k, 25 - k, rgb(96, 62, 56));
						}
						for (int x = -7; x <= 7; ++x)			// A red scarf
						{
							for (int y = 0; y < 3; ++y)
								canvas.set(22 + x, 19 + y, (y == 2) ? rgb(148, 16, 40) : rgb(224, 40, 56));
						}
						for (int y = 0; y < 9; ++y)
						{
							for (int x = 0; x < 3; ++x)
								canvas.set(26 + x + y / 4, 21 + y, (x == 2) ? rgb(148, 16, 40) : rgb(224, 40, 56));
						}
						for (int side = -1; side <= 1; side += 2)
						{
							canvas.set(22 + side * 3, 11, rgb(16, 16, 32));
							canvas.set(22 + side * 3, 12, rgb(16, 16, 32));
							canvas.set(22, 26 + side * 3, rgb(16, 16, 32));
						}
						for (int k = 0; k < 5; ++k)				// The nose
							canvas.set(22 + k, 14, (k < 3) ? rgb(255, 156, 32) : rgb(220, 104, 16));
						canvas.set(22, 15, rgb(220, 104, 16));
						canvas.set(23, 15, rgb(220, 104, 16));
						break;
					}
				}
			}
			else
			{
				switch (kind)
				{
					case 0:  canvas.create(112, 104);  drawCluster(canvas, 56, 103, 98, BLUE_CRYSTAL, 1);  break;
					case 1:  canvas.create(88, 76);    drawCluster(canvas, 44, 75, 70, VIOLET_CRYSTAL, 2);  break;
					case 2:  canvas.create(72, 58);    drawCluster(canvas, 36, 57, 52, TEAL_CRYSTAL, 3);  break;
					case 3:  canvas.create(48, 36);    drawCluster(canvas, 24, 35, 32, BLUE_CRYSTAL, 4);  break;
					case 4:  canvas.create(40, 30);    drawCluster(canvas, 20, 29, 26, VIOLET_CRYSTAL, 5);  break;
					case 5:			// One big one on its own
						canvas.create(48, 128);
						drawCrystal(canvas, 14, 127, 0.16f, 122, 13, BLUE_CRYSTAL);
						drawCrystal(canvas, 30, 127, 0.05f, 44, 6, BLUE_CRYSTAL);
						drawCrystal(canvas, 7, 127, -0.03f, 30, 5, BLUE_CRYSTAL);
						break;
					case 6:			// A frozen pillar, thin in the middle
						canvas.create(44, 112);
						for (int y = 0; y < 112; ++y)
						{
							const float down = (float)(y - 56) / 56.0f;
							const int wide = 6 + (int)(12.0f * down * down) + ((y * 7 / 9) & 1);
							for (int x = -wide; x <= wide; ++x)
							{
								const int stripe = (x * 2 + 60 + (int)(std::sin((float)y * 0.09f) * 2.0f)) % 11;
								canvas.set(22 + x, y, (x < -wide + 2) ? BLUE_CRYSTAL[0] : (stripe < 3) ? BLUE_CRYSTAL[1] : (x > wide - 3) ? BLUE_CRYSTAL[3] : BLUE_CRYSTAL[2]);
							}
						}
						break;
					case 7:			// From the floor up
						canvas.create(56, 48);
						for (int k = 0; k < 3; ++k)
						{
							static const int PLACES[3][3] = { { 14, 34, 7 }, { 42, 28, 6 }, { 28, 46, 10 } };
							for (int y = 0; y < PLACES[k][1]; ++y)
							{
								const int wide = PLACES[k][2] * y / PLACES[k][1];
								for (int x = -wide; x <= wide; ++x)
									canvas.set(PLACES[k][0] + x, 47 - PLACES[k][1] + y + 1, (x < -wide / 2) ? BLUE_CRYSTAL[0] : (x < wide / 3) ? BLUE_CRYSTAL[1] : (x < wide) ? BLUE_CRYSTAL[2] : BLUE_CRYSTAL[3]);
							}
						}
						break;
					default:		// A little pine tree, all of it ice
					{
						static const TreeColors ICE_TREE = { rgb(28, 60, 168), rgb(52, 124, 224), rgb(108, 196, 252), rgb(248, 252, 255), rgb(188, 232, 255), rgb(120, 176, 248), rgb(24, 36, 128), rgb(72, 164, 244) };
						canvas.create(56, 82);
						drawPine(canvas, 28, 81, 78, 25, 4, ICE_TREE, 9, 36);
						break;
					}
				}
			}
			canvas.outline(dark);
			return picture;
		}

		static Layer paintPlainLayer(int index, Act::Snow look)
		{
			if (isCastle(look))
				return castlezone::paintLayer(index, look == Act::Snow::TOWER);
			if (isTune(look))
				return tunezone::paintLayer(index, look == Act::Snow::BOX);
			const bool isCave = (look == Act::Snow::CAVE);
			const int WIDTH = 512;
			Layer layer;
			Canvas canvas { layer.mPicture, true };
			// From one color to the next one, in steps like on the Mega Drive, with a pattern in between
			const auto gradient = [&](const uint32_t* colors, int count, int height)
			{
				for (int y = 0; y < height; ++y)
				{
					const float position = (float)y / (float)height * (float)(count - 1);
					const int first = std::min((int)position, count - 2);
					const float rest = position - (float)first;
					for (int x = 0; x < WIDTH; ++x)
					{
						static const float PATTERN[4][4] = { { 0.03f, 0.53f, 0.16f, 0.66f }, { 0.78f, 0.28f, 0.91f, 0.41f }, { 0.22f, 0.72f, 0.09f, 0.59f }, { 0.97f, 0.47f, 0.84f, 0.34f } };
						canvas.set(x, y, colors[(rest > 0.25f + PATTERN[y & 3][x & 3] * 0.5f) ? (first + 1) : first]);
					}
				}
			};
			// Mountains and the like: the sum of some waves that all fit into the width
			const auto ridge = [&](int x, uint32_t seed, float rough)
			{
				const float turn = 6.2831853f * (float)x / (float)WIDTH;
				const float a = (float)(seed % 7), b = (float)(seed % 11);
				return std::sin(turn * 2.0f + a) * 0.45f + std::sin(turn * 5.0f + b) * 0.28f + std::sin(turn * 11.0f + a * b) * 0.14f * rough + std::sin(turn * 23.0f + b * 2.0f) * 0.07f * rough;
			};
			if (!isCave)
			{
				switch (index)
				{
					case 0:
					{
						// The sky, right after the sun is gone
						static const uint32_t SKY[] = { rgb(16, 20, 72), rgb(24, 36, 104), rgb(40, 60, 140), rgb(68, 92, 176), rgb(112, 124, 200), rgb(168, 152, 212), rgb(224, 176, 208), rgb(252, 208, 196), rgb(255, 232, 208) };
						canvas.create(WIDTH, 176);
						gradient(SKY, 9, 176);
						Dice dice(77);
						for (int k = 0; k < 90; ++k)
						{
							const int x = dice.get(WIDTH), y = dice.get(k < 60 ? 60 : 95);
							canvas.set(x, y, (k % 3 == 0) ? rgb(255, 255, 255) : rgb(148, 164, 228));
							if (k % 15 == 0)
							{
								for (int i = -1; i <= 1; i += 2)
								{
									canvas.set(x + i, y, rgb(148, 164, 228));
									canvas.set(x, y + i, rgb(148, 164, 228));
								}
							}
						}
						// Northern lights
						for (int band = 0; band < 2; ++band)
						{
							for (int x = 0; x < WIDTH; ++x)
							{
								const float turn = 6.2831853f * (float)x / (float)WIDTH;
								const int y = 34 + band * 20 + (int)(std::sin(turn * 2.0f + (float)band * 2.0f) * 10.0f + std::sin(turn * 5.0f + (float)band) * 4.0f);
								const int length = 16 + (int)(std::sin(turn * 3.0f + (float)band * 4.0f) * 9.0f) + (((x / 3) * 7) & 7);
								for (int k = 0; k < length; ++k)
								{
									if (((x + (y + k)) & 1) == 0 || (k > length * 2 / 3 && k < length - 2))
										canvas.set(x, y - length + k, (k < length / 3) ? rgb(72, 88, 176) : (k < length * 2 / 3) ? rgb(56, 148, 176) : rgb(108, 224, 180));
								}
							}
						}
						// The moon
						for (int y = -15; y <= 15; ++y)
						{
							for (int x = -15; x <= 15; ++x)
							{
								const int distance = x * x + y * y;
								if (distance <= 15 * 15)
									canvas.set(392 + x, 36 + y, ((x + 4) * (x + 4) + (y + 5) * (y + 5) < 14 || (x - 5) * (x - 5) + (y - 4) * (y - 4) < 20 || (x + 6) * (x + 6) + (y - 7) * (y - 7) < 7) ? rgb(216, 212, 232) : (x + y > 13) ? rgb(224, 220, 236) : rgb(255, 252, 240));
							}
						}
						layer.mSpeed = 6;
						break;
					}
					case 1:
					{
						// Mountains far away
						canvas.create(WIDTH, 100);
						for (int x = 0; x < WIDTH; ++x)
						{
							const float turn = 6.2831853f * (float)x / (float)WIDTH;
							// Pointed ones, not waves
							const auto peak = [&](float times, float shift)
							{
								const float position = (float)x / (float)WIDTH * times + shift;
								return 1.0f - std::abs((position - std::floor(position)) * 2.0f - 1.0f);
							};
							const float up = std::max(peak(3.0f, 0.2f) * 66.0f, peak(5.0f, 0.55f) * 52.0f) + std::sin(turn * 17.0f) * 2.5f + std::sin(turn * 31.0f) * 1.5f;
							const float before = std::max(peak(3.0f, 0.2f - 0.02f) * 66.0f, peak(5.0f, 0.55f - 0.02f) * 52.0f);
							const bool isLit = (up < before + 0.4f) ? false : true;
							const int top = 86 - (int)up;
							for (int y = std::max(top, 0); y < 100; ++y)
							{
								const int down = y - top;
								const int snow = 20 + (int)(std::sin((float)x * 0.9f) * 4.0f + std::sin((float)x * 0.37f) * 6.0f) + ((up > 48.0f) ? 8 : -6);
								canvas.set(x, y, (down < snow) ? (isLit ? rgb(236, 232, 252) : rgb(160, 160, 220)) : (y > 78) ? (((x + y) & 1) ? rgb(140, 132, 196) : rgb(152, 144, 204)) : (isLit ? rgb(124, 120, 188) : rgb(92, 92, 164)));
							}
						}
						layer.mY = 88;
						layer.mSpeed = 20;
						break;
					}
					default:
					{
						// Two rows of the forest: the one in the back is pale from the cold air
						const bool isNear = (index == 3);
						const TreeColors FAR_TREE = { rgb(60, 80, 148), rgb(72, 96, 160), rgb(84, 112, 172), rgb(188, 200, 240), rgb(148, 164, 220), rgb(116, 132, 196), rgb(56, 64, 124), rgb(64, 76, 140) };
						const TreeColors MIDDLE_TREE = { rgb(20, 40, 84), rgb(24, 56, 100), rgb(36, 76, 116), rgb(176, 204, 244), rgb(124, 152, 216), rgb(84, 108, 180), rgb(28, 28, 64), rgb(40, 40, 80) };
						const TreeColors& colors = isNear ? MIDDLE_TREE : FAR_TREE;
						canvas.create(WIDTH, isNear ? 120 : 92);
						Dice dice(isNear ? 5 : 9);
						const int step = isNear ? 34 : 19;
						for (int row = 0; row < 2; ++row)
						{
							for (int x = (row == 0) ? 0 : step / 2; x < WIDTH - step / 2; x += step)
							{
								const int height = isNear ? dice.between(62, 102) : dice.between(38, 72);
								drawPine(canvas, x + dice.get(9) - 4, layer.mPicture.mHeight - 6 + row * 4, height, height * 28 / 100, isNear ? 5 : 4, colors, (uint32_t)(x + row * 1000), isNear ? 26 : 22);
							}
						}
						for (int x = 0; x < WIDTH; ++x)
						{
							const int up = 9 + (int)(ridge(x, isNear ? 3 : 6, 0.5f) * 7.0f);
							for (int y = 0; y < up; ++y)
								canvas.set(x, layer.mPicture.mHeight - 1 - y, (up - y <= 3) ? colors.mSnow : colors.mSnowShade);
						}
						layer.mY = isNear ? 136 : 116;
						layer.mSpeed = isNear ? 76 : 44;
						break;
					}
				}
			}
			else
			{
				switch (index)
				{
					case 0:
					{
						static const uint32_t DEEP[] = { rgb(8, 4, 40), rgb(12, 12, 64), rgb(16, 28, 92), rgb(20, 48, 124), rgb(28, 76, 152), rgb(20, 48, 124), rgb(16, 28, 92), rgb(12, 12, 64) };
						canvas.create(WIDTH, 256);
						gradient(DEEP, 8, 256);
						// Light from far away between the walls
						for (int k = 0; k < 5; ++k)
						{
							static const int PLACES[5][3] = { { 60, 128, 42 }, { 172, 108, 28 }, { 268, 140, 50 }, { 372, 116, 34 }, { 460, 136, 30 } };
							for (int y = -PLACES[k][2]; y <= PLACES[k][2]; ++y)
							{
								for (int x = -PLACES[k][2] * 2; x <= PLACES[k][2] * 2; ++x)
								{
									const float distance = std::sqrt((float)(x * x) * 0.22f + (float)(y * y) * 3.2f + (float)((x * 13 + 7000) % 9) * 6.0f) / (float)PLACES[k][2];
									if (distance < 0.45f || (distance < 0.72f && ((x + y) & 1) == 0))
										canvas.set(PLACES[k][0] + x, PLACES[k][1] + y, (distance < 0.3f) ? rgb(56, 132, 196) : rgb(36, 96, 172));
								}
							}
						}
						layer.mSpeed = 8;
						break;
					}
					case 1:
					case 2:
					{
						// Walls of ice with holes to look through: a floor, a roof, and pillars that grew together
						const bool isNear = (index == 2);
						canvas.create(WIDTH, 256);
						const uint32_t light = isNear ? rgb(44, 44, 140) : rgb(28, 64, 140), middle = isNear ? rgb(32, 30, 116) : rgb(24, 50, 124), dark = isNear ? rgb(24, 20, 96) : rgb(20, 40, 110), edge = isNear ? rgb(124, 152, 236) : rgb(72, 140, 204);
						std::vector<int> roof(WIDTH), floor(WIDTH);
						for (int x = 0; x < WIDTH; ++x)
						{
							const float turn = 6.2831853f * (float)x / (float)WIDTH;
							float pillar = 0.0f;
							const int count = isNear ? 2 : 3;
							for (int k = 0; k < count; ++k)
							{
								const int center = isNear ? (k * 250 + 110) : (k * 168 + 30);
								int distance = std::abs(x - center);
								distance = std::min(distance, WIDTH - distance);
								pillar = std::max(pillar, 1.0f - (float)distance / (isNear ? 62.0f : 48.0f));
							}
							const int grown = (pillar > 0.0f) ? (int)(std::pow(pillar, 2.2f) * 190.0f) : 0;
							roof[(size_t)x] = (isNear ? 34 : 56) + (int)(ridge(x, isNear ? 4 : 2, 1.0f) * 18.0f) + grown;
							floor[(size_t)x] = (isNear ? 226 : 196) - (int)(std::sin(turn * 3.0f + (float)index) * 9.0f + std::sin(turn * 8.0f) * 5.0f) - grown;
						}
						for (int x = 0; x < WIDTH; ++x)
						{
							const int slope = roof[(size_t)((x + 4) % WIDTH)] - roof[(size_t)x];
							for (int y = 0; y < 256; ++y)
							{
								const int inside = std::max(roof[(size_t)x] - y, y - floor[(size_t)x]);
								if (inside < 0)
									continue;
								const int facet = ((x + y / 2) / 13 + (y - x / 3 + 200) / 17) % 3;
								canvas.set(x, y, (inside < 2) ? edge : (inside < 7) ? light : (facet == 0 && slope <= 0) ? light : (facet == 1) ? middle : (((x + y) & 1) && inside < 26) ? middle : dark);
							}
							// Icicles
							const int hanging = getIcicle(x, true) * (isNear ? 5 : 3) / 4;
							for (int k = 0; k < hanging && roof[(size_t)x] < 120; ++k)
								canvas.set(x, roof[(size_t)x] + k, (k > hanging - 4) ? edge : light);
						}
						layer.mSpeed = isNear ? 52 : 26;
						break;
					}
					default:
					{
						// Crystals that shine by themselves
						canvas.create(WIDTH, 92);
						Dice dice(31);
						const uint32_t blue[5] = { rgb(176, 220, 255), rgb(92, 152, 240), rgb(48, 96, 204), rgb(32, 52, 152), rgb(16, 20, 88) };
						const uint32_t violet[5] = { rgb(232, 200, 255), rgb(172, 116, 232), rgb(116, 64, 188), rgb(72, 36, 136), rgb(32, 12, 80) };
						for (int k = 0; k < 9; ++k)
							drawCluster(canvas, k * 57 + dice.get(20), 91, dice.between(34, 78), (k % 3 == 1) ? violet : blue, (uint32_t)k + 50);
						for (int x = 0; x < WIDTH; ++x)
						{
							const int up = 8 + (int)(ridge(x, 5, 1.0f) * 6.0f);
							for (int y = 0; y < up; ++y)
								canvas.set(x, 91 - y, (up - y <= 2) ? rgb(148, 180, 244) : rgb(40, 44, 140));
						}
						layer.mY = 164;
						layer.mSpeed = 92;
						break;
					}
				}
			}
			return layer;
		}

		Layer paintLayer(int index, Act::Snow look)
		{
			// The ones in the front move up and down a bit. Going on below, so that there's never a gap
			static const int LOWEST = 128;		// More would need a texture of twice the size
			Layer layer = paintPlainLayer(index, look);
			Picture& picture = layer.mPicture;
			if (index >= 2 && picture.mHeight < LOWEST)
			{
				const size_t width = (size_t)picture.mWidth;
				picture.mPixels.reserve(width * LOWEST);
				for (; picture.mHeight < LOWEST; ++picture.mHeight)
				{
					for (size_t x = 0; x < width; ++x)
						picture.mPixels.push_back(picture.mPixels[(size_t)(picture.mHeight - 2) * width + x]);
				}
			}
			return layer;
		}

		void addDecors(Act& act, uint32_t seed, Act::Snow look)
		{
			// What's rare comes last
			struct Kinds
			{
				int mHalves[NUM_DECORS];
				int mNumCommon;
				int mOneOutOf;						// How often it's something rare instead
				int mSpace[2];
			};
			static const Kinds KINDS[6] =
			{
				{ { 34, 26, 18, 12, 18, 40, 12, 24, 12 }, 6, 22, { 26, 120 } },
				{ { 34, 26, 20, 14, 12, 16, 16, 20, 18 }, 8, 14, { 70, 210 } },
				{ { 40, 34, 40, 28, 28, 32, 22, 26, 24 }, 8, 34, { 30, 130 } },
				{ { 38, 24, 38, 22, 24, 22, 24, 26, 32 }, 8, 26, { 60, 190 } },
				{ { 28, 62, 22, 56, 12, 30, 34, 58, 34, 26, 38, 28 }, 11, 30, { 30, 120 } },
				{ { 30, 26, 44, 34, 18, 26, 27, 46, 18, 28, 40, 30 }, 11, 14, { 50, 160 } }
			};
			const bool isForest = (look == Act::Snow::FOREST);
			const Kinds& kinds = KINDS[(int)look - 1];
			const int maxStep = (isTune(look) || isCastle(look)) ? 7 : 14;		// A tree can stand on a slope, but a harp?
			Dice dice(seed ^ 0x74726565u);
			act.mDecors.clear();
			// On flat ground only, and on the islands as well. Big ones need space around them
			for (int layer = -1; layer < 2; ++layer)
			{
				const std::vector<int16_t>& surface = (layer < 0) ? act.mGround : act.mSurface[layer];
				int lastKind = -1;
				for (int x = 60 + dice.get(100); x < act.getWidth() - 60; )
				{
					const bool isRare = (dice.get(kinds.mOneOutOf) == 0);
					int kind = isRare ? (!isForest ? 8 : (dice.get(3) == 0) ? 8 : 6) : dice.get(kinds.mNumCommon);
					if (isCastle(look) && kind >= 8 && kinds.mNumCommon > 8 && !isRare)
						++kind;			// The rare one is in the middle of them
					const int half = kinds.mHalves[kind];
					bool isFlat = (kind != lastKind || kind < 3);
					int lowest = 0;
					for (int side = -half; side <= half && isFlat; side += 4)
					{
						const int there = (x + side >= 0 && x + side < (int)surface.size()) ? surface[(size_t)(x + side)] : -1;
						const int here = surface[(size_t)x];
						isFlat = (there >= 0 && here >= 0 && std::abs(there - here) <= maxStep);
						lowest = std::max(lowest, there);
					}
					// The boss needs a clear view
					if (act.mArenaTo > 0 && x > act.mArenaFrom - 40 && x < act.mArenaTo + 40)
						isFlat = isFlat && (isCastle(look) ? (kind == 1 || kind == 4) : isTune(look) ? (kind == 1 || kind == 4) : (kind == 3 || kind == 7));
					if (!isFlat)
					{
						x += 24;
						continue;
					}
					madeact::Decor decor;
					decor.mX = x;
					decor.mY = lowest + 5;
					decor.mKind = (uint8_t)kind;
					decor.mFlipped = (kind != 8 && dice.get(2) == 0);
					act.mDecors.push_back(decor);
					lastKind = kind;
					// Now and then, there's a clearing
					x += half + ((dice.get(6) == 0) ? dice.between(200, 420) : dice.between(kinds.mSpace[0], kinds.mSpace[1]));
				}
			}
			std::stable_sort(act.mDecors.begin(), act.mDecors.end(), [](const madeact::Decor& a, const madeact::Decor& b)  { return a.mX < b.mX; });
		}
	}
}

#endif
