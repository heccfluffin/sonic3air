/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/rendering/parts/palette/PaletteManager.h"


#if defined(PLATFORM_3DS)
namespace
{
	inline bool isLevelColor(uint16 colorIndex)  { return colorIndex >= 0x20 && colorIndex < 0x40; }

	uint32 makeGolden(uint32 color, int metal)
	{
		// By how bright it is: there's nothing left of its own color
		static const int STEPS[PaletteManager::NUM_METALS][6][3] =
		{
			{ { 20, 6, 22 }, { 102, 42, 16 }, { 194, 110, 8 }, { 247, 176, 14 }, { 255, 218, 80 }, { 255, 249, 200 } },
			{ { 24, 6, 28 }, { 112, 34, 46 }, { 200, 84, 72 }, { 250, 150, 112 }, { 255, 204, 170 }, { 255, 243, 228 } },
			{ { 12, 10, 32 }, { 58, 56, 94 }, { 126, 130, 166 }, { 198, 206, 222 }, { 246, 240, 216 }, { 255, 255, 248 } },
			{ { 4, 14, 28 }, { 8, 70, 54 }, { 16, 142, 78 }, { 62, 214, 104 }, { 178, 248, 130 }, { 242, 255, 208 } }
		};
		const int brightness = ((int)(color & 0xff) * 5 + (int)((color >> 8) & 0xff) * 8 + (int)((color >> 16) & 0xff) * 3) * 5 / 16;		// 0 to 1275
		const int step = std::min(brightness / 255, 4);
		const int part = brightness - step * 255;
		const int (&steps)[6][3] = STEPS[(metal <= PaletteManager::NUM_METALS) ? (metal - 1) : 0];
		int gold[3];
		for (int k = 0; k < 3; ++k)
			gold[k] = steps[step][k] + (steps[step + 1][k] - steps[step][k]) * part / 255;

		if (metal >= PaletteManager::METAL_RAINBOW)
		{
			// The same three values, going around: strongest in red, then in green, then in blue
			static const uint8 ORDERS[7][3] = { { 0, 1, 2 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 }, { 1, 2, 0 }, { 0, 2, 1 }, { 0, 1, 2 } };
			const int stepsEach = PaletteManager::NUM_RAINBOW_STEPS / 6;
			const int position = (metal - PaletteManager::METAL_RAINBOW) % PaletteManager::NUM_RAINBOW_STEPS;
			const uint8* from = ORDERS[position / stepsEach];
			const uint8* to = ORDERS[position / stepsEach + 1];
			const int original[3] = { gold[0], gold[1], gold[2] };
			for (int k = 0; k < 3; ++k)
				gold[k] = (original[from[k]] * (stepsEach - position % stepsEach) + original[to[k]] * (position % stepsEach)) / stepsEach;
		}
		return (color & 0xff000000) | (uint32)gold[0] | ((uint32)gold[1] << 8) | ((uint32)gold[2] << 16);
	}
}

void PaletteManager::setGolden(int metal)
{
	if (mGolden == metal)
		return;
	mGolden = metal;
	mMainPalette[0].invalidatePackedColorCache();		// The game writes them all again in its next frame
	mMainPalette[1].invalidatePackedColorCache();
}

void PaletteManager::setHue(int degrees)
{
	if (mHue == degrees)
		return;
	mHue = degrees;
	getHueFactors(degrees, mHueFactors);
	mMainPalette[0].invalidatePackedColorCache();
	mMainPalette[1].invalidatePackedColorCache();
}

void PaletteManager::getHueFactors(int degrees, int (&outFactors)[3][3])
{
	// As in a color TV: how bright it is stays the same, only the rest gets turned
	const float angle = (float)degrees * 0.017453293f;
	const float c = std::cos(angle);
	const float s = std::sin(angle);
	const float factors[3][3] =
	{
		{ 0.299f + 0.701f * c + 0.168f * s, 0.587f - 0.587f * c + 0.330f * s, 0.114f - 0.114f * c - 0.497f * s },
		{ 0.299f - 0.299f * c - 0.328f * s, 0.587f + 0.413f * c + 0.035f * s, 0.114f - 0.114f * c + 0.292f * s },
		{ 0.299f - 0.300f * c + 1.250f * s, 0.587f - 0.588f * c - 1.050f * s, 0.114f + 0.886f * c - 0.203f * s }
	};
	for (int k = 0; k < 9; ++k)
		outFactors[k / 3][k % 3] = roundToInt(factors[k / 3][k % 3] * 4096.0f);
}

uint32 PaletteManager::getTurned(uint32 color, const int (&factors)[3][3])
{
	const int parts[3] = { (int)(color & 0xff), (int)((color >> 8) & 0xff), (int)((color >> 16) & 0xff) };
	uint32 result = color & 0xff000000;
	for (int k = 0; k < 3; ++k)
		result |= (uint32)clamp((parts[0] * factors[k][0] + parts[1] * factors[k][1] + parts[2] * factors[k][2]) >> 12, 0, 255) << (k * 8);
	return result;
}
#endif

Color PaletteManager::unpackColor(uint16 packedColor)
{
	// Differentiate between:
	//  - Original hardware's packed colors (9-bit): 0000 BBB0 GGG0 RRR0
	//  - Extended packed colors (15-bit):           1BBB BBGG GGGR RRRR

	// Note that extended packed colors can be matched to the original packed colors when not using the lowermost 2 bits of each channel
	//  -> That also means when using these bits as well, they can even go higher than pure white at 0xff, but they will get clamped at that point

	uint32 color = 0xff000000;
	uint8& r = ((uint8*)&color)[0];
	uint8& g = ((uint8*)&color)[1];
	uint8& b = ((uint8*)&color)[2];
	if (packedColor & 0x8000)
	{
		r = (uint8)std::min(((packedColor) & 0x1f) * 0x09, 0xff);
		g = (uint8)std::min(((packedColor >> 5) & 0x1f) * 0x09, 0xff);
		b = (uint8)std::min(((packedColor >> 10) & 0x1f) * 0x09, 0xff);
	}
	else
	{
		r = ((packedColor >> 1) & 0x07) * 0x24;
		g = ((packedColor >> 5) & 0x07) * 0x24;
		b = ((packedColor >> 9) & 0x07) * 0x24;
	}
	return Color::fromABGR32(color);
}

PaletteManager::PaletteManager()
{
	mMainPalette[0].initPalette(0, MAIN_PALETTE_SIZE, BitFlagSet<PaletteBase::Properties>(), "#_main_primary");
	mMainPalette[1].initPalette(1, MAIN_PALETTE_SIZE, BitFlagSet<PaletteBase::Properties>(), "#_main_secondary");
}

void PaletteManager::preFrameUpdate()
{
	mSplitPositionY = 0x1fff;
	mUsesGlobalComponentTint = false;
	mGlobalComponentTintColor = Color::WHITE;
	mGlobalComponentAddedColor = Color::TRANSPARENT;
}

Palette& PaletteManager::getMainPalette(int paletteIndex)
{
	return mMainPalette[(paletteIndex >= 0 && paletteIndex < 2) ? paletteIndex : 0];
}

const Palette& PaletteManager::getMainPalette(int paletteIndex) const
{
	return mMainPalette[(paletteIndex >= 0 && paletteIndex < 2) ? paletteIndex : 0];
}

void PaletteManager::writePaletteEntry(int paletteIndex, uint16 colorIndex, uint32 color)
{
	RMX_CHECK(colorIndex < MAIN_PALETTE_SIZE, "Invalid color index " << colorIndex, return);
#if defined(PLATFORM_3DS)
	if (mGolden != 0 && isLevelColor(colorIndex))
		color = makeGolden(color, mGolden);
	else if (mHue != 0 && isLevelColor(colorIndex))
		color = getTurned(color);
#endif
	if (paletteIndex == 0)
	{
		mMainPalette[0].setPaletteEntry(colorIndex, color);
	}

	// Secondary palette gets written in both cases
	mMainPalette[1].setPaletteEntry(colorIndex, color);
}

void PaletteManager::writePaletteEntryPacked(int paletteIndex, uint16 colorIndex, uint16 packedColor)
{
	RMX_CHECK(colorIndex < MAIN_PALETTE_SIZE, "Invalid color index " << colorIndex, return);

	// Differentiate between:
	//  - Original hardware's packed colors (9-bit): 0000 BBB0 GGG0 RRR0
	//  - Extended packed colors (15-bit):           1BBB BBGG GGGR RRRR

	// Note that extended packed colors can be matched to the original packed colors when not using the lowermost 2 bits of each channel
	//  -> That also means when using these bits as well, they can even go higher than pure white at 0xff, but they will get clamped at that point

	Palette::PackedPaletteColor& cache = mMainPalette[paletteIndex].mPackedColorCache[colorIndex];
	if (cache.mPackedColor == packedColor && cache.mIsValid)
	{
		// Nothing to do... well except if this is the primary palette, then we should still make sure the secondary palette has the same color
		if (paletteIndex == 0)
		{
			mMainPalette[1].setPaletteEntryPacked(colorIndex, mMainPalette[0].getEntry(colorIndex), packedColor);
		}
		return;
	}

	unsigned int color = (colorIndex & 0x0f) ? 0xff000000 : 0;
	unsigned int packed = (unsigned int)packedColor;
	if (packed & 0x8000)
	{
		static const unsigned int CONV[0x20] = { 0, 9, 18, 27, 36, 45, 54, 63, 72, 81, 90, 99, 108, 117, 126, 135, 144, 153, 162, 171, 180, 189, 198, 207, 216, 225, 234, 243, 252, 255, 255, 255 };
		color = color | (CONV[((packed))       & 0x1f])
					  | (CONV[((packed) >> 5)  & 0x1f] << 8)
					  | (CONV[((packed) >> 10) & 0x1f] << 16);
	}
	else
	{
		static const unsigned int CONV[8] = { 0, 36, 72, 108, 144, 180, 216, 252 };
		color = color | (CONV[(packed >> 1) & 0x07])
					  | (CONV[(packed >> 5) & 0x07] << 8)
					  | (CONV[(packed >> 9) & 0x07] << 16);
	}
#if defined(PLATFORM_3DS)
	if (mGolden != 0 && isLevelColor(colorIndex))
		color = makeGolden(color, mGolden);
	else if (mHue != 0 && isLevelColor(colorIndex))
		color = getTurned(color);
#endif

	if (paletteIndex == 0)
	{
		mMainPalette[0].setPaletteEntryPacked(colorIndex, color, packedColor);
	}

	// Secondary palette gets written in both cases
	mMainPalette[1].setPaletteEntryPacked(colorIndex, color, packedColor);
}

void PaletteManager::setPaletteSplitPositionY(int py)
{
	mSplitPositionY = py;
}

void PaletteManager::setGlobalComponentTint(const Vec4f& tintColor, const Vec4f& addedColor)
{
	mUsesGlobalComponentTint = true;
	mGlobalComponentTintColor = tintColor;
	mGlobalComponentAddedColor = addedColor;
}

void PaletteManager::applyGlobalComponentTint(Vec4f& color) const
{
	if (mUsesGlobalComponentTint)
	{
		color = mGlobalComponentAddedColor + color * mGlobalComponentTintColor;
	}
}

void PaletteManager::applyGlobalComponentTint(Vec4f& tintColor, Vec4f& addedColor) const
{
	if (mUsesGlobalComponentTint)
	{
		tintColor *= mGlobalComponentTintColor;
		addedColor += mGlobalComponentAddedColor;
	}
}

void PaletteManager::serializeSaveState(VectorBinarySerializer& serializer, uint8 formatVersion)
{
	if (formatVersion >= 4)
	{
		mMainPalette[0].serializePalette(serializer, formatVersion);
		mMainPalette[1].serializePalette(serializer, formatVersion);
	}
	else
	{
		uint16 buffer[0x40];
		if (serializer.isReading())
		{
			serializer.serialize(buffer, 0x80);
			for (int i = 0; i < 0x40; ++i)
			{
				writePaletteEntryPacked(0, i, buffer[i]);
				writePaletteEntryPacked(1, i, buffer[i]);
			}
		}
		else
		{
			for (int i = 0; i < 0x40; ++i)
				buffer[i] = mMainPalette[0].getEntryPacked(i, true);
			serializer.serialize(buffer, 0x80);
		}
	}
}
