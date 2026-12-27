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
			const size_t SMALLEST_INDEXED = 128;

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

		/* Indexed pictures: the first byte is the number of colors, with those next, or 0 if there are more than 16. Then:
		 *   00nnnnnn  n + 1 pixels that are listed, two per byte with up to 16 colors
		 *   01nnnnnn  n + 1 pixels like the ones above them
		 *   1nnncccc  n + 2 pixels with color c; if n is 7, the next byte gets added
		 *   1nnnnnnn  n + 2 pixels with the color in the next byte (with more than 16 colors)
		 */
		bool packIndexed(const uint8_t* pixels, size_t width, size_t numPixels, std::vector<uint8_t>& outData)
		{
			outData.clear();
			if (nullptr == pixels || width == 0 || numPixels < SMALLEST_INDEXED)
				return false;

			uint8_t colors[16];
			uint8_t numbers[256];
			size_t numColors = 0;
			{
				bool used[256] = {};
				for (size_t k = 0; k < numPixels; ++k)
					used[pixels[k]] = true;
				for (int color = 0; color < 256; ++color)
				{
					if (!used[color])
						continue;
					if (numColors < 16)
					{
						colors[numColors] = (uint8_t)color;
						numbers[color] = (uint8_t)numColors;
					}
					++numColors;
				}
			}
			const bool isSmall = (numColors <= 16);

			static thread_local std::vector<uint8_t> buffer;
			buffer.clear();
			buffer.push_back(isSmall ? (uint8_t)numColors : 0);
			if (isSmall)
				buffer.insert(buffer.end(), colors, colors + numColors);

			size_t listed = 0;		// Pixels before "position" that still have to be written
			const auto writeListed = [&](size_t end)
			{
				while (listed > 0)
				{
					const size_t count = (listed < 64) ? listed : 64;
					const uint8_t* source = &pixels[end - listed];
					buffer.push_back((uint8_t)(count - 1));
					if (isSmall)
					{
						for (size_t k = 0; k < count; k += 2)
							buffer.push_back((uint8_t)(numbers[source[k]] | ((k + 1 < count) ? (numbers[source[k + 1]] << 4) : 0)));
					}
					else
						buffer.insert(buffer.end(), source, source + count);
					listed -= count;
				}
			};

			for (size_t position = 0; position < numPixels; )
			{
				size_t above = 0;
				if (position >= width)
				{
					while (above < 64 && position + above < numPixels && pixels[position + above] == pixels[position + above - width])
						++above;
				}
				const size_t longestRun = isSmall ? (9 + 255) : 129;
				size_t run = 1;
				while (run < longestRun && position + run < numPixels && pixels[position + run] == pixels[position])
					++run;

				if (above >= 3 && above >= run)
				{
					writeListed(position);
					buffer.push_back((uint8_t)(0x40 + above - 1));
					position += above;
				}
				else if (run >= 4 || (run >= 2 && listed == 0))
				{
					writeListed(position);
					if (isSmall)
					{
						const size_t length = (run - 2 < 7) ? (run - 2) : 7;
						buffer.push_back((uint8_t)(0x80 | (length << 4) | numbers[pixels[position]]));
						if (length == 7)
							buffer.push_back((uint8_t)(run - 9));
					}
					else
					{
						buffer.push_back((uint8_t)(0x80 + run - 2));
						buffer.push_back(pixels[position]);
					}
					position += run;
				}
				else
				{
					++listed;
					++position;
				}
			}
			writeListed(numPixels);

			if (buffer.size() > numPixels * 3 / 4)
				return false;
			outData = std::vector<uint8_t>(buffer.begin(), buffer.end());		// Without anything to spare
			return true;
		}

		bool unpackIndexed(const std::vector<uint8_t>& data, uint8_t* outPixels, size_t width, size_t numPixels)
		{
			const size_t size = data.size();
			if (size < 2 || width == 0 || data[0] > 16 || size < (size_t)data[0] + 1)
				return false;
			const bool isSmall = (data[0] != 0);
			uint8_t colors[16] = {};
			memcpy(colors, &data[1], data[0]);

			const uint8_t* source = data.data() + 1 + data[0];
			const uint8_t* end = data.data() + size;
			uint8_t* target = outPixels;
			uint8_t* const targetEnd = outPixels + numPixels;
			while (source < end)
			{
				const uint8_t code = *source++;
				size_t count;
				if (code & 0x80)
				{
					uint8_t color;
					if (isSmall)
					{
						color = colors[code & 0x0f];
						count = ((code >> 4) & 7) + 2;
						if (count == 9)
						{
							if (source >= end)
								return false;
							count += *source++;
						}
					}
					else
					{
						if (source >= end)
							return false;
						count = (code & 0x7f) + 2;
						color = *source++;
					}
					if (count > (size_t)(targetEnd - target))
						return false;
					memset(target, color, count);
				}
				else if (code & 0x40)
				{
					count = (code & 0x3f) + 1;
					if (count > (size_t)(targetEnd - target) || (size_t)(target - outPixels) < width)
						return false;
					const uint8_t* above = target - width;
					for (size_t k = 0; k < count; ++k)		// Not all at once: narrow pictures overlap here
						target[k] = above[k];
				}
				else
				{
					count = code + 1;
					const size_t bytes = isSmall ? ((count + 1) / 2) : count;
					if (count > (size_t)(targetEnd - target) || bytes > (size_t)(end - source))
						return false;
					if (isSmall)
					{
						for (size_t k = 0; k < count; ++k)
							target[k] = colors[(source[k / 2] >> ((k & 1) * 4)) & 0x0f];
					}
					else
						memcpy(target, source, count);
					source += bytes;
				}
				target += count;
			}
			return (target == targetEnd);
		}
	}
}

#endif
