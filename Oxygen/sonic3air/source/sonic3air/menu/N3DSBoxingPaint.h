/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Wawario's title match, small things that everything painting it needs
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <algorithm>
#include <cmath>
#include <cstdint>


namespace n3ds
{
	namespace boxing
	{
		inline uint32_t toPixel(uint32_t rgb)	{ return 0xff000000u | ((rgb & 0xff) << 16) | (rgb & 0xff00) | ((rgb >> 16) & 0xff); }
		inline float limit(float value, float low, float high)  { return std::max(low, std::min(value, high)); }
		inline float ease(float t)				{ t = limit(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
		inline float mix(float a, float b, float t)  { return a + (b - a) * limit(t, 0.0f, 1.0f); }
		inline int toInt(float value)			{ return (int)std::floor(value + 0.5f); }

		// "amount" from 0 to 256
		inline uint32_t mixPixel(uint32_t pixel, uint32_t other, int amount)
		{
			const uint32_t rb = (((pixel & 0xff00ff) * (256 - amount) + (other & 0xff00ff) * amount) >> 8) & 0xff00ff;
			const uint32_t g = (((pixel & 0xff00) * (256 - amount) + (other & 0xff00) * amount) >> 8) & 0xff00;
			return 0xff000000u | rb | g;
		}
	}
}

#endif
