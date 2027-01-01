/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSCastleZone.h"
#include "oxygen/platform/3ds/N3DSCastleArt.h"
#include "oxygen/platform/3ds/N3DSZonePainter.h"

#include <cmath>
#include <cstdlib>


namespace n3ds
{
	namespace castlezone
	{
		using snowzone::Canvas;
		using snowzone::Dice;
		using snowzone::Layer;
		using snowzone::Picture;
		using snowzone::rgb;

		namespace
		{
			// ----- The land -----

			// White, two pale violets, violet, two dark ones, one between them, the outline, yellow, gold, its shadow, three greens, red
			const uint16_t YARD_COLORS[16] = { 0x000, 0xeee, 0xecc, 0xe8a, 0xa46, 0x824, 0x402, 0x624, 0x202, 0x4ee, 0x0ae, 0x04a, 0x4ea, 0x4a4, 0x462, 0x22c };
			const uint16_t DARK_YARD_COLORS[16] = { 0x000, 0xc88, 0xa68, 0x846, 0x624, 0x412, 0x200, 0x412, 0x202, 0x28c, 0x048, 0x024, 0x484, 0x262, 0x240, 0x206 };
			// White, pale gold, gold, brass, dark brass, two greys of the walls, the outline, two darker ones, two reds, what glows, two steels
			const uint16_t TOWER_COLORS[16] = { 0x000, 0xeee, 0xaee, 0x2ce, 0x06a, 0x024, 0x646, 0x424, 0x202, 0xa88, 0x202, 0x22e, 0x006, 0xee6, 0xcaa, 0x866 };
			const uint16_t DARK_TOWER_COLORS[16] = { 0x000, 0xaac, 0x48a, 0x048, 0x024, 0x002, 0x424, 0x202, 0x202, 0x644, 0x202, 0x006, 0x002, 0xa82, 0x866, 0x422 };

			const int TEXTURE = 64;

			const int8_t GRASS[32] = { 9, 10, 10, 11, 11, 12, 12, 11, 11, 10, 10, 9, 9, 8, 9, 9, 10, 11, 11, 12, 13, 12, 12, 11, 10, 10, 9, 9, 8, 8, 8, 9 };
			const int8_t TIPS[32] = { 1, 3, 0, 2, 4, 0, 1, 3, 1, 0, 3, 1, 0, 2, 4, 1, 0, 2, 3, 0, 1, 3, 0, 2, 4, 1, 0, 3, 1, 0, 3, 2 };
			const int8_t BLADES[32] = { 2, 3, 0, 1, 3, 2, 0, 3, 1, 2, 0, 3, 2, 0, 1, 3, 0, 2, 3, 1, 0, 3, 2, 1, 0, 3, 0, 2, 3, 0, 1, 0 };
			const int BAND = 24;			// So far down goes what follows the surface
			const int RAIL = 13;			// The tower's edge: a rail with teeth

			// His moustache, carved into the stone. L is where the light falls, M the stone, D its lower side, K the cut around it
			const char* const CARVED[12] =
			{
				".........KKKK.........",
				"..K.....KLLLLK.....K..",
				".KLK...KLMMMMLK...KLK.",
				"KLMK..KLMMMMMMLK..KMLK",
				"KLMMKKLMMMMMMMMLKKMMLK",
				"KLMMMMMMMMMMMMMMMMMMDK",
				"KMMMMMMMMMMMMMMMMMMMDK",
				".KDMMMMMMMDDMMMMMMMDK.",
				".KDDMMMMMDKKDMMMMMDDK.",
				"..KDDDDDDK..KDDDDDDK..",
				"...KKDDKK....KKDDKK...",
				".....KK........KK.....",
			};

			// How the yard's stones lie: a mosaic of several sizes, in blocks of 16 pixels. It goes on over the edges, so no seam runs through
			const Stone STONES[7] = { { 0, 0, 2, 2 }, { 2, 1, 2, 2 }, { 2, 3, 1, 2 }, { 3, 0, 1, 1 }, { 0, 2, 2, 1 }, { 3, 3, 2, 1 }, { 1, 3, 1, 1 } };
			const Stone FEWER_STONES[4] = { { 0, 0, 2, 2 }, { 0, 2, 2, 1 }, { 0, 3, 1, 1 }, { 1, 3, 1, 1 } };
			const Stone FEWEST_STONES[3] = { { 0, 0, 2, 1 }, { 0, 1, 1, 1 }, { 1, 1, 1, 1 } };

			const Stone PLATE = { 0, 0, 4, 4 };

			float getNoise(float x, float y, int seed)
			{
				const auto at = [&](int px, int py)
				{
					uint32_t value = (uint32_t)(px * 374761393) + (uint32_t)(py * 668265263) + (uint32_t)(seed * 974634777);
					value = (value ^ (value >> 13)) * 1274126177u;
					return (float)((value ^ (value >> 16)) & 255) / 255.0f;
				};
				const int left = (int)std::floor(x), top = (int)std::floor(y);
				float u = x - (float)left, v = y - (float)top;
				u = u * u * (3.0f - 2.0f * u);
				v = v * v * (3.0f - 2.0f * v);
				return (at(left, top) * (1.0f - u) + at(left + 1, top) * u) * (1.0f - v) + (at(left, top + 1) * (1.0f - u) + at(left + 1, top + 1) * u) * v;
			}

			// The height of roughly hewn stone: ridges that run down to the left
			float getRough(int x, int y, int seed)
			{
				const float along = (float)(x - y) * 0.7f, across = (float)(x + y) * 0.7f;
				const float bent = along + 2.2f * getNoise(across / 6.0f + 20.0f, 4.0f, seed + 9);
				return getNoise(bent / 3.2f + 40.0f, across / 15.0f + 40.0f, seed) + 0.5f * getNoise(bent / 7.0f + 90.0f, across / 10.0f + 90.0f, seed + 7);
			}

			// One stone. The corner of some has come off, there it's smooth and dark
			uint8_t getStoneColor(int x, int y, int width, int height, int kind, int seed)
			{
				// Light, its highlight, its shade, and a deep one: pale stone, violet stone, and the one with gold in it
				static const uint8_t SHADES[3][4] = { { 2, 1, 3, 4 }, { 4, 3, 5, 7 }, { 11, 10, 6, 8 } };
				const uint8_t (&shades)[4] = SHADES[kind];
				const int right = width - 1 - x, bottom = height - 1 - y;
				if (right == 0 || bottom == 0)
					return 8;
				if ((x == 0 && y == 0) || (right == 1 && bottom == 1))
					return shades[2];
				if (right == 1 || bottom == 1)
					return shades[3];
				if (x == 0 || y == 0)
					return (getNoise((float)(x + y) * 0.35f, 3.0f, seed) < 0.28f) ? shades[0] : shades[1];
				if (width >= 32 || height >= 32)
				{
					const float wobble = getNoise((float)(x - y) * 0.30f + 50.0f, 8.0f, seed + 3) * 5.0f;
					const float cut = (float)(right * 10 + bottom * 13) * 0.1f + wobble - (float)std::min(width, height) * ((width == height) ? 0.72f : 0.95f);
					if (cut < 0.0f)
						return (cut > -1.3f) ? shades[1] : (cut > -2.4f) ? 8 : (kind == 0) ? ((right <= 3 || bottom <= 3) ? 4 : 5) : ((right <= 3 || bottom <= 3) ? 5 : 6);
				}
				const float slope = getRough(x + 1, y + 1, seed) - getRough(x - 1, y - 1, seed);
				if (slope > 0.19f)
					return shades[1];
				return (slope > -0.15f) ? shades[0] : (slope > -0.28f) ? shades[2] : shades[3];
			}

			// Twice: the second time, his moustache is carved into the widest stone
			std::vector<uint8_t> paintStones(int simple)
			{
				static const uint8_t KINDS[7] = { 0, 1, 2, 1, 1, 0, 0 };
				std::vector<uint8_t> result((size_t)(TEXTURE * TEXTURE * 2));
				int num = 0, size = 0;
				const Stone* stones = getStones(false, simple, num, size);
				for (int y = 0; y < TEXTURE; ++y)
				{
					for (int x = 0; x < TEXTURE; ++x)
					{
						for (int k = 0; k < num; ++k)
						{
							const int width = stones[k].mWidth * 16, height = stones[k].mHeight * 16;
							const int across = (x - stones[k].mX * 16 + TEXTURE) % size, down = (y - stones[k].mY * 16 + TEXTURE) % ((simple == 2) ? TEXTURE : size);
							if (across >= width || down >= height)
								continue;
							uint8_t pixel = getStoneColor(across, down, width, height, (simple >= 2) ? ((k == 2) ? 2 : (k & 1)) : KINDS[k], k * 5 + 11);
							result[(size_t)(y * TEXTURE + x)] = pixel;
							if (k == 1 && simple < 2)
							{
								const int column = across - 5, row = down - 9;
								if (across == 2 || down == 2 || across == 28 || down == 28)
									pixel = (across >= 2 && down >= 2 && across <= 28 && down <= 28) ? ((across == 2 || down == 2) ? 8 : 3) : pixel;
								else if (across > 2 && down > 2 && across < 28 && down < 28)
								{
									const char letter = (column >= 0 && column < 22 && row >= 0 && row < 12) ? CARVED[row][column] : '.';
									pixel = (letter == 'L') ? 1 : (letter == 'M') ? ((row < 5) ? 2 : 3) : (letter == 'D') ? 4 : (letter == 'K') ? 8 : (down < 6 || across < 5) ? 6 : 7;
								}
							}
							result[(size_t)((y + TEXTURE) * TEXTURE + x)] = pixel;
							break;
						}
					}
				}
				return result;
			}

			// A plate of steel with rivets and a pipe of brass all around, and then the same with a window to the works behind it
			std::vector<uint8_t> paintPlates(int simple)
			{
				std::vector<uint8_t> result((size_t)(TEXTURE * TEXTURE * 2));
				struct Wheel { int mX, mY; float mRadius; int mTeeth; float mTurn; bool mIsSteel; };
				static const Wheel WHEELS[3] = { { 43, 22, 9.0f, 8, 0.2f, true }, { 27, 36, 14.5f, 11, 0.12f, false }, { 47, 46, 7.5f, 7, 0.3f, true } };
				for (int k = 0; k < TEXTURE * TEXTURE * 2; ++k)
				{
					const int x = k % TEXTURE, y = (k / TEXTURE) % TEXTURE;
					const bool hasWindow = (k >= TEXTURE * TEXTURE);
					const int right = TEXTURE - 1 - x, bottom = TEXTURE - 1 - y;
					const int side = std::min(std::min(x, right), std::min(y, bottom));
					const bool isLit = (std::min(x, y) < std::min(right, bottom));
					uint8_t pixel = 9;
					if (side <= 1)
					{
						// The pipe, with a joint where four of them meet
						const bool isAcross = (std::min(y, bottom) <= 1);
						const int along = isAcross ? std::min(x, right) : std::min(y, bottom);
						pixel = (side == 0) ? 3 : 4;
						if (along < 5)
							pixel = (along == 4) ? 8 : (side == 0) ? 1 : 3;
					}
					else if (side == 2)
						pixel = (std::min(x, right) < 5 && std::min(y, bottom) < 5) ? 4 : 8;
					else if (side <= 4)
						pixel = isLit ? ((side == 3) ? 1 : 14) : ((side == 3) ? 7 : 6);
					else if (side >= 7 && side <= 8 && ((side == std::min(x, right)) ? (((y - 7) % 12) <= 1) : (((x - 7) % 12) <= 1)))
						pixel = ((x + y) & 1) ? 15 : (((side == std::min(x, right)) ? ((y - 7) % 12) : ((x - 7) % 12)) == 0 && side == 7) ? 1 : 7;		// A rivet
					else if (side >= 11)
					{
						const int innerSide = side - 11;
						if (hasWindow)
						{
							if (innerSide == 0)
								pixel = isLit ? 6 : 14;
							else if (innerSide == 1)
								pixel = isLit ? 7 : 1;
							else
							{
								pixel = (innerSide < 4 && isLit) ? 8 : ((y % 8) == 3 && innerSide > 4) ? 7 : 10;
								for (const Wheel& wheel : WHEELS)
								{
									const int dx = x - wheel.mX, dy = y - wheel.mY;
									const float distance = std::sqrt((float)(dx * dx + dy * dy));
									const float turn = std::atan2((float)dy, (float)dx) + wheel.mTurn;
									const float edge = (std::cos(turn * (float)wheel.mTeeth) > 0.0f) ? wheel.mRadius : (wheel.mRadius - 3.0f);
									if (distance > edge + 1.0f)
										continue;
									const float share = distance / wheel.mRadius;
									const float light = (float)(-dx - dy) / std::max(distance, 1.0f);
									const uint8_t glow = wheel.mIsSteel ? 1 : 2, bright = wheel.mIsSteel ? 14 : 3, middle = wheel.mIsSteel ? 15 : 4, dark = wheel.mIsSteel ? 6 : 5;
									if (distance > edge || (share > 0.52f && share < 0.60f))
										pixel = 8;
									else if (share < 0.16f)
										pixel = (light > 0.0f) ? 11 : 12;
									else if (distance > edge - 1.5f)
										pixel = (light > 0.9f) ? glow : (light > -0.2f) ? bright : dark;
									else
										pixel = (light > 1.15f) ? glow : (light > 0.55f) ? bright : (light > -0.75f) ? middle : dark;
								}
							}
						}
						else
						{
							// A raised plate in the middle, and two slots to let the heat out
							if (innerSide == 0)
								pixel = isLit ? 14 : 6;
							else if (innerSide == 1)
								pixel = isLit ? 1 : 7;
							else if (innerSide == 2 && !isLit)
								pixel = 6;
							else
								pixel = (x + y < 50) ? 14 : (x + y < 78) ? 9 : 15;
							const int slot = (y < 32) ? y : (63 - y);
							if (x >= 21 && x <= 42 && slot >= 21 && slot <= 24 && innerSide > 4)
								pixel = (slot == 21 || x == 21) ? 7 : (slot == 24 || x == 42) ? 14 : 8;
						}
					}
					result[(size_t)k] = pixel;
				}
				if (simple >= 2)
					std::copy_n(result.begin(), TEXTURE * TEXTURE, result.begin() + TEXTURE * TEXTURE);
				if (simple >= 3)
				{
					// The plate is nearly the same on both sides anyway
					for (int k = 0; k < TEXTURE * TEXTURE * 2; ++k)
					{
						if (k % TEXTURE >= TEXTURE / 2)
							result[(size_t)k] = result[(size_t)(k / TEXTURE * TEXTURE + TEXTURE - 1 - k % TEXTURE)];
					}
				}
				return result;
			}
		}

		const Stone* getStones(bool isTower, int simple, int& outNumber, int& outSize)
		{
			if (isTower)
			{
				outNumber = 1;
				outSize = TEXTURE;
				return &PLATE;
			}
			outNumber = (simple >= 3) ? 3 : (simple == 2) ? 4 : 7;
			outSize = (simple >= 2) ? 32 : 64;
			return (simple >= 3) ? FEWEST_STONES : (simple == 2) ? FEWER_STONES : STONES;
		}

		bool isOther(int x, int y, bool isTower, int simple)
		{
			const int column = x >> 6, row = y >> 6;
			if (isTower)
				return (simple < 2 && ((column + row) & 1) != 0);
			return (simple < 1 && ((column * 5 + row * 3) % 7) == 2);
		}

		const uint16_t* getColors(bool isTower, bool isDark)  { return isDark ? (isTower ? DARK_TOWER_COLORS : DARK_YARD_COLORS) : (isTower ? TOWER_COLORS : YARD_COLORS); }
		std::vector<uint8_t> paintTexture(bool isTower, int simple)  { return isTower ? paintPlates(simple) : paintStones(simple); }

		uint8_t getLandColor(int x, int y, int fromTop, int fromBottom, int fromSide, bool isLeftSide, bool isTower, int simple, const std::vector<uint8_t>& texture)
		{
			const uint8_t inside = texture[(size_t)(((y & (TEXTURE - 1)) + (isOther(x, y, isTower, simple) ? TEXTURE : 0)) * TEXTURE + (x & (TEXTURE - 1)))];
			if (isTower)
			{
				if (fromTop < RAIL)
				{
					// A brass rail, polished by many feet, with teeth below
					if (fromTop < 6)
						return (fromTop == 0) ? 1 : (fromTop == 1) ? 2 : (fromTop <= 3) ? 3 : (fromTop == 4) ? 4 : 5;
					const int across = x & 15, down = fromTop - 6;
					const int half = (down < 5) ? (6 - down / 2) : 3;
					const int side = across - 7;
					if (std::abs(side) > half || down == 6)
						return (down < 2) ? 8 : 10;
					return (std::abs(side) == half || down == 5) ? 8 : (side < -1) ? 2 : (side < 2) ? 3 : 4;
				}
				if (fromBottom == 0 || fromSide == 0)
					return 8;
				if (fromBottom <= 3)
					return (fromBottom == 3) ? 3 : (fromBottom == 2) ? 4 : 5;
				if (fromSide <= 3)
					return isLeftSide ? ((fromSide == 1) ? 2 : (fromSide == 2) ? 3 : 5) : (fromSide == 1) ? 5 : (fromSide == 2) ? 4 : 8;
				return (fromTop < RAIL + 3) ? 10 : inside;
			}

			// Thick grass in tufts, whose dark ends hang over the stones
			const int column = x & 31;
			const int grass = GRASS[column], tip = grass + TIPS[column];
			if (fromTop < grass)
			{
				if (fromTop == 0)
					return 12;
				const int blade = BLADES[column];
				return (blade == 0) ? 14 : (fromTop < 3) ? 12 : (fromTop < grass / 2 + blade) ? ((blade == 3) ? 12 : 13) : (blade == 3) ? 13 : 14;
			}
			if (fromTop < tip)
				return 8;
			if (fromTop < BAND)
			{
				// Below it, a row of pale stones and a golden rope that he insisted on
				if (fromTop >= BAND - 6)
				{
					const int down = fromTop - (BAND - 6), twist = (x + down) & 7;
					if (down == 0 || down == 5)
						return 8;
					return (twist == 0) ? 8 : (down == 4) ? 11 : (twist < 3) ? ((down == 1) ? 1 : 9) : (twist < 6) ? 10 : 11;
				}
				if (column == 15 || column == 31)
					return 8;
				const float slope = getRough((x & 31) + 1, fromTop + 1, 5) - getRough((x & 31) - 1, fromTop - 1, 5);
				return ((column & 15) == 0) ? 1 : ((column & 15) == 14) ? 4 : (fromTop <= tip + 1) ? 5 : (slope > 0.20f) ? 1 : (slope > -0.22f) ? 2 : 3;
			}
			if (fromBottom == 0 || fromSide == 0)
				return 8;
			if (fromBottom <= 2)
				return (fromBottom == 2) ? 5 : 6;
			if (fromSide <= 2)
				return isLeftSide ? ((fromSide == 1) ? 2 : 3) : (fromSide == 1) ? 6 : 5;
			return (fromTop < BAND + 2) ? 8 : inside;
		}

		// The ones to jump through from below: planks on a chain, or a clock's hand
		uint8_t getSlabColor(int x, int fromTop, int fromSide, bool isTower)
		{
			const int across = x & 15;
			if (isTower)
			{
				if (fromTop < 9)
				{
					if (fromSide == 0 || fromTop == 0 || fromTop == 8)
						return 8;
					if (fromTop == 1)
						return 1;
					const int side = across - 8, down = fromTop - 4;
					if (side * side + down * down <= 5)
						return (side + down < -1) ? 1 : (side + down > 1) ? 12 : 11;
					return (fromTop == 2) ? 2 : (fromTop <= 5) ? 3 : (fromTop == 6) ? 4 : 5;
				}
				// Little weights below it
				const int down = fromTop - 9, side = across - 8;
				if (down < 4)
					return (side == 0) ? 15 : 0;
				if (down > 11 || std::abs(side) > ((down == 4 || down == 11) ? 2 : 3))
					return 0;
				return (down == 4 || down == 11 || std::abs(side) == 3) ? 8 : (side < 0) ? 2 : (side == 0) ? 3 : 4;
			}
			if (fromTop < 10)
			{
				if (fromSide == 0 || fromTop == 0 || fromTop == 9 || across == 15)
					return 8;
				if (fromTop >= 7)
					return 5;			// The end of each plank, in the shadow
				if (across >= 6 && across <= 8 && fromTop >= 3 && fromTop <= 5)
					return (across == 6 && fromTop == 3) ? 9 : (across == 8 || fromTop == 5) ? 11 : 10;		// Nails, golden ones
				return (fromTop == 1) ? 2 : (across == 0) ? 3 : (across == 14) ? 5 : (((x >> 4) & 1) == 0) ? 4 : ((fromTop < 4) ? 3 : 4);
			}
			// The chain hangs from plank to plank
			const int position = x & 31, down = fromTop - 10;
			const int sag = 7 - ((position - 15) * (position - 15)) / 34;
			const int link = position & 3;
			return (down == sag) ? ((link < 2) ? 9 : 10) : (down == sag + 1) ? ((link == 1 || link == 2) ? 8 : 11) : (down < sag && (position == 0 || position == 31)) ? 11 : 0;
		}

		uint8_t getHangingColor(int x, int down, bool isTower)
		{
			struct Hanging { int8_t mX, mLength; };
			static const Hanging LAMPS[2] = { { 14, 6 }, { 45, 13 } };
			static const Hanging PENDULUMS[2] = { { 18, 16 }, { 49, 9 } };
			const int position = x & 63;
			for (int k = 0; k < 2; ++k)
			{
				const Hanging& hanging = isTower ? PENDULUMS[k] : LAMPS[k];
				const int side = position - hanging.mX;
				if (std::abs(side) > 6)
					continue;
				if (down < hanging.mLength)
				{
					if (isTower)
						return (side == 0) ? 3 : (side == 1) ? 5 : 0;
					return (side == 0) ? (((down & 3) == 3) ? 8 : 10) : (std::abs(side) == 1 && (down & 3) == 1) ? 11 : 0;
				}
				const int below = down - hanging.mLength;
				if (isTower)
				{
					const int height = below - 5;
					const int distance = side * side + height * height;
					if (distance > 32)
						return 0;
					return (distance > 22) ? 8 : (side + height < -4) ? 1 : (side + height < -1) ? 2 : (side + height < 4) ? 3 : 4;
				}
				// A lantern: a roof, glass with a fire in it, and a floor
				static const int8_t HALVES[14] = { 1, 2, 4, 5, 4, 4, 4, 4, 4, 4, 4, 5, 3, 1 };
				if (below > 13 || std::abs(side) > HALVES[below])
					return 0;
				if (below <= 3 || below >= 11)
					return (std::abs(side) == HALVES[below] || below == 3 || below == 13) ? 8 : (side < 0) ? 10 : 11;
				if (std::abs(side) == 4)
					return 8;
				return (side * side + (below - 8) * (below - 8) <= 3) ? 1 : (std::abs(side) <= 1 && below >= 5) ? 9 : (below >= 6 && std::abs(side) <= 2) ? 9 : 10;
			}
			return 0;
		}

		// Barrels, the biggest ones in the cellar. The patterns are used like the drums in the zone made of music
		std::vector<uint8_t> paintBarrelPatterns(bool isTower)
		{
			uint8_t pixels[48][32] = { { 0 } };
			const uint8_t gold[4] = { (uint8_t)(isTower ? 1 : 9), (uint8_t)(isTower ? 3 : 10), (uint8_t)(isTower ? 4 : 11), 8 };
			const uint8_t wood[4] = { (uint8_t)(isTower ? 14 : 3), (uint8_t)(isTower ? 15 : 4), (uint8_t)(isTower ? 7 : 5), (uint8_t)(isTower ? 9 : 6) };
			for (int y = 0; y < 47; ++y)
			{
				for (int x = 0; x < 32; ++x)
				{
					uint8_t& pixel = pixels[y][x];
					const bool isHoop = (y >= 5 && y < 11) || (y >= 41 && y < 47);
					const int stave = x & 7;
					if (y < 5)
						pixel = (y == 0 || y == 4) ? 8 : (y == 1) ? wood[0] : wood[1];
					else if (isHoop)
					{
						const int line = (y < 11) ? (y - 5) : (y - 41);
						pixel = (line == 0 || line == 5) ? 8 : (line == 1) ? gold[0] : (line <= 3) ? gold[1] : gold[2];
					}
					else
						pixel = (stave == 7) ? 8 : (stave == 0) ? wood[0] : (stave >= 5) ? wood[2] : (y == 11 || y == 40) ? wood[3] : wood[1];
					if (y >= 16 && x < 5 && !isHoop)
						pixel = (x == 0) ? 8 : (x < 3) ? wood[3] : wood[2];
				}
			}
			std::vector<uint8_t> result;
			for (int row = 0; row < 3; ++row)
			{
				for (int column = 0; column < 4; ++column)
				{
					for (int half = 0; half < 2; ++half)
					{
						for (int y = 0; y < 8; ++y)
						{
							for (int x = 0; x < 8; x += 2)
							{
								const uint8_t* source = &pixels[row * 16 + half * 8 + y][column * 8 + x];
								result.push_back((uint8_t)(source[0] << 4 | source[1]));
							}
						}
					}
				}
			}
			return result;
		}

		// ----- What stands around -----

		namespace
		{
			struct Shades { uint32_t mLight, mBright, mMiddle, mDark, mDeep; };
			const uint32_t LINE = rgb(32, 0, 40);
			const Shades GOLD = { rgb(238, 238, 170), rgb(238, 204, 34), rgb(238, 136, 0), rgb(170, 68, 0), rgb(102, 34, 0) };
			const Shades STONE = { rgb(240, 224, 255), rgb(200, 168, 240), rgb(152, 104, 208), rgb(96, 56, 160), rgb(56, 24, 104) };
			const Shades WOOD = { rgb(255, 204, 136), rgb(238, 153, 85), rgb(204, 102, 34), rgb(136, 68, 0), rgb(68, 34, 0) };
			const Shades STEEL = { rgb(255, 255, 255), rgb(204, 204, 238), rgb(136, 136, 204), rgb(68, 68, 136), rgb(34, 34, 68) };
			const Shades LEAF = { rgb(208, 255, 96), rgb(112, 216, 64), rgb(32, 152, 72), rgb(8, 96, 80), rgb(0, 48, 64) };
			const Shades CLOTH = { rgb(255, 176, 176), rgb(255, 80, 88), rgb(208, 24, 56), rgb(136, 0, 48), rgb(80, 0, 40) };
			const Shades GARLIC = { rgb(255, 255, 255), rgb(248, 240, 224), rgb(224, 200, 200), rgb(176, 136, 176), rgb(112, 72, 128) };
			const Shades BARK = { rgb(238, 170, 238), rgb(170, 102, 204), rgb(102, 51, 153), rgb(68, 17, 102), rgb(34, 0, 51) };

			// Hard edges between the shades, like in the game
			uint32_t pick(const Shades& shades, float light)
			{
				return (light > 0.72f) ? shades.mLight : (light > 0.35f) ? shades.mBright : (light > -0.2f) ? shades.mMiddle : (light > -0.65f) ? shades.mDark : shades.mDeep;
			}
			void disc(Canvas& canvas, int middle, int center, float width, float height, const Shades& shades)
			{
				for (int y = -(int)height - 1; y <= (int)height + 1; ++y)
				{
					for (int x = -(int)width - 1; x <= (int)width + 1; ++x)
					{
						const float across = (float)x / width, down = (float)y / height;
						if (across * across + down * down <= 1.0f)
							canvas.set(middle + x, center + y, pick(shades, -across * 0.65f - down * 0.85f + 0.1f));
					}
				}
			}
			void box(Canvas& canvas, int x, int y, int width, int height, uint32_t color)
			{
				for (int k = 0; k < width * height; ++k)
					canvas.set(x + k % width, y + k / width, color);
			}
			// A box with light on its upper left
			void slab(Canvas& canvas, int x, int y, int width, int height, const Shades& shades)
			{
				box(canvas, x, y, width, height, shades.mMiddle);
				box(canvas, x, y, width, 2, shades.mBright);
				box(canvas, x, y, 2, height, shades.mBright);
				box(canvas, x, y + height - 2, width, 2, shades.mDark);
				box(canvas, x + width - 2, y, 2, height, shades.mDark);
				canvas.set(x, y, shades.mLight);
				canvas.set(x + 1, y, shades.mLight);
				canvas.set(x, y + 1, shades.mLight);
			}
			// Round from the left to the right
			void column(Canvas& canvas, int middle, int top, int bottom, int half, const Shades& shades)
			{
				for (int y = top; y < bottom; ++y)
				{
					for (int x = -half; x <= half; ++x)
					{
						const float across = (float)x / ((float)half + 0.5f);
						canvas.set(middle + x, y, (across < -0.8f) ? shades.mMiddle : (across < -0.5f) ? shades.mBright : (across < -0.2f) ? shades.mLight : (across < 0.15f) ? shades.mBright : (across < 0.55f) ? shades.mMiddle : shades.mDark);
					}
				}
			}
			void line(Canvas& canvas, float x, float y, float toX, float toY, float width, const Shades& shades)
			{
				const float length = std::max(std::sqrt((toX - x) * (toX - x) + (toY - y) * (toY - y)), 0.1f);
				const float alongX = (toX - x) / length, alongY = (toY - y) / length;
				const int reach = (int)width + 2;
				for (int py = (int)std::min(y, toY) - reach; py <= (int)std::max(y, toY) + reach; ++py)
				{
					for (int px = (int)std::min(x, toX) - reach; px <= (int)std::max(x, toX) + reach; ++px)
					{
						const float dx = (float)px - x, dy = (float)py - y;
						const float along = std::min(std::max(dx * alongX + dy * alongY, 0.0f), length);
						const float awayX = dx - along * alongX, awayY = dy - along * alongY;
						if (awayX * awayX + awayY * awayY <= width * width)
							canvas.set(px, py, pick(shades, -(awayX * 0.7f + awayY * 0.7f) / std::max(width, 0.1f) + 0.1f));
					}
				}
			}
			void bend(Canvas& canvas, const float (&points)[6], float from, float to, const Shades& shades)
			{
				float lastX = points[0], lastY = points[1];
				for (int k = 1; k <= 20; ++k)
				{
					const float t = (float)k / 20.0f, s = 1.0f - t;
					const float x = s * s * points[0] + 2.0f * s * t * points[2] + t * t * points[4], y = s * s * points[1] + 2.0f * s * t * points[3] + t * t * points[5];
					line(canvas, lastX, lastY, x, y, from + (to - from) * t, shades);
					lastX = x;
					lastY = y;
				}
			}
			void drawGear(Canvas& canvas, int middle, int center, float radius, int teeth, float turn, const Shades& shades)
			{
				const int reach = (int)radius + 2;
				for (int y = -reach; y <= reach; ++y)
				{
					for (int x = -reach; x <= reach; ++x)
					{
						const float distance = std::sqrt((float)(x * x + y * y));
						const float angle = std::atan2((float)y, (float)x) + turn;
						const float edge = (std::cos(angle * (float)teeth) > 0.0f) ? radius : (radius * 0.86f);
						const float share = distance / radius;
						if (distance > edge || (share > 0.30f && share < 0.64f && std::cos(angle * 5.0f) < 0.45f))
							continue;
						const float light = (float)(-x - y) / std::max(distance, 1.0f) * 0.72f;
						const bool isRim = (distance > edge - 2.0f || (share < 0.30f && share > 0.23f) || (share > 0.64f && share < 0.69f));
						canvas.set(middle + x, center + y, (share < 0.10f) ? shades.mDeep : isRim ? ((light > 0.2f) ? shades.mLight : shades.mDark) : (light > 0.55f) ? shades.mBright : (light > -0.5f) ? shades.mMiddle : shades.mDark);
					}
				}
			}
			// His coat of arms: what's under his nose
			void drawMoustache(Canvas& canvas, int middle, int top, int size, uint32_t color)
			{
				static const char* const ROWS[6] = { "#...........#", "##..##.##..##", ".###########.", ".#####.#####.", "..###...###.." };
				for (int row = 0; row < 5; ++row)
				{
					for (int k = 0; k < 13; ++k)
					{
						if (ROWS[row][k] == '#')
							box(canvas, middle - (13 * size) / 2 + k * size, top + row * size, size, size, color);
					}
				}
			}
			void drawCoin(Canvas& canvas, int x, int y)
			{
				disc(canvas, x, y, 4.4f, 3.4f, GOLD);
				box(canvas, x - 1, y - 1, 2, 2, GOLD.mDark);
			}
			void drawCoins(Canvas& canvas, int middle, int bottom, int half, int height, uint32_t seed)
			{
				Dice dice(seed);
				for (int row = height / 4; row >= 0; --row)
				{
					const int reach = half * (height / 4 + 1 - row) / (height / 4 + 1);
					for (int x = -reach; x <= reach; x += 6)
						drawCoin(canvas, middle + x + dice.get(4) - 2, bottom - 4 - row * 4);
				}
			}
			void drawGarlic(Canvas& canvas, int middle, int bottom, float size)
			{
				disc(canvas, middle - (int)(size * 0.45f), bottom - (int)(size * 0.7f), size * 0.62f, size * 0.72f, GARLIC);
				disc(canvas, middle + (int)(size * 0.45f), bottom - (int)(size * 0.7f), size * 0.62f, size * 0.72f, GARLIC);
				disc(canvas, middle, bottom - (int)(size * 0.72f), size * 0.55f, size * 0.78f, GARLIC);
				line(canvas, (float)middle, (float)bottom - size * 1.3f, (float)middle + size * 0.15f, (float)bottom - size * 1.95f, size * 0.17f, LEAF);
			}
			void drawFlame(Canvas& canvas, int middle, int bottom, int height)
			{
				for (int y = 0; y < height; ++y)
				{
					const float share = (float)y / (float)height;
					const int half = (int)((float)height * 0.32f * std::sin(std::min(share * 1.25f + 0.25f, 1.0f) * 3.1f) + 0.9f);
					for (int x = -half; x <= half; ++x)
						canvas.set(middle + x, bottom - y, (std::abs(x) * 2 < half && share < 0.55f) ? rgb(255, 255, 224) : (std::abs(x) < half) ? rgb(255, 224, 64) : rgb(255, 128, 0));
				}
			}
			// A round tower with a pointed roof, and light in its windows
			// Along a curve: ribs that follow it, with knots between them
			void bark(Canvas& canvas, const float (&points)[6], float from, float to)
			{
				for (int k = 0; k <= 120; ++k)
				{
					const float t = (float)k / 120.0f, s = 1.0f - t;
					const float x = s * s * points[0] + 2.0f * s * t * points[2] + t * t * points[4], y = s * s * points[1] + 2.0f * s * t * points[3] + t * t * points[5];
					float alongX = s * (points[2] - points[0]) + t * (points[4] - points[2]), alongY = s * (points[3] - points[1]) + t * (points[5] - points[3]);
					const float length = std::max(std::sqrt(alongX * alongX + alongY * alongY), 0.1f);
					alongX /= length;
					alongY /= length;
					const float half = from + (to - from) * t;
					for (float side = -half; side <= half; side += 0.5f)
					{
						const float share = side / half;
						// Which side the light comes from depends on the way the curve goes
						const float light = -(-alongY * share * 0.75f + alongX * share * 0.65f);
						uint32_t color = (light > 0.45f) ? BARK.mBright : (light > -0.25f) ? BARK.mMiddle : BARK.mDark;
						if (half > 3.0f)
						{
							const float rib = share * half / 3.2f + std::sin((float)k * 0.11f) * 0.45f;
							const float inside = rib - std::floor(rib);
							if (inside < 0.3f)
								color = (light > -0.25f) ? BARK.mDark : BARK.mDeep;
							else if (inside < 0.55f && light > 0.0f)
								color = (light > 0.45f) ? BARK.mLight : BARK.mBright;
						}
						else if (light > 0.6f)
							color = BARK.mLight;
						canvas.set((int)std::lround(x - alongY * side), (int)std::lround(y + alongX * side), color);
					}
				}
			}
			void drawTurret(Canvas& canvas, int middle, int top, int bottom, int half, int roof, const Shades& wall, const Shades& tiles, uint32_t light)
			{
				column(canvas, middle, top, bottom, half, wall);
				for (int y = top + 10; y < bottom; y += 12)
				{
					for (int x = -half; x <= half; ++x)
						canvas.set(middle + x, y, wall.mDark);
					for (int k = 0; k < 6; ++k)
					{
						canvas.set(middle - half / 2 + (((y / 12) & 1) ? 5 : 0), y + k, wall.mDark);
						canvas.set(middle + half / 2 - (((y / 12) & 1) ? 0 : 4), y + k, wall.mDark);
					}
				}
				slab(canvas, middle - half - 3, top - 4, half * 2 + 7, 7, wall);
				for (int y = 0; y < roof; ++y)
				{
					// A bit crooked. All of them are
					const int reach = (half + 6) * y / roof;
					const int lean = (roof - y) * (roof - y) / (roof * 7);
					for (int x = -reach; x <= reach; ++x)
					{
						const float across = (float)x / (float)(reach + 1);
						const bool isEdge = ((y + std::abs(x) / 3) % 9 == 0);
						canvas.set(middle + x + lean, top - 4 - roof + y, isEdge ? tiles.mDeep : (across < -0.45f) ? tiles.mBright : (across < 0.25f) ? tiles.mMiddle : tiles.mDark);
					}
				}
				for (int y = top + 16; y < bottom - 14; y += 34)
				{
					for (int k = -5; k < 11; ++k)
					{
						for (int x = -4; x <= 4; ++x)
						{
							if (k < 0 && x * x + k * k > 22)
								continue;
							const bool isFrame = (std::abs(x) == 4 || k == 10 || (k < 0 && x * x + k * k > 12));
							canvas.set(middle + x, y + k, isFrame ? wall.mDeep : (x == 0 || k == 3) ? wall.mDeep : light);
						}
					}
				}
			}

			// ----- The game's own things -----

			RealArt gRealArt = nullptr;

			// Outside, it's night
			bool getReal(Real what, bool isNight, Picture& outPicture)
			{
				if (nullptr == gRealArt || !gRealArt(what, outPicture) || outPicture.mWidth == 0)
					return false;
				if (isNight)
				{
					for (uint32_t& color : outPicture.mPixels)
					{
						if (color == 0)
							continue;
						const int red = (int)(color & 0xff), green = (int)((color >> 8) & 0xff), blue = (int)((color >> 16) & 0xff);
						color = rgb(std::min(red * 172 / 256 + 6, 255), std::min(green * 180 / 256, 255), std::min(blue * 216 / 256 + 44, 255));
					}
				}
				return true;
			}
			void paste(Canvas& canvas, const Picture& picture, int x, int y, int from = 0, int to = 10000)
			{
				for (int py = std::max(from, 0); py < std::min(to, picture.mHeight); ++py)
				{
					for (int px = 0; px < picture.mWidth; ++px)
					{
						const uint32_t color = picture.mPixels[(size_t)(py * picture.mWidth + px)];
						if (color != 0)
							canvas.set(x + px, y + py - std::max(from, 0), color);
					}
				}
			}

			Picture paintYardDecor(int kind)
			{
				Picture picture;
				Canvas canvas { picture, false };
				if (kind == 6 || kind == 10)		// The hedge that's him, and one of his experiments
					return getPainting((kind == 6) ? Painting::HEDGE : Painting::JAR);
				static const Real REALS[8] = { Real::_NUM, Real::BIG_BUSH, Real::_NUM, Real::HEDGE, Real::_NUM, Real::MASK_PILLAR, Real::BUSH, Real::_NUM };
				if (kind < 8 && REALS[kind] != Real::_NUM && getReal(REALS[kind], true, picture))
					return picture;
				switch (kind)
				{
					case 0:			// A small tower of its own, with his flag on it
						canvas.create(76, 172);
						line(canvas, 45, 18, 45, 40, 1.0f, GOLD);
						for (int y = 0; y < 14; ++y)
							box(canvas, 46, 12 + y, 22 - std::abs(y - 7), 1, (y < 4) ? CLOTH.mBright : (y < 10) ? CLOTH.mMiddle : CLOTH.mDark);
						drawTurret(canvas, 36, 86, 171, 20, 50, STONE, CLOTH, rgb(255, 224, 64));
						for (int k = 0; k < 8; ++k)			// A door, not made for tall people
							box(canvas, 25 + k / 3, 150 - k, 22 - (k / 3) * 2, 21 + k, STONE.mDeep);
						canvas.planks(27, 148, 18, 23, 6, true, WOOD, 7);
						canvas.planks(29, 145, 14, 4, 4, false, WOOD, 7);
						box(canvas, 27, 152, 18, 2, GOLD.mMiddle);
						box(canvas, 27, 165, 18, 2, GOLD.mMiddle);
						disc(canvas, 40, 158, 2, 2, GOLD);
						break;
					case 9:			// Garlic, in a bed of its own
						canvas.create(64, 40);
						slab(canvas, 4, 27, 56, 12, STONE);
						drawGarlic(canvas, 17, 29, 10);
						drawGarlic(canvas, 47, 29, 10);
						drawGarlic(canvas, 32, 29, 12);
						break;
					case 2:			// A tree that has seen things
						canvas.create(120, 140);
						bark(canvas, { 20.0f, 72.0f, 4.0f, 66.0f, 6.0f, 82.0f }, 2.5f, 1.0f);
						bark(canvas, { 92.0f, 60.0f, 108.0f, 54.0f, 110.0f, 70.0f }, 2.5f, 1.0f);
						bark(canvas, { 50.0f, 26.0f, 34.0f, 10.0f, 26.0f, 26.0f }, 2.5f, 1.0f);
						bark(canvas, { 52.0f, 98.0f, 22.0f, 90.0f, 16.0f, 58.0f }, 6.0f, 1.8f);
						bark(canvas, { 56.0f, 90.0f, 88.0f, 78.0f, 98.0f, 44.0f }, 6.0f, 1.8f);
						bark(canvas, { 60.0f, 82.0f, 72.0f, 46.0f, 48.0f, 24.0f }, 7.5f, 2.2f);
						bark(canvas, { 54.0f, 124.0f, 42.0f, 138.0f, 30.0f, 138.0f }, 6.0f, 1.5f);
						bark(canvas, { 58.0f, 124.0f, 72.0f, 138.0f, 86.0f, 138.0f }, 6.0f, 1.5f);
						bark(canvas, { 56.0f, 139.0f, 44.0f, 104.0f, 62.0f, 74.0f }, 14.0f, 8.0f);
						disc(canvas, 47, 94, 4, 5, { BARK.mDeep, BARK.mDeep, LINE, LINE, LINE });		// Two holes and a crack, that's a face
						disc(canvas, 60, 92, 4, 5, { BARK.mDeep, BARK.mDeep, LINE, LINE, LINE });
						bend(canvas, { 43.0f, 106.0f, 54.0f, 116.0f, 63.0f, 103.0f }, 1.6f, 1.6f, { LINE, LINE, LINE, LINE, LINE });
						break;
					case 11:		// A cannon with coins in it, he's not wasting those
						canvas.create(100, 66);
						canvas.planks(8, 50, 62, 12, 6, false, WOOD, 3);
						for (int k = 0; k < 100 * 66; ++k)			// The barrel: bands across it, like on all that's cast. And how it looks inside
						{
							const float fromX = (float)(k % 100) - 24.0f, fromY = (float)(k / 100) - 40.0f;
							const float x = fromX * 0.906f - fromY * 0.423f, y = fromX * 0.423f + fromY * 0.906f;
							const float mouthX = (x - 64.0f) / 5.0f, mouthY = y / 14.0f, mouth = mouthX * mouthX + mouthY * mouthY;
							if (mouth <= 1.0f)
							{
								canvas.set(k % 100, k / 100, (mouth > 0.6f) ? ((y < 0.0f) ? GOLD.mLight : (y < 7.0f) ? GOLD.mBright : GOLD.mMiddle) : (mouthX + mouthY < -0.3f) ? LINE : STEEL.mDeep);
								continue;
							}
							if (x < -9.0f || x > 64.0f || (x < 0.0f && x * x + y * y > 110.0f))
								continue;
							const float half = (x < 0.0f) ? std::sqrt(110.0f - x * x) : (x > 55.0f) ? 14.0f : 10.5f + x * 0.03f;
							if (std::abs(y) > half)
								continue;
							const float share = y / half;
							const bool isBand = (x > 55.0f) || (x >= 8.0f && x < 13.0f) || (x >= 34.0f && x < 39.0f);
							const Shades& shades = isBand ? GOLD : STEEL;
							uint32_t color = (share < -0.72f) ? shades.mMiddle : (share < -0.45f) ? shades.mBright : (share < -0.15f) ? shades.mLight : (share < 0.1f) ? shades.mBright : (share < 0.42f) ? shades.mMiddle : (share < 0.8f) ? shades.mDark : shades.mDeep;
							for (const float edge : { 7.0f, 13.0f, 33.0f, 39.0f, 54.0f })
							{
								if (x >= edge && x < edge + 1.0f)
									color = STEEL.mDeep;
							}
							canvas.set(k % 100, k / 100, color);
						}
						drawCoin(canvas, 82, 13);
						disc(canvas, 16, 44, 4, 4, GOLD);
						canvas.cog(40, 49, 15, 10, 0.1f, GOLD, CLOTH);
						break;
					case 4:			// A lamp
						canvas.create(36, 96);
						column(canvas, 18, 30, 92, 2, STEEL);
						slab(canvas, 9, 88, 19, 7, STEEL);
						column(canvas, 18, 56, 60, 4, GOLD);
						box(canvas, 11, 12, 15, 19, STEEL.mDeep);
						box(canvas, 13, 13, 11, 17, rgb(255, 160, 32));
						drawFlame(canvas, 18, 28, 14);
						for (int y = 0; y < 8; ++y)
							box(canvas, 18 - 1 - y, 4 + y, 3 + y * 2, 1, (y < 5) ? GOLD.mBright : GOLD.mDark);
						disc(canvas, 18, 4, 2, 2, GOLD);
						break;
					case 1:
					case 3:
					case 5:
						return getPainting(Painting::HEDGE);
					case 7:			// Flags between two posts
						canvas.create(128, 88);
						column(canvas, 8, 8, 88, 3, GOLD);
						column(canvas, 119, 8, 88, 3, GOLD);
						disc(canvas, 8, 7, 5, 5, GOLD);
						disc(canvas, 119, 7, 5, 5, GOLD);
						for (int x = 12; x < 116; ++x)
						{
							const int top = 14 + (int)(14.0f * std::sin((float)(x - 12) / 104.0f * 3.14f));
							box(canvas, x, top, 1, 2, GOLD.mDark);
							const int flag = (x - 12) / 21, across = std::abs((x - 12) % 21 - 10);
							const Shades& shades = (flag % 2) ? GOLD : CLOTH;
							if (across < 9)
								box(canvas, x, top + 2, 1, 20 - across * 2, ((x - 12) % 21 < 7) ? shades.mBright : ((x - 12) % 21 < 14) ? shades.mMiddle : shades.mDark);
						}
						break;
					default:		// Whose castle it is, in case somebody wonders
						canvas.create(84, 104);
						column(canvas, 24, 60, 103, 3, WOOD);
						column(canvas, 60, 60, 103, 3, WOOD);
						canvas.planks(6, 14, 72, 50, 10, false, WOOD, 6);
						for (int k = 0; k < 4; ++k)
							disc(canvas, (k & 1) ? 75 : 8, (k & 2) ? 61 : 16, 2, 2, GOLD);
						slab(canvas, 11, 19, 62, 40, { rgb(200, 128, 255), rgb(144, 72, 216), rgb(96, 32, 160), rgb(64, 8, 112), rgb(40, 0, 72) });
						drawMoustache(canvas, 44, 31, 4, GOLD.mDeep);
						drawMoustache(canvas, 42, 29, 4, GOLD.mBright);
						for (int k = 0; k < 3; ++k)
							line(canvas, 34.0f + (float)k * 8.0f, 14, 30.0f + (float)k * 12.0f, (k == 1) ? 3.0f : 6.0f, 2.4f, GOLD);
						break;
				}
				canvas.finish();
				return picture;
			}

			Picture paintTowerDecor(int kind)
			{
				Picture picture;
				Canvas canvas { picture, false };
				if (kind == 5 || kind == 7)
					return getPainting((kind == 5) ? Painting::TANK : Painting::PORTRAIT);
				if ((kind == 6 && getReal(Real::COLUMN, false, picture)) || (kind == 10 && getReal(Real::PALM, false, picture)) || (kind == 11 && getReal(Real::MASK_PILLAR, false, picture)))
					return picture;
				switch (kind)
				{
					case 0:			// A clock that's as tall as a house
						canvas.create(76, 168);
						canvas.planks(14, 40, 48, 118, 8, true, WOOD, 1);
						canvas.planks(8, 154, 60, 13, 6, false, WOOD, 2);
						slab(canvas, 11, 148, 54, 7, GOLD);
						disc(canvas, 38, 36, 32, 32, { WOOD.mBright, WOOD.mMiddle, WOOD.mDark, WOOD.mDark, WOOD.mDeep });
						disc(canvas, 38, 36, 27, 27, GOLD);
						disc(canvas, 38, 36, 23, 23, { GOLD.mDeep, GOLD.mDeep, GOLD.mDark, GOLD.mMiddle, GOLD.mBright });
						disc(canvas, 38, 36, 21, 21, GARLIC);
						for (int k = 0; k < 12; ++k)
							box(canvas, 37 + (int)(17.0f * std::cos((float)k * 0.5236f)), 35 + (int)(17.0f * std::sin((float)k * 0.5236f)), 3, 3, LINE);
						line(canvas, 38, 36, 38, 22, 1.4f, { LINE, LINE, LINE, LINE, LINE });
						line(canvas, 38, 36, 48, 42, 1.4f, { LINE, LINE, LINE, LINE, LINE });
						box(canvas, 20, 74, 36, 70, GOLD.mDark);
						box(canvas, 20, 74, 36, 2, GOLD.mLight);
						box(canvas, 20, 74, 2, 70, GOLD.mBright);
						box(canvas, 23, 77, 30, 64, LINE);
						box(canvas, 23, 77, 30, 3, WOOD.mDeep);
						line(canvas, 38, 80, 44, 126, 1.0f, GOLD);
						disc(canvas, 44, 130, 9, 9, GOLD);
						break;
					case 1:			// Some small change
						canvas.create(64, 32);
						drawCoins(canvas, 32, 31, 24, 20, 5);
						break;
					case 2:			// What drives all of it
						canvas.create(124, 144);
						column(canvas, 42, 60, 143, 6, STEEL);
						slab(canvas, 28, 134, 29, 10, STEEL);
						column(canvas, 90, 104, 143, 5, STEEL);
						slab(canvas, 78, 134, 25, 10, STEEL);
						canvas.cog(91, 92, 29, 12, 0.13f, STEEL, CLOTH);
						canvas.cog(42, 44, 41, 16, 0.0f, GOLD, CLOTH);
						break;
					case 3:			// The good stuff
						canvas.create(84, 66);
						drawCoins(canvas, 42, 38, 28, 16, 8);
						for (int y = 0; y < 18; ++y)		// The lid is open
							box(canvas, 10 + y / 5, 4 + y, 64 - (y / 5) * 2, 1, (y < 3) ? WOOD.mBright : (y == 9 || y > 14) ? WOOD.mDeep : (y == 10) ? WOOD.mBright : (y == 8) ? WOOD.mDark : WOOD.mMiddle);
						box(canvas, 14, 2, 56, 3, GOLD.mBright);
						drawCoins(canvas, 42, 40, 28, 14, 3);
						canvas.planks(8, 38, 68, 27, 9, false, WOOD, 4);
						box(canvas, 8, 36, 68, 4, GOLD.mBright);
						box(canvas, 8, 40, 68, 2, GOLD.mDark);
						for (const int band : { 14, 61 })
						{
							slab(canvas, band, 40, 8, 25, GOLD);
							for (int k = 0; k < 3; ++k)
							{
								box(canvas, band + 3, 44 + k * 7, 2, 2, GOLD.mLight);
								box(canvas, band + 3, 46 + k * 7, 3, 1, GOLD.mDeep);
							}
						}
						slab(canvas, 35, 40, 14, 14, GOLD);
						box(canvas, 41, 45, 3, 5, LINE);
						break;
					case 4:			// Candles
						canvas.create(60, 84);
						column(canvas, 30, 40, 80, 2, GOLD);
						slab(canvas, 19, 76, 23, 7, GOLD);
						bend(canvas, { 12.0f, 34.0f, 14.0f, 54.0f, 30.0f, 50.0f }, 2.0f, 2.0f, GOLD);
						bend(canvas, { 48.0f, 34.0f, 46.0f, 54.0f, 30.0f, 50.0f }, 2.0f, 2.0f, GOLD);
						for (int k = 0; k < 3; ++k)
						{
							const int x = 12 + k * 18, y = (k == 1) ? 26 : 34;
							slab(canvas, x - 5, y, 11, 4, GOLD);
							column(canvas, x, y - 13, y, 3, GARLIC);
							drawFlame(canvas, x, y - 14, 10);
						}
						break;
					case 6:
					case 9:
					case 10:
					case 11:		// Sand's running out. Nobody knows for what
						canvas.create(68, 100);
						for (const int x : { 11, 57 })
						{
							column(canvas, x, 9, 90, 3, WOOD);
							disc(canvas, x, 49, 5, 6, GOLD);
							disc(canvas, x, 14, 4, 4, GOLD);
							disc(canvas, x, 86, 4, 4, GOLD);
						}
						slab(canvas, 6, 1, 56, 9, GOLD);
						slab(canvas, 6, 90, 56, 9, GOLD);
						for (int k = 0; k < 5; ++k)
						{
							box(canvas, 12 + k * 11, 4, 2, 2, GOLD.mDeep);
							box(canvas, 12 + k * 11, 93, 2, 2, GOLD.mDeep);
						}
						for (int y = 9; y < 90; ++y)
						{
							const float share = std::fabs((float)y - 49.5f) / 40.5f;
							const int half = 2 + (int)(17.0f * std::sqrt(share));
							const bool isSand = (y < 49) ? (y > 26) : (y > 90 - 26 || false);
							for (int x = -half; x <= half; ++x)
							{
								const bool isEdge = (std::abs(x) >= half - 1);
								const bool isPile = isSand || (y >= 49 && std::abs(x) <= 1) || (y >= 49 && y > 60 + std::abs(x));
								canvas.set(34 + x, y, isEdge ? STEEL.mBright : isPile ? ((x < 0) ? GOLD.mBright : GOLD.mMiddle) : (x < -half / 2 && x > -half * 3 / 4) ? STEEL.mLight : (x < half / 3) ? rgb(153, 187, 238) : rgb(102, 102, 187));
							}
						}
						break;
					default:		// The most valuable thing in here, on a pillow
						canvas.create(68, 92);
						column(canvas, 34, 54, 91, 15, STONE);
						slab(canvas, 13, 48, 43, 8, STONE);
						slab(canvas, 13, 84, 43, 8, STONE);
						disc(canvas, 34, 45, 20, 7, CLOTH);
						disc(canvas, 26, 28, 9, 11, GOLD);
						disc(canvas, 42, 28, 9, 11, GOLD);
						disc(canvas, 34, 28, 9, 12, GOLD);
						line(canvas, 34, 18, 36, 7, 2.6f, GOLD);
						break;
				}
				canvas.finish();
				return picture;
			}

			// ----- What's far away -----

			const int WIDTH = 512;
			float wave(int x, float times, float phase)  { return std::sin((float)x / (float)WIDTH * 6.2831853f * times + phase); }

			void drawCloud(Canvas& canvas, int x, int y, int size, uint32_t light, uint32_t middle, uint32_t shade)
			{
				static const float PUFFS[6][3] = { { 0.0f, 0.0f, 1.0f }, { -1.3f, 0.35f, 0.7f }, { 1.3f, 0.3f, 0.75f }, { -2.4f, 0.65f, 0.42f }, { 2.4f, 0.65f, 0.45f }, { 0.6f, 0.45f, 0.8f } };
				for (int pass = 0; pass < 3; ++pass)
				{
					for (const auto& puff : PUFFS)
					{
						const float radius = puff[2] * (float)size - (float)pass * 2.0f;
						const int cx = x + (int)(puff[0] * (float)size) - pass, cy = y + (int)(puff[1] * (float)size) - pass * 2;
						for (int py = -(int)radius; py <= (int)radius; ++py)
						{
							for (int px = -(int)radius; px <= (int)radius; ++px)
							{
								if ((float)(px * px + py * py) <= radius * radius && cy + py < y + size)
									canvas.set(cx + px, cy + py, (pass == 0) ? shade : (pass == 1) ? middle : light);
							}
						}
					}
				}
			}

			Layer paintYardLayer(int index)
			{
				Layer layer;
				Canvas canvas { layer.mPicture, true };
				switch (index)
				{
					case 0:
					{
						// Night, in stripes, and a moon that's far too big
						static const uint32_t COLORS[11] = { rgb(24, 8, 64), rgb(32, 8, 80), rgb(48, 16, 96), rgb(64, 24, 120), rgb(88, 32, 136), rgb(112, 40, 152), rgb(144, 48, 152), rgb(176, 64, 144), rgb(208, 88, 136), rgb(232, 120, 128), rgb(248, 160, 128) };
						canvas.create(WIDTH, 176);
						for (int y = 0; y < 176; ++y)
							box(canvas, 0, y, WIDTH, 1, COLORS[y / 16]);
						Dice dice(77);
						for (int k = 0; k < 70; ++k)
						{
							const int x = dice.get(WIDTH), y = dice.get(100);
							canvas.set(x, y, (k % 3 == 0) ? rgb(255, 255, 255) : rgb(184, 152, 232));
							if (k % 9 == 0)
							{
								for (int side = -2; side <= 2; ++side)
								{
									canvas.set(x + side, y, rgb(255, 240, 200));
									canvas.set(x, y + side, rgb(255, 240, 200));
								}
							}
						}
						for (int y = -44; y <= 44; ++y)
						{
							for (int x = -44; x <= 44; ++x)
							{
								const int distance = x * x + y * y;
								if (distance > 44 * 44)
									continue;
								const bool isShadow = ((x + 12) * (x + 12) + (y + 12) * (y + 12) > 44 * 44);
								uint32_t color = isShadow ? rgb(240, 176, 64) : rgb(255, 232, 128);
								static const int CRATERS[5][3] = { { -18, -14, 8 }, { 10, -20, 5 }, { 14, 10, 10 }, { -14, 18, 6 }, { -30, 6, 4 } };
								for (const auto& crater : CRATERS)
								{
									const int dx = x - crater[0], dy = y - crater[1], size = crater[2] * crater[2];
									if (dx * dx + dy * dy <= size)
										color = (dx + dy < -crater[2] / 2) ? rgb(208, 136, 48) : rgb(240, 192, 88);
								}
								canvas.set(96 + x, 84 + y, color);
							}
						}
						// The clouds up there hang down like a curtain. It's a stage, and it's his
						for (int row = 2; row >= 0; --row)
						{
							static const uint32_t FOLDS[3][2] = { { rgb(136, 72, 168), rgb(184, 112, 208) }, { rgb(96, 40, 136), rgb(136, 72, 168) }, { rgb(64, 24, 104), rgb(96, 40, 136) } };
							for (int x = 0; x < WIDTH; ++x)
							{
								const int across = (x + row * 21) % 64 - 32;
								const int bottom = 7 + row * 9 + (int)std::sqrt((float)std::max(32 * 32 - across * across, 0)) / 3;
								for (int y = (row == 0) ? 0 : 6; y < bottom; ++y)
									canvas.set(x, y, FOLDS[row][(bottom - y <= 2) ? 1 : 0]);
							}
						}
						layer.mSpeed = 4;
						break;
					}
					case 1:
					{
						// Clouds that the moon shines on, and mountains
						canvas.create(WIDTH, 150);
						static const int CLOUDS[6][3] = { { 60, 40, 15 }, { 190, 62, 19 }, { 296, 34, 13 }, { 400, 58, 20 }, { 480, 30, 12 }, { 120, 76, 12 } };
						for (const auto& cloud : CLOUDS)
							drawCloud(canvas, cloud[0], cloud[1] + 12, cloud[2], rgb(216, 136, 200), rgb(160, 88, 184), rgb(104, 48, 152));
						for (int x = 0; x < WIDTH; ++x)
						{
							const int peak = std::abs((x + 40) % 128 - 64), other = std::abs((x + 100) % 86 - 43);
							const int top = 70 + std::min(peak * 3 / 4, 18 + other / 2) + (int)(wave(x, 19.0f, 0.0f) * 1.6f);
							const bool isLit = ((x + 40) % 128 < 64);
							for (int y = top; y < 150; ++y)
								canvas.set(x, y, (y - top < 2) ? rgb(168, 104, 208) : isLit ? ((y - top < 14 + (x * 7) % 5) ? rgb(120, 64, 168) : rgb(88, 40, 136)) : rgb(72, 32, 120));
						}
						layer.mY = 48;
						layer.mSpeed = 16;
						break;
					}
					case 2:
					{
						// The castle: a front as wide as a mountain, a tower on each corner, and nobody has ever measured whether it's straight
						canvas.create(WIDTH, 214);
						const Shades wall = { rgb(168, 120, 232), rgb(128, 80, 200), rgb(96, 56, 168), rgb(72, 40, 136), rgb(32, 8, 72) };
						const Shades roof = { rgb(248, 136, 144), rgb(208, 72, 120), rgb(160, 40, 104), rgb(112, 24, 88), rgb(72, 8, 64) };
						const Shades trim = { rgb(255, 248, 176), rgb(248, 200, 64), rgb(216, 136, 32), rgb(152, 72, 40), rgb(88, 32, 48) };
						const uint32_t light = rgb(255, 208, 64);
						const auto bricks = [&](int from, int to, int top, int bottom, const Shades& shades, bool isRound)
						{
							for (int x = from; x < to; ++x)
							{
								const float across = isRound ? ((float)(x - from) / (float)(to - from)) : 0.5f;
								for (int y = top; y < bottom; ++y)
								{
									const int row = y / 7;
									const bool isLine = (y % 7 == 6) || ((x + (row & 1) * 7) % 14 == 13);
									// Only here and there, like the painters of old cartridges did it
									const bool isSeen = ((x / 14 * 7 + row * 5) % 11 < 5);
									canvas.set(x, y, (isLine && isSeen) ? ((across > 0.7f) ? shades.mDeep : shades.mDark) : (across < 0.18f) ? shades.mLight : (across < 0.36f) ? shades.mBright : (across > 0.78f) ? shades.mDark : shades.mMiddle);
								}
							}
						};
						const auto teeth = [&](int from, int to, int top, int width, int height, const Shades& shades)
						{
							for (int x = from; x < to; ++x)
							{
								const bool isTooth = ((x - from) % (width * 2) < width);
								for (int y = top - (isTooth ? height : 0); y < top + 5; ++y)
									canvas.set(x, y, (y - (top - (isTooth ? height : 0)) < 2) ? shades.mLight : (y == top + 4) ? shades.mDeep : ((x - from) % (width * 2) == width - 1 && y < top) ? shades.mDark : shades.mBright);
							}
						};
						const auto window = [&](int middle, int top, int half, int height)
						{
							for (int y = -half; y < height; ++y)
							{
								for (int x = -half; x <= half; ++x)
								{
									if (y < 0 && x * x + y * y > half * half)
										continue;
									const bool isFrame = (std::abs(x) == half || y == height - 1 || (y < 0 && x * x + y * y > (half - 1) * (half - 1)));
									canvas.set(middle + x, top + y, isFrame ? wall.mDeep : (x == 0 || y == height / 3) ? trim.mDark : light);
								}
							}
						};
						// Behind it, more of it
						for (const int x : { 34, 92, 420, 478 })
							drawTurret(canvas, x, 112 - ((x == 92 || x == 420) ? 14 : 0), 176, 11, 30, { wall.mBright, wall.mMiddle, wall.mDark, rgb(56, 32, 112), wall.mDeep }, { roof.mBright, roof.mMiddle, roof.mDark, roof.mDeep, roof.mDeep }, light);
						bricks(0, WIDTH, 142, 176, { wall.mBright, wall.mMiddle, wall.mDark, rgb(56, 32, 112), wall.mDeep }, false);
						teeth(0, WIDTH, 141, 7, 6, { wall.mBright, wall.mMiddle, wall.mDark, rgb(56, 32, 112), wall.mDeep });
						// The keep, with his flag on it
						box(canvas, 254, 8, 3, 34, trim.mMiddle);
						for (int x = 0; x < 34; ++x)
						{
							const int down = (int)(std::sin((float)x * 0.28f) * 3.0f);
							for (int y = 0; y < 20; ++y)
							{
								if (x < 27 || std::abs(y - 10) > (x - 27))
									canvas.set(257 + x, 10 + y + down, (std::sin((float)x * 0.28f + 0.9f) > 0.3f) ? roof.mBright : (std::sin((float)x * 0.28f + 0.9f) > -0.5f) ? roof.mMiddle : roof.mDark);
							}
						}
						drawMoustache(canvas, 270, 18, 1, trim.mLight);
						bricks(206, 306, 44, 176, wall, false);
						teeth(202, 310, 43, 9, 8, wall);
						bricks(168, 344, 78, 176, wall, false);
						teeth(168, 344, 77, 8, 7, wall);
						// A tower on each corner, and they lean a bit
						for (int side = 0; side < 2; ++side)
						{
							const int middle = side ? 366 : 146;
							bricks(middle - 23, middle + 23, 62, 176, wall, true);
							teeth(middle - 27, middle + 27, 62, 6, 6, wall);
							for (int y = 0; y < 52; ++y)
							{
								const int reach = 24 * y / 52, lean = (52 - y) * (52 - y) / 330 * (side ? 1 : -1);
								for (int x = -reach; x <= reach; ++x)
								{
									const float across = (float)x / (float)(reach + 1);
									canvas.set(middle + x + lean, 6 + y, ((y + std::abs(x) / 3) % 8 == 7) ? roof.mDeep : (across < -0.5f) ? roof.mLight : (across < -0.1f) ? roof.mBright : (across < 0.45f) ? roof.mMiddle : roof.mDark);
								}
							}
							disc(canvas, middle + (side ? 8 : -8), 6, 3, 3, trim);
							window(middle, 86, 5, 12);
							window(middle, 122, 5, 12);
						}
						for (const int x : { 188, 324 })
						{
							window(x, 100, 6, 14);
							window(x, 136, 6, 14);
						}
						window(224, 66, 5, 11);
						window(288, 66, 5, 11);
						// The emblem, round and golden, and below it the gate. Somebody shaped it like a mouth
						disc(canvas, 256, 92, 21, 21, trim);
						disc(canvas, 256, 92, 17, 17, { roof.mMiddle, roof.mMiddle, roof.mMiddle, roof.mDark, roof.mDark });
						drawMoustache(canvas, 257, 87, 2, trim.mBright);
						for (int y = -24; y < 40; ++y)
						{
							for (int x = -28; x <= 28; ++x)
							{
								const float distance = (y < 0) ? std::sqrt((float)(x * x + y * y * 28 * 28 / (24 * 24))) : (float)std::abs(x);
								if (distance <= 28.0f)
									canvas.set(256 + x, 150 + y, (distance > 27.0f) ? trim.mDeep : (distance > 22.0f) ? (((int)(std::atan2((float)y, (float)x) * 5.0f + 40.0f) & 1) ? trim.mBright : trim.mMiddle) : (distance > 21.0f) ? trim.mDeep : rgb(24, 0, 48));
							}
						}
						for (int k = -2; k <= 2; ++k)			// Teeth, and it has never been to a dentist
						{
							const int length = 9 - std::abs(k) * 2 + (k & 1);
							for (int y = 0; y < length; ++y)
								box(canvas, 256 + k * 8 - (3 - y * 3 / length), 131 + std::abs(k) * std::abs(k) + y, (3 - y * 3 / length) * 2 + 1, 1, (k == 1) ? trim.mBright : rgb(240, 232, 255));
						}
						for (const int x : { 246, 266 })		// Eyes in the dark
							disc(canvas, x, 153, 3, 2, { light, light, light, rgb(255, 128, 32), rgb(255, 128, 32) });
						for (int side = 0; side < 2; ++side)	// Banners on both sides
						{
							const int x = side ? 290 : 210;
							for (int y = 0; y < 34; ++y)
								box(canvas, x, 124 + y, 14, (y < 28) ? 1 : 0, (y < 2) ? trim.mBright : roof.mMiddle);
							for (int k = 0; k < 7; ++k)
								box(canvas, x + k, 152, 1, 6 - k, roof.mMiddle), box(canvas, x + 13 - k, 152, 1, 6 - k, roof.mMiddle);
							drawMoustache(canvas, x + 7, 134, 1, trim.mBright);
						}
						// It stands on clouds. Don't ask
						box(canvas, 0, 176, WIDTH, 38, rgb(128, 64, 160));
						for (int k = 0; k < 12; ++k)
							drawCloud(canvas, k * 43 + 9, 193 + (k * 5) % 9, 12 + (k * 3) % 5, rgb(144, 80, 176), rgb(136, 72, 168), rgb(104, 48, 144));
						for (int k = 0; k < 17; ++k)
							drawCloud(canvas, k * 31 + (k * 7) % 11, 172 + (k * 5) % 7, 9 + (k * 3) % 6, rgb(240, 168, 208), rgb(192, 112, 192), rgb(128, 64, 160));
						layer.mY = 42;
						layer.mSpeed = 40;
						break;
					}
					default:
					{
						// An iron fence, and thorns that nobody has cut for a while
						canvas.create(WIDTH, 96);
						const uint32_t iron = rgb(40, 16, 72), shine = rgb(96, 64, 152);
						box(canvas, 0, 30, WIDTH, 3, iron);
						box(canvas, 0, 30, WIDTH, 1, shine);
						box(canvas, 0, 62, WIDTH, 3, iron);
						for (int x = 4; x < WIDTH; x += 32)
						{
							const bool isPost = ((x - 4) % 128 == 0);
							box(canvas, x, 18, isPost ? 6 : 3, 78, iron);
							box(canvas, x, 18, 1, 78, shine);
							for (int k = 0; k < 8; ++k)
								box(canvas, x + 1 - k / 2 + (isPost ? 1 : 0), 10 + k, 1 + (k / 2) * 2, 1, iron);
							if (isPost)
								disc(canvas, x + 3, 10, 5, 5, { rgb(255, 224, 96), rgb(216, 144, 32), rgb(160, 80, 32), rgb(96, 40, 40), iron });
						}
						const Shades thorn = { rgb(88, 176, 144), rgb(40, 128, 128), rgb(24, 88, 112), rgb(16, 56, 88), rgb(16, 24, 64) };
						Picture hedge;
						if (getReal(Real::LONG_HEDGE, true, hedge))
						{
							box(canvas, 0, 84, WIDTH, 12, rgb(8, 40, 64));
							for (int x = 100; x < WIDTH + 100; x += 256)
								paste(canvas, hedge, x, 22);
							for (int x = -20; x < WIDTH - 20; x += 256)
								paste(canvas, hedge, x, 30);
							layer.mY = 160;
							layer.mSpeed = 78;
							break;
						}
						Dice dice(31);
						for (int k = 0; k < 26; ++k)
							disc(canvas, k * 20 + dice.get(8), 92 - dice.get(10), (float)dice.between(12, 19), (float)dice.between(11, 22), thorn);
						for (int k = 0; k < 22; ++k)
						{
							const int x = dice.get(WIDTH), y = 72 + dice.get(14);
							disc(canvas, x, y, 3, 3, { rgb(255, 176, 200), rgb(232, 88, 144), rgb(176, 40, 112), rgb(112, 16, 88), rgb(72, 0, 64) });
						}
						box(canvas, 0, 93, WIDTH, 3, thorn.mDeep);
						layer.mY = 160;
						layer.mSpeed = 78;
						break;
					}
				}
				return layer;
			}

			Layer paintTowerLayer(int index)
			{
				Layer layer;
				Canvas canvas { layer.mPicture, true };
				switch (index)
				{
					case 0:
					{
						// The great hall: wallpaper that cost a fortune, windows as high as a house, and the back of the tower's clock
						canvas.create(WIDTH, 256);
						for (int y = 0; y < 256; ++y)
						{
							const uint32_t dark = (y < 90) ? rgb(48, 16, 72) : rgb(64, 24, 88), middle = (y < 90) ? rgb(64, 24, 88) : rgb(80, 32, 104), bright = (y < 90) ? rgb(88, 40, 112) : rgb(104, 48, 128);
							for (int x = 0; x < WIDTH; ++x)
							{
								const int across = x % 32, down = y % 32;
								const int side = std::abs(across - 15), height = std::abs(down - 15);
								uint32_t color = (across == 31 || down == 31) ? rgb(32, 8, 56) : (across == 0 || down == 0) ? bright : middle;
								// A garlic on each of them, he picked it himself
								if ((side + height == 11) || (side + height < 9 && height < 7 && side * 3 + ((down < 15) ? (15 - down) * 3 : 0) < 18))
									color = dark;
								if (side == 0 && down > 6 && down < 20)
									color = bright;
								canvas.set(x, y, color);
							}
						}
						for (const int middle : { 40, 330, 440 })
						{
							// An arch with the night in it, crossed by thin bars, and curtains
							for (int y = -34; y < 104; ++y)
							{
								for (int x = -34; x <= 34; ++x)
								{
									const float distance = (y < 0) ? std::sqrt((float)(x * x + y * y)) : (float)std::abs(x);
									if (distance > 34.0f)
										continue;
									const bool isBar = (std::abs(x) <= 1 || y == 0 || y == 1 || (y > 1 && y % 34 <= 1) || std::abs(std::abs(x) - 15) == 0);
									const uint32_t sky = (y < -10) ? rgb(56, 48, 128) : (y < 20) ? rgb(80, 64, 160) : (y < 50) ? rgb(112, 80, 184) : (y < 80) ? rgb(152, 96, 192) : rgb(192, 120, 192);
									const int curtain = 34 - (int)(11.0f + 9.0f * std::fabs(((float)y - 62.0f) / 60.0f));
									const bool isCurtain = (y > -26 && std::abs(x) > curtain - ((y > 60) ? 3 : 0));
									uint32_t color = isBar ? rgb(48, 32, 88) : ((x + y * 2) % 90 > 70) ? rgb(208, 192, 240) : sky;
									if (isCurtain)
										color = (y == 62 || y == 63) ? rgb(240, 184, 64) : ((std::abs(x) * 2 + y / 9) % 7 < 2) ? rgb(120, 16, 64) : ((std::abs(x) * 2 + y / 9) % 7 < 5) ? rgb(168, 32, 72) : rgb(208, 64, 88);
									canvas.set(middle + x, 76 + y, (distance > 32.0f || y >= 102) ? rgb(40, 8, 48) : (distance > 29.0f) ? ((x < 0) ? rgb(240, 192, 96) : rgb(168, 104, 56)) : (distance > 28.0f) ? rgb(40, 8, 48) : color);
								}
							}
							slab(canvas, middle - 38, 180, 77, 8, { rgb(255, 224, 144), rgb(224, 168, 88), rgb(176, 112, 64), rgb(112, 56, 56), rgb(64, 24, 48) });
						}
						// Paneling along the floor
						for (int x = 0; x < WIDTH; x += 32)
						{
							slab(canvas, x, 206, 32, 50, { rgb(152, 88, 112), rgb(120, 56, 96), rgb(88, 40, 80), rgb(56, 16, 64), rgb(32, 8, 48) });
							box(canvas, x + 6, 212, 20, 2, rgb(56, 16, 64));
							box(canvas, x + 6, 212, 2, 40, rgb(56, 16, 64));
							box(canvas, x + 24, 212, 2, 40, rgb(120, 56, 96));
						}
						box(canvas, 0, 203, WIDTH, 3, rgb(216, 152, 72));
						for (int face = 0; face < 1; ++face)
						{
							const int middle = 184, center = 100;
							for (int y = -78; y <= 78; ++y)
							{
								for (int x = -78; x <= 78; ++x)
								{
									const float distance = std::sqrt((float)(x * x + y * y));
									if (distance > 78.0f)
										continue;
									const float angle = std::atan2((float)y, (float)x);
									const bool isMark = (distance > 54.0f && distance < 67.0f && std::cos(angle * 12.0f) > 0.90f);
									const bool isBar = (distance < 54.0f && std::cos(angle * 4.0f) > 0.988f && distance > 14.0f);
									const float light = (float)(-x - y) / std::max(distance, 1.0f);
									canvas.set(middle + x, center + y, (distance > 70.0f) ? ((distance > 76.0f || distance < 72.0f) ? rgb(88, 48, 40) : (light > 0.3f) ? rgb(232, 176, 80) : rgb(168, 104, 56)) : (isMark || isBar) ? rgb(72, 40, 88)
														: (distance < 14.0f) ? rgb(168, 104, 56) : (distance > 50.0f) ? rgb(176, 160, 208) : (x + y < -20) ? rgb(224, 208, 224) : rgb(200, 184, 216));
								}
							}
							line(canvas, (float)middle, (float)center, (float)middle - 28, (float)center - 40, 3, { rgb(72, 32, 72), rgb(72, 32, 72), rgb(56, 24, 64), rgb(56, 24, 64), rgb(56, 24, 64) });
							line(canvas, (float)middle, (float)center, (float)middle + 24, (float)center - 18, 4, { rgb(72, 32, 72), rgb(72, 32, 72), rgb(56, 24, 64), rgb(56, 24, 64), rgb(56, 24, 64) });
						}
						layer.mSpeed = 10;
						break;
					}
					case 1:
					{
						// The clock's wheels have grown out of its tower long ago
						canvas.create(WIDTH, 220);
						const Shades far = { rgb(184, 128, 120), rgb(144, 88, 104), rgb(112, 64, 96), rgb(80, 40, 80), rgb(48, 16, 56) };
						drawGear(canvas, 262, 20, 40, 16, 0.0f, far);
						drawGear(canvas, 314, 62, 24, 10, 0.1f, far);
						drawGear(canvas, 500, 24, 46, 18, 0.05f, far);
						drawGear(canvas, 120, 190, 34, 14, 0.2f, far);
						drawGear(canvas, 254, 196, 38, 14, 0.0f, far);
						canvas.outline(rgb(24, 16, 56));
						layer.mY = 20;
						layer.mSpeed = 22;
						break;
					}
					case 2:
					{
						// Columns, garlands, lamps, and between them something heavy on a chain. It's a hand, and it's his
						canvas.create(WIDTH, 256);
						const Shades marble = { rgb(224, 200, 255), rgb(176, 144, 232), rgb(136, 96, 200), rgb(96, 56, 152), rgb(48, 16, 88) };
						const Shades brass = { rgb(255, 232, 144), rgb(240, 184, 72), rgb(200, 120, 48), rgb(136, 64, 48), rgb(80, 24, 48) };
						const Shades cloth = { rgb(248, 120, 120), rgb(216, 56, 88), rgb(168, 24, 72), rgb(112, 8, 64), rgb(64, 0, 48) };
						for (int k = 0; k < 3; ++k)
						{
							const int x = 42 + k * 171;
							Picture real;
							if (getReal(Real::COLUMN, false, real))
							{
								// They came from Marble Garden. He says they were just standing around
								const int half = real.mWidth / 2;
								const int foot = std::min(74, real.mHeight / 2);
								paste(canvas, real, x - half, 18, 0, real.mHeight - foot);
								// The shaft goes on as far as it has to
								const int plain = (real.mHeight - foot) / 2;
								for (int y = 18 + real.mHeight - foot - 8; y < 256 - foot; y += 8)
									paste(canvas, real, x - half, y, plain, plain + 8);
								paste(canvas, real, x - half, 256 - foot, real.mHeight - foot);
								continue;
							}
							column(canvas, x, 26, 240, 12, marble);
							for (int groove = -8; groove <= 8; groove += 5)
								box(canvas, x + groove, 40, 1, 190, (groove < 0) ? marble.mMiddle : marble.mDeep);
							slab(canvas, x - 16, 26, 33, 7, brass);
							slab(canvas, x - 19, 18, 39, 8, marble);
							slab(canvas, x - 16, 226, 33, 7, brass);
							slab(canvas, x - 20, 233, 41, 23, marble);
						}
						// The frame around all of it: blocks with a face on each
						for (int x = 0; x < WIDTH; x += 16)
						{
							slab(canvas, x, 0, 16, 16, marble);
							drawMoustache(canvas, x + 8, 7, 1, marble.mDeep);
							box(canvas, x + 4, 4, 2, 2, marble.mDeep);
							box(canvas, x + 10, 4, 2, 2, marble.mDeep);
						}
						box(canvas, 0, 16, WIDTH, 2, marble.mDeep);
						for (int x = 0; x < WIDTH; ++x)
						{
							const int across = (x + 128) % 171;			// From one column to the next one
							if (across < 18 || across > 153)
								continue;
							const float t = (float)(across - 18) / 135.0f * 2.0f;
							const float part = t - std::floor(t);
							const int bottom = 21 + (int)(18.0f * std::sin(part * 3.1416f));
							const int fold = (int)(part * 30.0f) % 6;
							for (int y = 18; y < bottom; ++y)
								canvas.set(x, y, (bottom - y <= 2) ? brass.mBright : (fold < 2) ? cloth.mBright : (fold < 4) ? cloth.mMiddle : cloth.mDark);
						}
						for (int k = 0; k < 3; ++k)
						{
							const int x = 127 + k * 171;
							if (k == 1)
							{
								// The hand
								for (int y = 18; y < 96; y += 9)
								{
									box(canvas, x - 3, y, 7, 6, brass.mDark);
									box(canvas, x - 1, y + 1, 3, 4, cloth.mDeep);
									box(canvas, x - 3, y, 2, 5, brass.mBright);
									box(canvas, x, y + 6, 2, 3, brass.mMiddle);
								}
								const Shades glove = { rgb(255, 255, 255), rgb(240, 232, 248), rgb(200, 184, 224), rgb(144, 120, 184), rgb(72, 40, 104) };
								slab(canvas, x - 12, 96, 25, 10, brass);
								disc(canvas, x, 120, 24, 18, glove);
								for (int finger = 0; finger < 3; ++finger)
									disc(canvas, x - 17 + finger * 17, 138, 8, 12, glove);
								disc(canvas, x - 26, 124, 7, 9, glove);
								for (int finger = 0; finger < 2; ++finger)
									line(canvas, (float)x - 8.0f + (float)finger * 17.0f, 130, (float)x - 8.0f + (float)finger * 17.0f, 142, 0.8f, { glove.mDark, glove.mDark, glove.mDark, glove.mDeep, glove.mDeep });
								drawMoustache(canvas, x + 1, 113, 2, cloth.mMiddle);
								continue;
							}
							// A lamp
							box(canvas, x, 18, 2, 34, brass.mMiddle);
							for (int arm = -2; arm <= 2; ++arm)
							{
								if (arm != 0)
									bend(canvas, { (float)x, 54.0f, (float)x + (float)arm * 9.0f, 70.0f, (float)x + (float)arm * 13.0f, 60.0f }, 1.6f, 1.6f, brass);
								const int top = (arm == 0) ? 66 : 58;
								disc(canvas, x + arm * 13, top, 4, 3, brass);
								box(canvas, x + arm * 13 - 1, top - 9, 3, 7, rgb(255, 248, 232));
								drawFlame(canvas, x + arm * 13, top - 9, 9);
							}
							disc(canvas, x, 54, 5, 6, brass);
							disc(canvas, x, 76, 4, 6, { rgb(255, 255, 255), rgb(208, 224, 255), rgb(144, 160, 240), rgb(96, 88, 200), rgb(56, 32, 128) });
						}
						layer.mSpeed = 48;
						break;
					}
					default:
					{
						// Gold, up to the ankles
						canvas.create(WIDTH, 84);
						const Shades dim = { rgb(248, 208, 112), rgb(208, 144, 56), rgb(160, 96, 48), rgb(104, 56, 56), rgb(56, 24, 48) };
						Dice dice(12);
						for (int row = 0; row < 11; ++row)
						{
							for (int x = 0; x < WIDTH; x += 8)
							{
								const int top = 34 - (int)(wave(x, 2.0f, 0.6f) * 15.0f + wave(x, 5.0f, 2.0f) * 8.0f);
								const int y = top + row * 5 + dice.get(3);
								if (y > 84)
									continue;
								const int middle = x + dice.get(5);
								for (int py = -3; py <= 3; ++py)
								{
									for (int px = -5; px <= 5; ++px)
									{
										const int distance = px * px * 9 + py * py * 25;
										if (distance <= 225)
											canvas.set(middle + px, y + py, (distance > 150) ? ((px + py < -2) ? dim.mLight : dim.mDeep) : (px + py < -1) ? dim.mBright : (row > 5) ? dim.mDark : dim.mMiddle);
									}
								}
							}
						}
						for (int x = 0; x < WIDTH; ++x)
						{
							for (int y = 78; y < 84; ++y)
							{
								if (canvas.get(x, y) == 0)
									canvas.set(x, y, dim.mDeep);
							}
						}
						layer.mY = 172;
						layer.mSpeed = 80;
						break;
					}
				}
				return layer;
			}
		}

		void setRealArt(RealArt function)  { gRealArt = function; }

		Picture paintDecor(int kind, bool isTower)  { return isTower ? paintTowerDecor(kind) : paintYardDecor(kind); }
		Layer paintLayer(int index, bool isTower)  { return isTower ? paintTowerLayer(index) : paintYardLayer(index); }
	}
}

#endif
