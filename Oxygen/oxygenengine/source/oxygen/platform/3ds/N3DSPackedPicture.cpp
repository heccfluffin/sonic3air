/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: packed pictures (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/pch.h"
#endif

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSPackedPicture.h"

#include <cstring>
#include <zlib.h>


namespace n3ds
{
	namespace packedpicture
	{
		namespace
		{
			// First byte: number of colors - 1 with a palette, which comes next then. Second byte: whether there is one
			const size_t HEADER_SIZE = 2;
			const size_t SMALLEST = 256;		// Pixels

			// Finds the colors; false if there are more than 256
			bool makeIndexed(const uint32_t* pixels, size_t numPixels, std::vector<uint32_t>& outColors, std::vector<uint8_t>& outIndices)
			{
				const size_t NUM_SLOTS = 1024;
				static_assert((NUM_SLOTS & (NUM_SLOTS - 1)) == 0, "Must be a power of two");
				int16_t slots[NUM_SLOTS];
				memset(slots, 0xff, sizeof(slots));
				outIndices.resize(numPixels);
				uint32_t lastColor = ~pixels[0];
				uint8_t lastIndex = 0;
				for (size_t k = 0; k < numPixels; ++k)
				{
					const uint32_t color = pixels[k];
					if (color != lastColor)
					{
						size_t slot = (color * 2654435761u) >> 22;
						while (slots[slot] >= 0 && outColors[slots[slot]] != color)
							slot = (slot + 1) & (NUM_SLOTS - 1);
						if (slots[slot] < 0)
						{
							if (outColors.size() >= 256)
								return false;
							slots[slot] = (int16_t)outColors.size();
							outColors.push_back(color);
						}
						lastColor = color;
						lastIndex = (uint8_t)slots[slot];
					}
					outIndices[k] = lastIndex;
				}
				return true;
			}
		}


		bool pack(const uint32_t* pixels, size_t numPixels, std::vector<uint8_t>& outData)
		{
			outData.clear();
			if (nullptr == pixels || numPixels < SMALLEST)
				return false;

			std::vector<uint32_t> colors;
			std::vector<uint8_t> indices;
			colors.reserve(256);
			const bool indexed = makeIndexed(pixels, numPixels, colors, indices);
			const uint8_t* source = indexed ? indices.data() : (const uint8_t*)pixels;
			const size_t sourceSize = indexed ? numPixels : (numPixels * 4);
			const size_t start = HEADER_SIZE + (indexed ? (colors.size() * 4) : 0);

			std::vector<uint8_t> buffer(compressBound((uLong)sourceSize));
			uLongf size = (uLongf)buffer.size();
			if (compress2(buffer.data(), &size, source, (uLong)sourceSize, 1) != Z_OK || start + size > numPixels * 3)
				return false;

			outData.resize(start + size);
			outData.shrink_to_fit();
			outData[0] = indexed ? (uint8_t)(colors.size() - 1) : 0;
			outData[1] = indexed ? 1 : 0;
			if (indexed)
				memcpy(&outData[HEADER_SIZE], colors.data(), colors.size() * 4);
			memcpy(&outData[start], buffer.data(), size);
			return true;
		}

		bool unpack(const std::vector<uint8_t>& data, uint32_t* outPixels, size_t numPixels)
		{
			if (data.size() <= HEADER_SIZE)
				return false;
			const bool indexed = (data[1] != 0);
			const size_t numColors = indexed ? ((size_t)data[0] + 1) : 0;
			const size_t start = HEADER_SIZE + numColors * 4;
			if (data.size() <= start)
				return false;

			if (!indexed)
			{
				uLongf size = (uLongf)(numPixels * 4);
				return uncompress((uint8_t*)outPixels, &size, &data[start], (uLong)(data.size() - start)) == Z_OK && size == numPixels * 4;
			}

			// The bytes go to the end of the same memory, then they turn into colors from the front
			uint32_t colors[256] = {};
			memcpy(colors, &data[HEADER_SIZE], numColors * 4);
			uint8_t* indices = (uint8_t*)outPixels + numPixels * 3;
			uLongf size = (uLongf)numPixels;
			if (uncompress(indices, &size, &data[start], (uLong)(data.size() - start)) != Z_OK || size != numPixels)
				return false;
			for (size_t k = 0; k < numPixels; ++k)
			{
				const uint8_t index = indices[k];
				outPixels[k] = colors[index];
			}
			return true;
		}
	}
}

#endif
