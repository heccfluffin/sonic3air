/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, the sky above the ring. All of it comes out of the player's own ROM
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSBoxingRing.h"
#include "sonic3air/menu/N3DSBoxingArt.h"
#include "sonic3air/menu/N3DSBoxingPaint.h"

#include <cstring>


namespace n3ds
{
	namespace boxing
	{
		namespace
		{
			const int SKY_HEIGHT = 560;
			const int STAR_ROWS = 96;				// How much of Carnival Night's background is only sky: below that there are mountains, and then a city
			const int SKY_ROWS = 128;
			const int EGG_SIZE = 112;
			const int EGG_SCALE = 2;
			const int EGG_LIGHT = 14;

			// Kosinski, the game's compression for big things
			struct Unpacker
			{
				Ring::ReadRom mRead = nullptr;
				uint32_t mAddress = 0;
				uint8_t mBuffer[256];
				uint32_t mStart = 1, mEnd = 0;
				int mBits = 0, mNumBits = 0;
				bool mFailed = false;

				int nextByte()
				{
					if (mAddress < mStart || mAddress >= mEnd)
					{
						mStart = mAddress;
						mEnd = mAddress + sizeof(mBuffer);
						if (nullptr == mRead || !mRead(mStart, mBuffer, sizeof(mBuffer)))
						{
							mFailed = true;
							return 0;
						}
					}
					return mBuffer[mAddress++ - mStart];
				}
				void fillBits()
				{
					mBits = nextByte();
					mBits |= nextByte() << 8;
					mNumBits = 16;
				}
				int nextBit()
				{
					const int bit = mBits & 1;
					mBits >>= 1;
					if (--mNumBits == 0)
						fillBits();
					return bit;
				}

				void unpack(std::vector<uint8_t>& output, size_t limit)
				{
					fillBits();
					while (!mFailed && output.size() < limit)
					{
						if (nextBit())
						{
							output.push_back((uint8_t)nextByte());
							continue;
						}
						int offset, count;
						if (nextBit())
						{
							const int low = nextByte(), high = nextByte();
							offset = ((high & 0xf8) << 5 | low) - 0x2000;
							count = high & 7;
							if (count != 0)
							{
								count += 2;
							}
							else
							{
								count = nextByte();
								if (count == 0)
									break;
								if (count == 1)
									continue;
								++count;
							}
						}
						else
						{
							count = nextBit() * 2;
							count += nextBit() + 2;
							offset = nextByte() - 0x100;
						}
						if ((size_t)-offset > output.size())
						{
							mFailed = true;
							break;
						}
						for (int k = 0; k < count; ++k)
							output.push_back(output[output.size() + offset]);
					}
				}
			};

			// Art comes in parts of 0x1000 bytes, with the whole size in front
			std::vector<uint8_t> unpackRom(Ring::ReadRom readRom, uint32_t address, bool hasParts, size_t limit)
			{
				std::vector<uint8_t> output;
				Unpacker unpacker;
				unpacker.mRead = readRom;
				unpacker.mAddress = address;
				if (hasParts)
				{
					const int high = unpacker.nextByte();
					limit = std::min((size_t)(high << 8 | unpacker.nextByte()), limit);
				}
				output.reserve(limit + 0x100);
				while (!unpacker.mFailed && output.size() < limit)
				{
					unpacker.unpack(output, limit);
					if (!hasParts)
						break;
					while (((unpacker.mAddress - address - 2) & 15) != 0)
						++unpacker.mAddress;
				}
				return output;
			}
		}

		void Ring::makeSky()
		{
			const auto read16 = [&](uint32_t address)
			{
				uint8_t data[2] = { 0, 0 };
				if (nullptr != mReadRom)
					mReadRom(address, data, 2);
				return (int)data[0] << 8 | data[1];
			};
			const auto readColors = [&](uint32_t* colors, uint32_t address)
			{
				for (int k = 0; k < 16; ++k)
				{
					const int value = read16(address + k * 2);
					colors[k] = toPixel((uint32_t)((value & 14) * 18) << 16 | (uint32_t)(((value >> 4) & 14) * 18) << 8 | (uint32_t)(((value >> 8) & 14) * 18));
				}
			};

			// Four pieces of the sky next to each other, of eight by eight blocks of two by two tiles
			{
				const std::vector<uint8_t> tiles = unpackRom(mReadRom, 0x3cdc74, true, 0x8000);
				const std::vector<uint8_t> blocks = unpackRom(mReadRom, 0x3ccc34, false, 0x1800);
				const std::vector<uint8_t> chunks = unpackRom(mReadRom, 0x3d0e96, false, 0x8000);
				uint32_t colors[16];
				readColors(colors, 0x0a8ffc);
				colors[0] = 0xff000000;
				mStars.clear();
				for (int y = 0; y < SKY_ROWS; ++y)
				{
					mSkyBands[y] = 0xff000000;
					for (int x = 0; x < 256; ++x)
					{
						const size_t place = (size_t)(0xf0 + (x >> 7)) * 128 + (size_t)((y >> 4) * 16 + ((x >> 4) & 7) * 2);
						if (place + 2 > chunks.size())
							break;
						const int block = chunks[place] << 8 | chunks[place + 1];
						const int bx = (block & 0x400) ? (15 - (x & 15)) : (x & 15), by = (block & 0x800) ? (15 - (y & 15)) : (y & 15);
						const size_t part = (size_t)(block & 0x3ff) * 8 + (size_t)((by >> 3) * 4 + (bx >> 3) * 2);
						if (part + 2 > blocks.size())
							break;
						const int tile = blocks[part] << 8 | blocks[part + 1];
						const int tx = (tile & 0x800) ? (7 - (bx & 7)) : (bx & 7), ty = (tile & 0x1000) ? (7 - (by & 7)) : (by & 7);
						const size_t address = (size_t)(tile & 0x7ff) * 32 + (size_t)(ty * 4 + tx / 2);
						if (address >= tiles.size())
							break;
						const int color = (tx & 1) ? (tiles[address] & 15) : (tiles[address] >> 4);
						if (x == 3)
							mSkyBands[y] = colors[color];
						if (y < STAR_ROWS && color != 0 && colors[color] != 0xff000000)
						{
							mStars.push_back({ (uint16_t)x, (uint16_t)y, colors[color] });
							mStars.push_back({ (uint16_t)(x + 256), (uint16_t)y, colors[color] });
						}
					}
				}
			}

			readColors(mEggColors, 0x0669b2);
			const std::vector<uint8_t> tiles = unpackRom(mReadRom, 0x17dbc2, true, 0x1800);
			mDeathEgg.assign(EGG_SIZE * EGG_SIZE, 0);
			const uint32_t mapping = 0x066c12 + (uint32_t)(int16_t)read16(0x066c12);
			const int numParts = std::min(read16(mapping), 32);
			for (int k = numParts - 1; k >= 0; --k)
			{
				const uint32_t part = mapping + 2 + k * 6;
				const int first = read16(part), attributes = read16(part + 2);
				const int top = (int)(int8_t)(first >> 8) + EGG_SIZE / 2, left = (int)(int16_t)read16(part + 4) + EGG_SIZE / 2;
				const int width = (((first >> 2) & 3) + 1) * 8, height = ((first & 3) + 1) * 8;
				for (int y = 0; y < height; ++y)
				{
					for (int x = 0; x < width; ++x)
					{
						const size_t address = (size_t)((attributes & 0x7ff) + (x / 8) * (height / 8) + y / 8) * 32 + (size_t)((y & 7) * 4 + (x & 7) / 2);
						if (address >= tiles.size())
							continue;
						const int color = (x & 1) ? (tiles[address] & 15) : (tiles[address] >> 4);
						const int px = left + ((attributes & 0x0800) ? (width - 1 - x) : x);
						const int py = top + ((attributes & 0x1000) ? (height - 1 - y) : y);
						if (color != 0 && px >= 0 && px < EGG_SIZE && py >= 0 && py < EGG_SIZE)
							mDeathEgg[(size_t)(py * EGG_SIZE + px)] = (uint8_t)color;
					}
				}
			}
		}

		void Ring::paintSky(uint32_t* pixels)
		{
			// Everything that was painted so far moves down, and above it there's the night, higher and higher
			const int pan = toInt(mPan);
			const int rows = std::min(pan, HEIGHT);
			if (rows <= 0)
				return;
			if (rows < HEIGHT)
				std::memmove(pixels + rows * WIDTH, pixels, (size_t)((HEIGHT - rows) * WIDTH) * sizeof(uint32_t));
			// Carnival Night's sky: nothing but stars, and a little blue where it ends
			for (int y = 0; y < rows; ++y)
			{
				const int height = pan - y;
				const int line = (height < 72) ? (SKY_ROWS - 1 - height) : 0;		// Its blue bands, from below
				// Where two of them meet, every other line
				const int other = std::max(std::min(line + ((y & 1) ? 5 : -5), SKY_ROWS - 1), 0);
				fill(pixels, 0, y, WIDTH, 1, (height < 2) ? 0xff000000 : mixPixel(mSkyBands[(height < 72) ? other : 0], 0xff000000, 90));
			}
			// Two layers of them, the nearer one is faster
			for (int layer = 0; layer < 2; ++layer)
			{
				const float speed = (layer == 0) ? 0.4f : 0.75f;
				const int scroll = toInt((mPan - SKY_HEIGHT) * speed) + (layer * 53) - 4 * STAR_ROWS;
				for (const Star& star : mStars)
				{
					for (int repeat = 0; repeat < 9; ++repeat)
					{
						const int y = scroll + repeat * STAR_ROWS + star.mY;
						if (y < 0 || y >= rows)
							continue;
						const int x = (star.mX + repeat * 171 + layer * 97) % 512;
						if (x < WIDTH)
							pixels[y * WIDTH + x] = (layer == 0) ? mixPixel(star.mColor, 0xff000000, 110) : star.mColor;
					}
				}
			}

			// And in front of them, right behind him: the Death Egg, as in Sky Sanctuary. Its lights come and go
			const float eggY = 112.0f + (mPan - SKY_HEIGHT) * 0.72f + std::sin((float)mClock * 0.021f) * 3.0f;
			const float wobble = (mEggHit > 0) ? std::exp(-(float)mEggHit * 0.05f) * std::sin((float)mEggHit * 0.9f) * 9.0f : 0.0f;
			const int left = 200 + toInt(wobble) - EGG_SIZE * EGG_SCALE / 2, top = toInt(eggY) - EGG_SIZE * EGG_SCALE / 2;
			if (!mDeathEgg.empty())
			{
				for (int y = std::max(top, 0); y < std::min(top + EGG_SIZE * EGG_SCALE, rows); ++y)
				{
					const int row = (y - top) / EGG_SCALE;
					const uint8_t* from = &mDeathEgg[(size_t)(row * EGG_SIZE)];
					uint32_t* to = pixels + y * WIDTH + left;
					for (int x = 0; x < EGG_SIZE * EGG_SCALE; ++x)
					{
						const int color = from[x / EGG_SCALE];
						if (color == 0)
							continue;
						to[x] = mEggColors[(color == EGG_LIGHT && (mEggHit > 40 || (((uint32_t)(row * 31 + x / EGG_SCALE / 3) * 2654435761u >> 16) + (uint32_t)mClock / ((mEggHit > 0) ? 3 : 24)) % ((mEggHit > 0) ? 2 : 5) == 0)) ? 12 : color];
					}
				}
			}

			if (mEggHit > 0)
			{
				// A hole, and it's easy to see whose
				const float x = 200.0f + wobble, y = eggY + 14.0f;
				drawPic(pixels, KO, x + 1.0f, y + 1.0f, 0.13f, 0.13f, false, 0xfcfcff, 256);
				drawPic(pixels, KO, x - 1.0f, y - 1.0f, 0.13f, 0.13f, false, 0x484848, 256);
				drawPic(pixels, KO, x, y, 0.13f, 0.13f, false, 0x080010, 256);
			}

			// How fast that goes
			const float speed = mPan - mPanBefore;
			if (std::fabs(speed) > 2.0f)
			{
				uint32_t seed = 99 + (uint32_t)(mClock / 2) * 7919u;
				for (int k = 0; k < 12; ++k)
				{
					seed = seed * 1103515245u + 12345u;
					const int x = (int)((seed >> 8) % WIDTH), y = (int)((seed >> 18) % HEIGHT);
					const int length = std::min((int)(std::fabs(speed) * 7.0f), HEIGHT - y);
					for (int py = y; py < y + length; ++py)
						pixels[py * WIDTH + x] = mixPixel(pixels[py * WIDTH + x], 0xffffffff, 110);
				}
			}
		}
	}
}

#endif
