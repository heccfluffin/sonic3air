/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: pictures with 32 bits per pixel, packed for the memory. Mods can have hundreds of them, for more than 80 MB, but
*	most have few colors and lots of empty space
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstddef>
#include <cstdint>
#include <vector>


namespace n3ds
{
	namespace packedpicture
	{
		// False if it isn't worth it. "outData" is empty then
		bool pack(const uint32_t* pixels, size_t numPixels, std::vector<uint8_t>& outData);
		bool unpack(const std::vector<uint8_t>& data, uint32_t* outPixels, size_t numPixels);

		// The same with 8 bits per pixel. There can be thousands of these, so packing and unpacking is about as quick as copying them
		bool packIndexed(const uint8_t* pixels, size_t width, size_t numPixels, std::vector<uint8_t>& outData);
		bool unpackIndexed(const std::vector<uint8_t>& data, uint8_t* outPixels, size_t width, size_t numPixels);
	}
}

#endif
