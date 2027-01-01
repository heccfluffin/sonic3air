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
#include "oxygen/platform/3ds/N3DSPineZone.h"
#include "oxygen/platform/3ds/N3DSZonePainter.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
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

			const int TEXTURE = 64;
			typedef std::vector<uint8_t> Texture;		// 64 x 64, repeats itself in all directions

			const int NONE = 99;
		}

		const uint16_t* getColors(Act::Snow look, bool isDark)
		{
			if (isCastle(look))
				return castlezone::getColors(look == Act::Snow::TOWER, isDark);
			if (isTune(look))
				return tunezone::getColors(look == Act::Snow::BOX, isDark);
			return pinezone::getColors(look == Act::Snow::CAVE, isDark);
		}

		static bool paintLand(Act& act, const Source& source, Act::Snow look, int simple)
		{
			const bool isCave = (look == Act::Snow::CAVE);
			const bool isMusic = isTune(look);
			const bool isOld = isCastle(look);
			const bool isBox = (look == Act::Snow::BOX || look == Act::Snow::TOWER);
			const int width = act.mColumns * BLOCKS;
			const int height = NUM_ROWS * BLOCKS;
			Texture texture = isOld ? castlezone::paintTexture(isBox, simple) : isMusic ? tunezone::paintTexture(isBox) : pinezone::paintTexture(isCave, simple);
			if (simple >= 2 && isMusic && isBox)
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
			// at the same time, see "Act::PAINTED_APART"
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
								if (places[all[k - 1]].mLast + Act::PAINTED_APART <= now)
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

			// The garden's ground is made of carved blocks, 64 pixels wide and 32 high, every other row moved by half of one. Each of them is there as a whole
			// or not at all, and it's completely dark or not at all
			const bool isGarden = (isMusic && !isBox);
			const int HALF = 32, HALF_BLOCKS = HALF / BLOCK;
			const int woodWidth = width / HALF_BLOCKS, woodHeight = height / HALF_BLOCKS;
			std::vector<uint8_t> woods;
			const auto woodAt = [&](int half, int row) -> uint8_t
			{
				return isGarden ? woods[(size_t)(std::min(std::max(row, 0), woodHeight - 1) * woodWidth + std::min(std::max(half, 0), woodWidth - 1))] : 0;
			};
			if (isGarden)
			{
				const uint8_t COVERED = 1, FULL = 2, DARK = 4;
				std::vector<uint8_t> places((size_t)(woodWidth * woodHeight), COVERED | FULL | DARK);
				for (int x = 0; x < woodWidth * HALF_BLOCKS; ++x)
				{
					loadStrip(strips[0], x);
					int lowest = 0;
					for (size_t column = (size_t)(x * BLOCK); column < (size_t)((x + 1) * BLOCK) && lowest >= 0; ++column)
					{
						const int ground = (column >= act.mGround.size()) ? -1 : (act.mGround[column] >= 0) ? act.mGround[column] : floors[column];
						lowest = (ground < 0) ? -1 : std::max(lowest, ground);
					}
					const auto isFilled = [&](int y, int bits)		// Below the bars and the rope on top of the land
					{
						if (y < 0)
							return false;
						const uint8_t kind = strips[0].mKinds[(size_t)y];
						if (kind == 1 || kind == 3)
							return true;
						for (int k = 0; k < BLOCK && kind == 2; ++k)
						{
							if ((strips[0].mCells[(size_t)y].mLand[k] & bits) != bits)
								return false;
						}
						return (kind == 2);
					};
					for (int row = 0; row < woodHeight; ++row)
					{
						uint8_t& place = places[(size_t)(row * woodWidth + x / HALF_BLOCKS)];
						const int y = row * HALF_BLOCKS;
						if (!isFilled(y - 1, 0xffff) || !isFilled(y - 2, 0xfe00))
							place &= ~COVERED;
						if (strips[0].mKinds[(size_t)y] != 1 || strips[0].mKinds[(size_t)(y + 1)] != 1)
							place &= ~FULL;
						if (lowest < 0 || row * HALF < lowest + 110)
							place &= ~DARK;
					}
				}
				const auto isAll = [&](int half, int row, int bits)
				{
					return (row >= woodHeight || (places[(size_t)(row * woodWidth + std::min(std::max(half, 0), woodWidth - 1))] & bits) == bits);
				};
				woods.assign((size_t)(woodWidth * woodHeight), 0);
				for (int row = 0; row < woodHeight; ++row)
				{
					for (int half = 0; half < woodWidth; ++half)
					{
						const int first = half - ((half + row) & 1);
						uint8_t& wood = woods[(size_t)(row * woodWidth + half)];
						if (!isAll(first, row, COVERED) || !isAll(first + 1, row, COVERED))
						{
							wood = tunezone::WOOD_BOARDS;
							continue;
						}
						// It isn't dark next to a cave, and not right above the underside of an island
						bool isDark = isAll(first, row, DARK) && isAll(first + 1, row, DARK);
						for (int side = -1; side <= 2 && isDark; ++side)
						{
							for (int k = 0; k <= 2 && isDark; ++k)
								isDark = isAll(first + side, row + k, FULL);
						}
						wood = isDark ? tunezone::WOOD_DEEP : 0;
					}
					// No single dark one between brighter ones
					for (int half = (row & 1); half + 1 < woodWidth; half += 2)
					{
						if (woodAt(half, row) == tunezone::WOOD_DEEP && half >= 2 && half + 2 < woodWidth && woodAt(half - 1, row) != tunezone::WOOD_DEEP && woodAt(half + 2, row) != tunezone::WOOD_DEEP)
							woods[(size_t)(row * woodWidth + half)] = woods[(size_t)(row * woodWidth + half + 1)] = 0;
					}
				}
				for (int row = 0; row < woodHeight; ++row)
				{
					for (int half = 0; half < woodWidth; ++half)
					{
						uint8_t& wood = woods[(size_t)(row * woodWidth + half)];
						if ((wood & tunezone::WOOD_DEEP) && row > 0 && (woodAt(half, row - 1) & tunezone::WOOD_DEEP) == 0)
							wood |= tunezone::WOOD_IN_SHADOW;
						if ((wood & tunezone::WOOD_BOARDS) && half + 1 < woodWidth && (woodAt(half + 1, row) & tunezone::WOOD_BOARDS) == 0)
							wood |= tunezone::WOOD_LEFT_OF_BLOCK;
						if ((wood & tunezone::WOOD_BOARDS) && row + 1 < woodHeight && (woodAt(half, row + 1) & tunezone::WOOD_BOARDS) == 0)
							wood |= tunezone::WOOD_ON_BLOCK;
					}
				}
			}

			// What hides the secrets: the same rock as everywhere. It's drawn on its own, so it stays all the time
			now = FOREVER;
			std::map<int, uint16_t> rocks;
			for (madeact::Behind& front : act.mFronts)
			{
				const int sheet = isOld ? (castlezone::isOther(front.mX * BLOCK, front.mY * BLOCK, isBox, simple) ? 1 : 0) : isGarden ? tunezone::getSheet(front.mX * BLOCK, front.mY * BLOCK, simple) : isMusic ? tunezone::getBoxSheet(front.mX * BLOCK, front.mY * BLOCK, simple) : 0;
				const bool isDeep = ((woodAt(front.mX / HALF_BLOCKS, front.mY / HALF_BLOCKS) & tunezone::WOOD_DEEP) != 0);
				const int phase = (front.mX & 3) * 4 + (front.mY & 3) + (isDeep ? 2 : sheet) * 16;
				const auto it = rocks.find(phase);
				if (it != rocks.end())
				{
					front.mBlock = it->second;
					continue;
				}
				uint8_t pixels[BLOCK * BLOCK];
				for (int k = 0; k < BLOCK * BLOCK; ++k)
					pixels[k] = texture[(size_t)((isDeep ? 2 : sheet) * TEXTURE * TEXTURE + ((front.mY & 3) * BLOCK + k / BLOCK) * TEXTURE + (front.mX & 3) * BLOCK + k % BLOCK)];
				front.mBlock = addBlock(pixels, 0, true, isDeep);
				rocks[phase] = front.mBlock;
			}
			for (std::pair<int16_t, int16_t>& columns : act.mTileColumns)
				columns.first = -FOREVER;
			for (std::pair<int16_t, int16_t>& columns : act.mBlockColumns)
				columns.first = -FOREVER;
			now = 0;

			// In the castle, the darkness follows the stones and the tower's plates, and in the music box its drums and plates: each one is either bright or dark
			std::vector<uint8_t> deepStones;
			if (isOld || (isMusic && isBox))
			{
				std::vector<uint8_t> isFull((size_t)(width * height), 0);
				for (int x = 0; x < width; ++x)
				{
					now = x / BLOCKS;
					loadStrip(strips[0], x);
					for (int y = 0; y < height; ++y)
						isFull[(size_t)(y * width + x)] = (strips[0].mKinds[(size_t)y] == 1) ? 1 : 0;
				}
				now = 0;
				const auto isAllFull = [&](int x, int y)
				{
					for (int side = -1; side <= 1; ++side)
					{
						if (x + side < 0 || x + side >= width)
							continue;
						for (int k = -3; k <= 4; ++k)
						{
							if (y + k < 0 || (y + k < height && isFull[(size_t)((y + k) * width + x + side)] == 0))
								return false;
						}
					}
					return true;
				};
				deepStones.resize(isFull.size(), 0);
				int numStones = 0, size = 0;
				static const castlezone::Stone DRUMS[2] = { { 0, 0, 4, 2 }, { 0, 2, 4, 2 } };
				const castlezone::Stone* stones = isOld ? castlezone::getStones(isBox, simple, numStones, size) : DRUMS;
				if (!isOld)
				{
					numStones = 2;
					size = TEXTURE;
				}
				const int stepX = size / BLOCK, stepY = (simple == 2 && !isBox) ? (TEXTURE / BLOCK) : stepX;
				for (int top = -stepY; top < height; top += stepY)
				{
					for (int left = -stepX; left < width; left += stepX)
					{
						for (int k = 0; k < numStones; ++k)
						{
							const castlezone::Stone& stone = stones[k];
							const auto forAll = [&](const std::function<bool(int, int)>& function)
							{
								for (int part = 0; part < stone.mWidth * stone.mHeight; ++part)
								{
									const int x = left + stone.mX + part % stone.mWidth, y = top + stone.mY + part / stone.mWidth;
									if (x >= 0 && x < width && y >= 0 && y < height && !function(x, y))
										return false;
								}
								return true;
							};
							if (forAll(isAllFull))
								forAll([&](int x, int y) { deepStones[(size_t)(y * width + x)] = 1; return true; });
						}
					}
				}
			}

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
					const uint8_t wood = woodAt(x / HALF_BLOCKS, y / HALF_BLOCKS);
					bool isDeep = (!isGarden || (wood & tunezone::WOOD_DEEP) != 0);
					for (int side = 0; side < 3 && isDeep && !isGarden; ++side)
					{
						for (int k = 0; k <= ((isOld || isMusic) ? UP : 6) && isDeep; ++k)
							isDeep = (y - k >= 0 && strips[side].mKinds[(size_t)(y - k)] == 1);
						// And not right above the underside of an island: in a small one, it looked like a dark box stuck onto it
						for (int k = 1; k <= 4 && isDeep; ++k)
							isDeep = (y + k >= height || strips[side].mKinds[(size_t)(y + k)] == 1);
					}
					if (!deepStones.empty())
						isDeep = (deepStones[(size_t)(y * width + x)] != 0);
					const int sheet = isOld ? (castlezone::isOther(x * BLOCK, y * BLOCK, isBox, simple) ? 1 : 0) : isGarden ? tunezone::getSheet(x * BLOCK, y * BLOCK, simple) : isMusic ? tunezone::getBoxSheet(x * BLOCK, y * BLOCK, simple) : 0;
					if (sheet != 0)
						addToHash(77 + (uint64_t)sheet);
					// Right below the brighter ones, it's in their shadow
					bool isShady = false;
					for (int side = 0; side < 3 && isDeep; ++side)
						isShady = isShady || y < 7 || strips[side].mKinds[(size_t)(y - 7)] != 1;
					if (isGarden)
						isShady = ((wood & tunezone::WOOD_IN_SHADOW) != 0 && (y % HALF_BLOCKS) == 0);
					addToHash((isDeep ? 1 : 0) + (isShady ? 2 : 0) + ((wood & ~tunezone::WOOD_IN_SHADOW) << 2));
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
								while (fromBottom < 5 && isLand(px, py + 1 + fromBottom))
									++fromBottom;
								int left = 0, right = 0;
								while (left < 7 && isLand(px - 1 - left, py))
									++left;
								while (right < 7 && isLand(px + 1 + right, py))
									++right;
								pixel = isOld ? castlezone::getLandColor(realX, realY, fromTop, fromBottom, std::min(left, right), left < right, isBox, simple, texture)
									  : isMusic ? tunezone::getLandColor(realX, realY, fromTop, fromBottom, std::min(left, right), left < right, isBox, wood, simple, texture)
												: pinezone::getLandColor(realX, realY, fromTop, fromBottom, std::min(left, right), left < right, isDeep, isCave, simple, texture);
								if (isShady && (!isMusic || isGarden) && !isOld && (py < 3 || (py < 7 && ((px + py) & 1) != 0)))
									pixel = 8;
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
								pixel = isOld ? castlezone::getSlabColor(realX, slabTop, (isEnd && !isNear) ? 0 : 1, isBox) : isMusic ? tunezone::getSlabColor(realX, slabTop, (isEnd && !isNear) ? 0 : 1, isBox) : pinezone::getSlabColor(realX, slabTop, (isEnd && !isNear) ? 0 : 1, isCave);
								++slabTop;
							}
							if (pixel == 0 && hanging != NONE && !isLoop)
								pixel = isOld ? castlezone::getHangingColor(realX, hanging, isBox) : isMusic ? tunezone::getHangingColor(realX, hanging, isBox) : pinezone::getHangingColor(realX, hanging, isCave);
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
			for (int simple = 0; simple < ((isTune(look) || isCastle(look)) ? 4 : 6); ++simple)
			{
				act.mFronts = fronts;
				if (paintLand(act, source, look, simple))
					return true;
			}
			return false;
		}

		// ----- What stands around, and the backgrounds -----

		Picture paintDecor(int kind, Act::Snow look)
		{
			if (isCastle(look))
				return castlezone::paintDecor(kind, look == Act::Snow::TOWER);
			if (isTune(look))
				return tunezone::paintDecor(kind, look == Act::Snow::BOX);
			return pinezone::paintDecor(kind, look == Act::Snow::CAVE);
		}

		static Layer paintPlainLayer(int index, Act::Snow look)
		{
			if (isCastle(look))
				return castlezone::paintLayer(index, look == Act::Snow::TOWER);
			if (isTune(look))
				return tunezone::paintLayer(index, look == Act::Snow::BOX);
			return pinezone::paintLayer(index, look == Act::Snow::CAVE);
		}

		Layer paintLayer(int index, Act::Snow look)
		{
			// The ones in the front move up and down a bit. Going on below, so that there's never a gap
			static const int LOWEST = 128;		// More would need a texture of twice the size
			Layer layer = paintPlainLayer(index, look);
			Picture& picture = layer.mPicture;
			// Behind everything, the sky reaches down to the lower end of the screen
			while (index == 0 && picture.mHeight < 256)
			{
				for (int x = 0; x < picture.mWidth; ++x)
					picture.mPixels.push_back(picture.mPixels[(size_t)((picture.mHeight - 1) * picture.mWidth + x)]);
				++picture.mHeight;
			}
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

		void seatObjects(Act& act)
		{
			struct Foot { uint8_t mType; int mDown; int mHalf; };
			static const Foot FEET[4] = { { 0x01, 16, 15 }, { 0x07, 8, 15 }, { 0x08, 16, 15 }, { 0x34, 24, 7 } };
			const auto getSurface = [&](int layer, int x) -> int
			{
				const std::vector<int16_t>& surface = (layer < 0) ? act.mGround : act.mSurface[layer];
				return (x >= 0 && x < (int)surface.size()) ? surface[(size_t)x] : -1;
			};
			// The next thing above it that somebody could bump into
			const auto getCeiling = [&](int x, int y)
			{
				int ceiling = -1;
				for (int layer = 0; layer < 2; ++layer)
				{
					const int underside = (x >= 0 && x < (int)act.mUnderside[layer].size()) ? act.mUnderside[layer][(size_t)x] : -1;
					if (underside >= 0 && underside < y - 24)
						ceiling = std::max(ceiling, underside);
				}
				return ceiling;
			};
			for (size_t index = 0; index < act.mObjects.size(); ++index)
			{
				auto& object = act.mObjects[index];
				const Foot* foot = nullptr;
				for (const Foot& one : FEET)
				{
					if (one.mType == object.mType)
						foot = &one;
				}
				// Those that point to the side, or down, are at a wall or a ceiling
				if (nullptr == foot || ((object.mType == 0x07 || object.mType == 0x08) && (object.mSubtype & 0x70) != 0))
					continue;
				const int down = object.mY + foot->mDown;
				int layer = -2;
				for (int k = -1; k < 2; ++k)
				{
					const int there = getSurface(k, object.mX);
					if (there >= 0 && std::abs(there - down) <= 12 && (layer == -2 || std::abs(there - down) < std::abs(getSurface(layer, object.mX) - down)))
						layer = k;
				}
				if (layer == -2)
					continue;
				bool hasNeighbors = false;
				for (size_t k = 0; k < act.mObjects.size() && !hasNeighbors; ++k)
					hasNeighbors = (k != index && std::abs(act.mObjects[k].mX - object.mX) < 64 && std::abs(act.mObjects[k].mY - object.mY) < 64);
				int best = 0, bestCost = 1 << 20, highest = 0, lowest = 0;
				const int ceiling = getCeiling(object.mX, object.mY);
				for (int away = 0; away <= (hasNeighbors ? 0 : 24); away += 2)
				{
					for (int side = -1; side <= 1; side += 2)
					{
						const int x = object.mX + away * side;
						int top = 1 << 20, bottom = -1;
						bool isFine = (away == 0) || (getCeiling(x - 12, object.mY) == ceiling && getCeiling(x + 12, object.mY) == ceiling && std::abs(getSurface(layer, x) - getSurface(layer, object.mX)) <= 12);
						for (int k = -foot->mHalf; k <= foot->mHalf && isFine; ++k)
						{
							const int there = getSurface(layer, x + k);
							if (there < 0)
							{
								isFine = (away == 0);
								continue;
							}
							top = std::min(top, there);
							bottom = std::max(bottom, there);
						}
						if (!isFine || bottom < 0)
							continue;
						const int cost = (bottom - top) * 8 + away;
						if (cost < bestCost)
						{
							bestCost = cost;
							best = x;
							highest = top;
							lowest = bottom;
						}
					}
				}
				if (bestCost == 1 << 20)
					continue;
				object.mX = best;
				object.mY = lowest - (lowest - highest) / 3 - foot->mDown;
				if (lowest - highest >= 2)
				{
					madeact::Decor drift;
					drift.mX = best;
					drift.mY = lowest + 6;
					drift.mKind = (uint8_t)DRIFT;
					drift.mFlipped = (getSurface(layer, best + foot->mHalf) < getSurface(layer, best - foot->mHalf));		// Its higher end is where the ground is lower
					act.mDecors.push_back(drift);
				}
			}
			std::stable_sort(act.mObjects.begin(), act.mObjects.end(), [](const madeact::Object& a, const madeact::Object& b)  { return a.mX < b.mX; });
			std::stable_sort(act.mDecors.begin(), act.mDecors.end(), [](const madeact::Decor& a, const madeact::Decor& b)  { return a.mX < b.mX; });
		}

		// ----- Ziplines and ski lifts -----

		int getChainRoom(const Act& act, const madeact::Cable& cable, int x)
		{
			// It has to be in again in time, so this looks ahead
			int room = madeact::CABLE_CHAIN;
			for (int away = -16; away <= 112; away += 16)
			{
				const int at = std::max(cable.mFromX, std::min(x + away, cable.mToX));
				const int y = (int)cable.getY((float)at);
				for (int layer = -1; layer < 2; ++layer)
				{
					const std::vector<int16_t>& surface = (layer < 0) ? act.mGround : act.mSurface[layer];
					const int top = (at >= 0 && at < (int)surface.size()) ? surface[(size_t)at] : -1;
					if (top > y)
						room = std::min(room, top - y - 72 + std::max(away, 0) / 8);
				}
			}
			return std::max(room, 0);
		}

		bool addCables(Act& act, uint32_t seed)
		{
			using madeact::Cable;
			Dice dice(seed ^ 0x6361626cu);
			const int width = act.getWidth();
			const auto isPit = [&](int x)
			{
				return std::any_of(act.mPits.begin(), act.mPits.end(), [x](const madeact::Pit& pit)  { return pit.mIsBottomless && x >= pit.mFromX && x <= pit.mToX; });
			};
			// Where somebody can stand: -1 is the ground, then the routes above it
			const auto getSurface = [&](int layer, int x) -> int
			{
				const std::vector<int16_t>& surface = (layer < 0) ? act.mGround : act.mSurface[layer];
				return (x >= 0 && x < (int)surface.size()) ? surface[(size_t)x] : -1;
			};
			const auto isFlat = [&](int layer, int x, int half)
			{
				const int here = getSurface(layer, x);
				for (int side = -half; side <= half; side += 8)
				{
					const int there = getSurface(layer, x + side);
					if (here < 0 || there < 0 || std::abs(there - here) > 14 || (layer < 0 && isPit(x + side)))
						return false;
				}
				return true;
			};
			const auto isFree = [&](int x, int from, int to)
			{
				const int ground = getSurface(-1, x);
				if (from < 24 || (ground < 0 && !isPit(x)) || (ground >= 0 && !isPit(x) && ground < to))
					return false;
				for (int layer = 0; layer < 2; ++layer)
				{
					const int top = getSurface(layer, x);
					const int underside = (x < (int)act.mUnderside[layer].size()) ? act.mUnderside[layer][(size_t)x] : -1;
					if (top >= 0 && top < to && std::max(underside, top + 40) > from)
						return false;
				}
				return true;
			};
			// Nothing that throws somebody around, or hurts, where people get on and off
			const auto isQuiet = [&](int x, int y)
			{
				if (x < act.mStartX + 160 || x > act.mGateX - 200 || (act.mArenaTo > 0 && x > act.mArenaFrom - 300))
					return false;
				for (const auto& object : act.mObjects)
				{
					if (std::abs(object.mX - x) < 72 && std::abs(object.mY - y) < 120)
						return false;
				}
				for (const madeact::Visitor& visitor : act.mVisitors)
				{
					if (std::abs(visitor.mX - x) < 90 && std::abs(visitor.mY - y) < 140)
						return false;
				}
				for (const madeact::Guest& guest : act.mGuests)
				{
					if (std::abs(guest.mX - x) < 170 && std::abs(guest.mY - y) < 140)
						return false;
				}
				for (const madeact::Whirlwind& wind : act.mWhirlwinds)
				{
					if (std::abs(wind.mX - x) < 100)
						return false;
				}
				return std::none_of(act.mSecrets.begin(), act.mSecrets.end(), [&](const madeact::Secret& secret)
					{ return x > secret.mFromX - 60 && x < secret.mToX + 60 && y > secret.mFromY - 20 && y < secret.mToY + 80; });
			};
			const auto isAlone = [&](int from, int to)
			{
				return std::none_of(act.mCables.begin(), act.mCables.end(), [&](const Cable& other)  { return from < other.mToX + 260 && to > other.mFromX - 260; });
			};
			const auto isWayFree = [&](const Cable& cable)
			{
				const bool isZipline = (cable.mKind == Cable::Kind::ZIPLINE);
				for (int x = cable.mFromX - 8; x <= cable.mToX + 8; x += 8)
				{
					const int y = (int)cable.getY((float)x);
					// Whoever rides it: hanging on the handle, or standing on the seat
					if (!isFree(x, y - 14, y + (isZipline ? 70 : 60)))
						return false;
				}
				for (const madeact::Visitor& visitor : act.mVisitors)
				{
					const int y = visitor.mY - visitor.mUp;
					if (madeact::canHurt(visitor.mKind) && visitor.mX > cable.mFromX - 60 && visitor.mX < cable.mToX + 60 && std::abs((float)y - cable.getY((float)visitor.mX) - 45.0f) < 125.0f)
						return false;
					// Balloons and the like would only be in the way
					if (visitor.mX > cable.mFromX - 40 && visitor.mX < cable.mToX + 200 && std::abs((float)y - cable.getY((float)visitor.mX) - 60.0f) < 90.0f)
						return false;
				}
				// Whoever lets go at the end is fast
				return !isZipline || std::none_of(act.mPits.begin(), act.mPits.end(), [&](const madeact::Pit& pit)
					{ return pit.mIsBottomless && pit.mToX > cable.mToX && pit.mFromX < cable.mToX + 380; });
			};
			const auto addPosts = [&](Cable& cable, int distance)
			{
				const int count = std::max((cable.mToX - cable.mFromX) / distance, 1);
				for (int k = 0; k <= count; ++k)
				{
					Cable::Post post;
					post.mX = cable.mFromX + (cable.mToX - cable.mFromX) * k / count;
					post.mTop = (int)cable.getY((float)post.mX);
					// On whatever comes first below it
					for (int layer = -1; layer < 2; ++layer)
					{
						const int surface = isFlat(layer, post.mX, 8) ? getSurface(layer, post.mX) : -1;
						if (surface > post.mTop + 40 && (post.mFoot == 0 || surface < post.mFoot))
							post.mFoot = surface;
					}
					if (post.mFoot > 0 && (post.mFoot - post.mTop < 300 || k == 0 || k == count))
						cable.mPosts.push_back(post);
				}
			};

			const auto addRings = [&](const Cable& cable)
			{
				for (int x = cable.mFromX + 150; x < cable.mToX - 120; x += 150)
				{
					for (int k = 0; k < 2; ++k)
					{
						madeact::Ring ring;
						ring.mX = x + k * 24;
						ring.mY = (int)cable.getY((float)ring.mX) + madeact::CABLE_HANDLE + 20 + std::min(getChainRoom(act, cable, ring.mX), (ring.mX - cable.mFromX) / 5);
						if (std::none_of(act.mRings.begin(), act.mRings.end(), [&](const madeact::Ring& other)  { return std::abs(other.mX - ring.mX) < 18 && std::abs(other.mY - ring.mY) < 18; }))
							act.mRings.push_back(ring);
					}
				}
			};

			// The chasms first, there's no other way across. The hook waits right behind the edge, so whoever runs off it gets hold of it, too
			for (const madeact::Pit& pit : act.mPits)
			{
				if (pit.mShape != madeact::Pit::Shape::CHASM)
					continue;
				Cable cable;
				cable.mKind = Cable::Kind::ZIPLINE;
				cable.mFromX = pit.mFromX - 28;
				cable.mStart = 28 + 16;
				cable.mToX = pit.mToX + 72;
				if (!isFlat(-1, cable.mFromX - 16, 24) || !isFlat(-1, cable.mToX, 24))
					return false;
				cable.mFromY = getSurface(-1, cable.mFromX) - 84;
				cable.mToY = getSurface(-1, cable.mToX) - 76;
				cable.mSag = (cable.mToX - cable.mFromX) / 40;
				// It's the only way across, so everything else has to make room; just the springs stay, they may be needed to get here
				const auto isInWay = [&](int x, int y)
				{
					const int rider = (int)cable.getY((float)std::max(cable.mFromX, std::min(x, cable.mToX))) + 60;
					return x > cable.mFromX - 170 && x < cable.mToX + 230 && std::abs(y - rider) < 170;
				};
				act.mGuests.erase(std::remove_if(act.mGuests.begin(), act.mGuests.end(), [&](const madeact::Guest& guest)
					{ return isInWay(guest.mX, guest.mY); }), act.mGuests.end());
				act.mVisitors.erase(std::remove_if(act.mVisitors.begin(), act.mVisitors.end(), [&](const madeact::Visitor& visitor)
					{ return isInWay(visitor.mX, visitor.mY - visitor.mUp) || isInWay(visitor.mX, visitor.mY); }), act.mVisitors.end());
				act.mWhirlwinds.erase(std::remove_if(act.mWhirlwinds.begin(), act.mWhirlwinds.end(), [&](const madeact::Whirlwind& wind)
					{ return wind.mX > cable.mFromX - 170 && wind.mX < cable.mToX + 230; }), act.mWhirlwinds.end());
				act.mObjects.erase(std::remove_if(act.mObjects.begin(), act.mObjects.end(), [&](const auto& object)
					{ return (object.mType == 0xad || object.mType == 0xae || object.mType == 0xb6) && isInWay(object.mX, object.mY); }), act.mObjects.end());
				if (std::any_of(act.mObjects.begin(), act.mObjects.end(), [&](const auto& object)
					{ return (std::abs(object.mX - cable.mFromX) < 48 || std::abs(object.mX - cable.mToX) < 48) && isInWay(object.mX, object.mY) && std::abs(object.mY - cable.getY((float)object.mX) - 60.0f) < 90.0f; }))
					return false;
				if (cable.mFromX < act.mStartX + 200 || cable.mToX > act.mGateX - 200 || (act.mArenaTo > 0 && cable.mToX > act.mArenaFrom - 300) || !isAlone(cable.mFromX, cable.mToX) || !isWayFree(cable))
					return false;
				addPosts(cable, 100000);
				if (cable.mPosts.size() < 2)
					return false;
				addRings(cable);
				act.mCables.push_back(cable);
			}

			// Several places for each, and the best ones get it
			struct Idea { Cable mCable; int mWorth; };
			for (int kind = 0; kind < 2; ++kind)
			{
				const bool isZipline = (kind == 0);
				std::vector<Idea> ideas;
				for (int from = act.mStartX + 160 + dice.get(32); from < width - 700; from += 32)
				{
					for (int layer = isZipline ? 1 : 0; layer >= -1; --layer)
					{
						if (!isFlat(layer, from, isZipline ? 16 : 32) || !isQuiet(from, getSurface(layer, from)))
							continue;
						const int foot = getSurface(layer, from);
						bool isFound = false;
						for (int length = isZipline ? 1300 : 900; length >= (isZipline ? 380 : 300) && !isFound; length -= 40)
						{
							const int to = from + length;
							for (int target = isZipline ? -1 : 1; target >= -1 && target < 2 && !isFound; target += (isZipline ? 1 : -1))
							{
								if (!isFlat(target, to, 24) || (!isZipline && !isFlat(target, to + 40, 24)))
									continue;
								const int end = getSurface(target, to);
								Cable cable;
								cable.mKind = isZipline ? Cable::Kind::ZIPLINE : Cable::Kind::CHAIRS;
								cable.mFromX = from;
								cable.mFromY = foot - (isZipline ? 84 : 72);
								cable.mToX = to;
								cable.mToY = end - (isZipline ? 76 : 92);
								cable.mSag = length / (isZipline ? 40 : 60);
								const int down = cable.mToY - cable.mFromY;
								if (isZipline ? (down * 100 < length * 14 || down * 100 > length * 62) : (-down * 100 < length * 18 || -down * 100 > length * 85))
									continue;
								if (!isQuiet(to, end) || !isWayFree(cable))
									continue;
								isFound = true;
								ideas.push_back(Idea { cable, length + dice.get(300) + std::abs(down) / 2 });
							}
						}
					}
				}
				std::stable_sort(ideas.begin(), ideas.end(), [](const Idea& a, const Idea& b)  { return a.mWorth > b.mWorth; });
				int left = 2 + dice.get(2);
				for (Idea& idea : ideas)
				{
					if (left == 0)
						break;
					if (!isAlone(idea.mCable.mFromX, idea.mCable.mToX))
						continue;
					addPosts(idea.mCable, isZipline ? 100000 : 230);
					if (idea.mCable.mPosts.size() < 2)
						continue;
					--left;
					if (isZipline)
						addRings(idea.mCable);		// Something to collect on the way down
					act.mCables.push_back(idea.mCable);
				}
			}
			std::stable_sort(act.mRings.begin(), act.mRings.end(), [](const madeact::Ring& a, const madeact::Ring& b)  { return a.mX < b.mX; });
			std::stable_sort(act.mCables.begin(), act.mCables.end(), [](const Cable& a, const Cable& b)  { return a.mFromX < b.mFromX; });
			// Nobody has to let go because of a badnik. For the guests, it's the ground below them that counts
			const auto isInWay = [&](int x, int y, int above, int below)
			{
				return std::any_of(act.mCables.begin(), act.mCables.end(), [&](const Cable& cable)
				{
					const int rider = (int)cable.getY((float)x) + 55;
					return x > cable.mFromX - 60 && x < cable.mToX + 330 && y > rider - above && y < rider + below;
				});
			};
			act.mObjects.erase(std::remove_if(act.mObjects.begin(), act.mObjects.end(), [&](const auto& object)
				{ return (object.mType == 0xad || object.mType == 0xae) && isInWay(object.mX, object.mY, 110, 110); }), act.mObjects.end());
			act.mGuests.erase(std::remove_if(act.mGuests.begin(), act.mGuests.end(), [&](const madeact::Guest& guest)
				{ return isInWay(guest.mX, guest.mY, 50, 190); }), act.mGuests.end());
			act.mVisitors.erase(std::remove_if(act.mVisitors.begin(), act.mVisitors.end(), [&](const madeact::Visitor& visitor)
				{ return madeact::isEnemy(visitor.mKind) && isInWay(visitor.mX, visitor.mY, 50, 190); }), act.mVisitors.end());
			// No tree in the middle of where people get on
			act.mDecors.erase(std::remove_if(act.mDecors.begin(), act.mDecors.end(), [&](const madeact::Decor& decor)
			{
				for (const Cable& cable : act.mCables)
				{
					for (const Cable::Post& post : cable.mPosts)
					{
						if (std::abs(decor.mX - post.mX) < 60 && std::abs(decor.mY - post.mFoot) < 30)
							return true;
					}
				}
				return false;
			}), act.mDecors.end());
			return true;
		}
	}
}

#endif
