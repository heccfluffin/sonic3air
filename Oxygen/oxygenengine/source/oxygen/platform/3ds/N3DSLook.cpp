/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: how a character from a mod looks (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#if !defined(N3DS_HOST_TEST)
	#include "oxygen/pch.h"
#endif

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSLook.h"

#include <algorithm>
#include <cmath>
#include <map>


namespace n3ds
{
	namespace
	{
		const uint32_t DEFAULTS[Look::NUM_PARTS] = { 0xffe85828, 0xff90b4fc, 0xff0000fc };		// Sonic's
		const float MAIN_LIGHTNESS[Look::NUM_PARTS] = { 126.0f, 198.0f, 126.0f };				// Of the ones in his palette that cover the most

		struct Hsl
		{
			float mHue = 0.0f;				// 0 to 360
			float mSaturation = 0.0f;		// As in HSV: 0 to 1
			float mLightness = 0.0f;		// 0 to 255
			float mValue = 0.0f;			// 0 to 255
		};

		Hsl getHsl(uint32_t abgr)
		{
			const float r = (float)(abgr & 0xff);
			const float g = (float)((abgr >> 8) & 0xff);
			const float b = (float)((abgr >> 16) & 0xff);
			const float high = std::max(r, std::max(g, b));
			const float low = std::min(r, std::min(g, b));
			Hsl hsl;
			hsl.mValue = high;
			hsl.mLightness = (high + low) / 2.0f;
			if (high <= low)
				return hsl;
			hsl.mSaturation = (high - low) / high;
			const float range = high - low;
			hsl.mHue = 60.0f * ((high == r) ? ((g - b) / range) : (high == g) ? ((b - r) / range + 2.0f) : ((r - g) / range + 4.0f));
			if (hsl.mHue < 0.0f)
				hsl.mHue += 360.0f;
			return hsl;
		}

		float getHueDistance(float a, float b)
		{
			const float distance = std::fabs(a - b);
			return std::min(distance, 360.0f - distance);
		}

		inline bool isSkin(const Hsl& hsl)  { return hsl.mHue >= 8.0f && hsl.mHue <= 45.0f && hsl.mSaturation >= 0.2f && hsl.mSaturation <= 0.62f && hsl.mValue >= 200.0f; }

		// The one that covers the most, among those the filter takes; 0 for none
		template<typename FILTER>
		uint32_t findMain(const uint32_t* pixels, int numPixels, int minimum, FILTER filter)
		{
			std::map<uint32_t, int> counts;
			for (int k = 0; k < numPixels; ++k)
			{
				if ((pixels[k] >> 24) >= 0x80 && filter(getHsl(pixels[k])))
					++counts[pixels[k] | 0xff000000];
			}
			uint32_t best = 0;
			for (const auto& pair : counts)
			{
				if (pair.second >= minimum)
				{
					minimum = pair.second + 1;
					best = pair.first;
				}
			}
			return best;
		}
	}


	bool Look::operator==(const Look& other) const
	{
		return mHash == other.mHash && getColorsKey() == other.getColorsKey() && mName == other.mName;
	}

	void Look::setName(const std::string& name)
	{
		mName.clear();
		for (char ch : name)
		{
			if (mName.size() < NAME_LENGTH && ch >= 0x20 && ch < 0x7f && !(mName.empty() && ch == ' '))
				mName += ch;
		}
		while (!mName.empty() && mName.back() == ' ')
			mName.pop_back();
	}

	uint32_t Look::getColor(Part part) const
	{
		const uint32_t color = mColors[part];
		const uint32_t r = (color >> 11) & 0x1f;
		const uint32_t g = (color >> 5) & 0x3f;
		const uint32_t b = color & 0x1f;
		return ((r << 3) | (r >> 2)) | (((g << 2) | (g >> 4)) << 8) | (((b << 3) | (b >> 2)) << 16) | 0xff000000;
	}

	void Look::setColor(Part part, uint32_t abgr)
	{
		mColors[part] = (uint16_t)(((abgr & 0xf8) << 8) | ((abgr >> 5) & 0x7e0) | ((abgr >> 19) & 0x1f));
		if (mColors[part] == 0)
			mColors[part] = 0x0841;		// Almost black
	}

	void Look::findColors(const uint32_t* ball, int ballWidth, int ballHeight, const uint32_t* standing, int width, int height)
	{
		// The outlines are dark as well, so black fur only shows if there's hardly anything else
		const auto isColorful = [](const Hsl& hsl) { return hsl.mSaturation >= 0.25f && hsl.mValue >= 90.0f; };
		const auto isGray = [](const Hsl& hsl) { return hsl.mSaturation < 0.25f && hsl.mValue >= 48.0f; };
		const auto isAnything = [](const Hsl&) { return true; };
		const int ballPixels = ballWidth * ballHeight;
		int covered = 0;
		for (int k = 0; k < ballPixels; ++k)
			covered += ((ball[k] >> 24) >= 0x80) ? 1 : 0;
		uint32_t fur = 0;
		if (covered > 0)
		{
			fur = findMain(ball, ballPixels, std::max(covered / 6, 1), isColorful);
			if (fur == 0)
				fur = findMain(ball, ballPixels, std::max(covered / 6, 1), isGray);
			if (fur == 0)
				fur = findMain(ball, ballPixels, 1, isAnything);
		}
		if (fur == 0)
			fur = findMain(standing, width * height, 1, [&](const Hsl& hsl) { return isColorful(hsl) && !isSkin(hsl); });
		if (fur == 0)
			fur = findMain(standing, width * height, 1, isAnything);
		setColor(FUR, (fur != 0) ? fur : DEFAULTS[FUR]);
		const Hsl furHsl = getHsl(fur);

		const uint32_t skin = findMain(standing, width * height, 2, [&](const Hsl& hsl) { return isSkin(hsl); });
		setColor(SKIN, (skin != 0) ? skin : DEFAULTS[SKIN]);

		// Right above the ground
		int bottom = height;
		while (bottom > 1 && std::all_of(standing + (bottom - 1) * width, standing + bottom * width, [](uint32_t pixel) { return (pixel >> 24) < 0x80; }))
			--bottom;
		const int top = std::max(bottom - 7, 0);
		const uint32_t shoes = findMain(standing + top * width, (bottom - top) * width, 4, [&](const Hsl& hsl)
			{ return isColorful(hsl) && !isSkin(hsl) && (furHsl.mSaturation < 0.25f || getHueDistance(hsl.mHue, furHsl.mHue) > 24.0f); });
		setColor(SHOES, (shoes != 0) ? shoes : DEFAULTS[SHOES]);
	}

	uint32_t Look::recolor(uint32_t abgr) const
	{
		const Hsl hsl = getHsl(abgr);
		if (!isSet() || hsl.mSaturation < 0.25f)
			return abgr;
		Part part;
		if (hsl.mHue >= 195.0f && hsl.mHue <= 275.0f)
			part = FUR;
		else if (hsl.mHue <= 6.0f || hsl.mHue >= 330.0f)
			part = SHOES;
		else if (hsl.mHue <= 50.0f)
			part = SKIN;
		else
			return abgr;

		// As much lighter or darker as it was
		const uint32_t target = getColor(part);
		uint32_t result = abgr & 0xff000000;
		for (int shift = 0; shift < 24; shift += 8)
		{
			float value = (float)((target >> shift) & 0xff);
			if (hsl.mLightness <= MAIN_LIGHTNESS[part])
				value *= hsl.mLightness / MAIN_LIGHTNESS[part];
			else
				value += (255.0f - value) * (hsl.mLightness - MAIN_LIGHTNESS[part]) / (255.0f - MAIN_LIGHTNESS[part]);
			result |= (uint32_t)std::min(std::max(value + 0.5f, 0.0f), 255.0f) << shift;
		}
		return result;
	}

	void Look::packName(uint8_t* out) const
	{
		for (int k = 0; k < 3; ++k)
			out[k] = (uint8_t)(mHash >> (k * 8));
		for (size_t k = 0; k < NAME_LENGTH; ++k)
			out[3 + k] = (k < mName.size()) ? (uint8_t)mName[k] : 0;
	}

	void Look::packColors(uint8_t* out) const
	{
		for (int k = 0; k < NUM_PARTS; ++k)
		{
			out[k * 2] = (uint8_t)mColors[k];
			out[k * 2 + 1] = (uint8_t)(mColors[k] >> 8);
		}
	}

	Look Look::unpack(const uint8_t* name, const uint8_t* colors)
	{
		Look look;
		for (int k = 0; k < NUM_PARTS; ++k)
			look.mColors[k] = (uint16_t)(colors[k * 2] | (colors[k * 2 + 1] << 8));
		if (!look.isSet())
			return Look();
		look.mHash = (uint32_t)name[0] | ((uint32_t)name[1] << 8) | ((uint32_t)name[2] << 16);
		std::string text;
		for (size_t k = 0; k < NAME_LENGTH && name[3 + k] != 0; ++k)
			text += (char)name[3 + k];
		look.setName(text);
		for (int k = SKIN; k < NUM_PARTS; ++k)
		{
			if (look.mColors[k] == 0)
				look.setColor((Part)k, DEFAULTS[k]);
		}
		return look;
	}

	uint32_t Look::makeHash(uint64_t key)
	{
		const uint32_t hash = (uint32_t)(key ^ (key >> 24) ^ (key >> 48)) & 0xffffff;
		return (hash == 0) ? 1 : hash;
	}
}

#endif
