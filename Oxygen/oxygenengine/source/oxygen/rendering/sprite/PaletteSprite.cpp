/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"
#include "oxygen/rendering/sprite/PaletteSprite.h"
#include "oxygen/drawing/software/Blitter.h"

#if defined(PLATFORM_3DS)
	#include "oxygen/platform/3ds/N3DSPackedPicture.h"
	#include <algorithm>
	#include <mutex>
#endif


namespace
{
	Vec2i roundUpToMultipleOf4(const Vec2i& vec)
	{
		// Assuming positive values for x and y
		return Vec2i((vec.x + 3) & 0xfffffffc, (vec.y + 3) & 0xfffffffc);
	}

	void applyPalette(Bitmap& output, int& outputReservedSize, const PaletteBitmap& input, const uint32* palette)
	{
		output.createReusingMemory(input.getSize(), outputReservedSize);
		for (int i = 0; i < output.getPixelCount(); ++i)
		{
			output.getData()[i] = palette[input[i]];
		}
	}

	void applyScale3x(PaletteBitmap& output, const PaletteBitmap& input)
	{
		// Based on https://en.wikipedia.org/wiki/Pixel-art_scaling_algorithms#Scale3%C3%97/AdvMAME3%C3%97_and_ScaleFX
		output.create(input.getSize() * 3);
		for (uint32 y = 0; y < (uint32)input.getHeight(); ++y)
		{
			const uint32 y0 = std::max<uint32>(y, 1) - 1;
			const uint32 y1 = y;
			const uint32 y2 = std::min<uint32>(y + 1, input.getHeight() - 1);

			const uint8* inputLine0 = &input[y0 * input.getWidth()];
			const uint8* inputLine1 = &input[y1 * input.getWidth()];
			const uint8* inputLine2 = &input[y2 * input.getWidth()];

			uint8* outputLine0 = &output[(y * 3) * output.getWidth()];
			uint8* outputLine1 = &output[(y * 3 + 1) * output.getWidth()];
			uint8* outputLine2 = &output[(y * 3 + 2) * output.getWidth()];

			for (uint32 x = 0; x < (uint32)input.getWidth(); ++x)
			{
				const uint32 x0 = std::max<uint32>(x, 1) - 1;
				const uint32 x1 = x;
				const uint32 x2 = std::min<uint32>(x + 1, input.getWidth() - 1);

				const uint8 A = inputLine0[x0];
				const uint8 B = inputLine0[x1];
				const uint8 C = inputLine0[x2];
				const uint8 D = inputLine1[x0];
				const uint8 E = inputLine1[x1];
				const uint8 F = inputLine1[x2];
				const uint8 G = inputLine2[x0];
				const uint8 H = inputLine2[x1];
				const uint8 I = inputLine2[x2];

				outputLine0[0] = (D==B && D!=H && B!=F) ? D : E;
				outputLine0[1] = (D==B && D!=H && B!=F && E!=C) || (B==F && B!=D && F!=H && E!=A) ? B : E;
				outputLine0[2] = (B==F && B!=D && F!=H) ? F : E;
				outputLine1[0] = (H==D && H!=F && D!=B && E!=A) || (D==B && D!=H && B!=F && E!=G) ? D : E;
				outputLine1[1] = E;
				outputLine1[2] = (B==F && B!=D && F!=H && E!=I) || (F==H && F!=B && H!=D && E!=C) ? F : E;
				outputLine2[0] = (H==D && H!=F && D!=B) ? D : E;
				outputLine2[1] = (F==H && F!=B && H!=D && E!=G) || (H==D && H!=F && D!=B && E!=I) ? H : E;
				outputLine2[2] = (F==H && F!=B && H!=D) ? F : E;

				outputLine0 += 3;
				outputLine1 += 3;
				outputLine2 += 3;
			}
		}
	}
}


void PaletteSprite::clear()
{
#if defined(PLATFORM_3DS)
	accessBitmap();
#endif
	mBitmap.clear(0);
}

void PaletteSprite::create(const Vec2i& size, const Vec2i& offset)
{
#if defined(PLATFORM_3DS)
	removePacked();
#endif
	mBitmap.create(size.x, size.y);
	mOffset = offset;
}

void PaletteSprite::createFromBitmap(const PaletteBitmap& bitmap, const Vec2i& offset)
{
#if defined(PLATFORM_3DS)
	removePacked();
#endif
	// Round size to next multiple of 4, which is needed when not using buffer textures
	const Vec2i size = roundUpToMultipleOf4(bitmap.getSize());
	if (size != bitmap.getSize())
	{
		mBitmap.create(size.x, size.y, 0);
		mBitmap.copyRect(bitmap, Recti(0, 0, size.x, size.y));
	}
	else
	{
		mBitmap.copy(bitmap);
	}
	mOffset = offset;
}

void PaletteSprite::createFromBitmap(PaletteBitmap&& bitmap, const Vec2i& offset)
{
#if defined(PLATFORM_3DS)
	removePacked();
#endif
	// Round size to next multiple of 4, which is needed when not using buffer textures
	const Vec2i size = roundUpToMultipleOf4(bitmap.getSize());
	if (size != bitmap.getSize())
	{
		mBitmap.create(size.x, size.y, 0);
		mBitmap.copyRect(bitmap, Recti(0, 0, size.x, size.y));
	}
	else
	{
		mBitmap.swap(bitmap);
	}
	mOffset = offset;
}

void PaletteSprite::createFromBitmap(const PaletteBitmap& bitmap, const Recti& sourceRect, const Vec2i& offset)
{
#if defined(PLATFORM_3DS)
	removePacked();
#endif
	// Round size to next multiple of 4, which is needed when not using buffer textures
	const Vec2i size = roundUpToMultipleOf4(sourceRect.getSize());
	if (size != sourceRect.getSize())
	{
		mBitmap.create(size.x, size.y, 0);
	}
	else
	{
		mBitmap.create(size.x, size.y);
	}
	mBitmap.copyRect(bitmap, sourceRect);
	mOffset = offset;
}

void PaletteSprite::createFromSpritePatterns(const std::vector<RenderUtils::SinglePattern>& patterns)
{
	if (patterns.empty())
		return;

	// Get bounding box of patterns
	int minX = 0xffff;
	int maxX = -0xffff;
	int minY = 0xffff;
	int maxY = -0xffff;
	for (const RenderUtils::SinglePattern& pattern : patterns)
	{
		minX = std::min(minX, pattern.mOffsetX);
		maxX = std::max(maxX, pattern.mOffsetX + 8);
		minY = std::min(minY, pattern.mOffsetY);
		maxY = std::max(maxY, pattern.mOffsetY + 8);
	}

	// Round size to next multiple of 4, which is needed when not using buffer textures
	maxX = minX + (maxX - minX + 3) / 4 * 4;
	maxY = minY + (maxY - minY + 3) / 4 * 4;

	// Create sprite
	create(Vec2i(maxX - minX, maxY - minY), Vec2i(minX, minY));
	clear();

	// Fill
	RenderUtils::blitSpritePatterns(mBitmap, -minX, -minY, patterns);
}

#if defined(PLATFORM_3DS)

namespace
{
	const size_t MAX_UNPACKED = 2 * 1024 * 1024;		// Bytes, if possible
	const size_t MAX_UPSCALED = 2 * 1024 * 1024;
	const uint32 KEPT_FRAMES = 3;						// At least: they can still be on the way to the screen

	// Two threads draw at the same time, and both can need the same sprite first
	std::mutex gUnpackMutex;
	std::vector<const PaletteSprite*> gUnpacked;
	std::vector<const PaletteSprite*> gUpscaled;
	size_t gUnpackedBytes = 0;
	size_t gUpscaledBytes = 0;
	std::atomic<uint32> gFrame(1);

	void removeFrom(std::vector<const PaletteSprite*>& list, const PaletteSprite* sprite)
	{
		list.erase(std::remove(list.begin(), list.end(), sprite), list.end());
	}
}

PaletteSprite::~PaletteSprite()
{
	if (mIsUnpacked || mIsUpscaled)
	{
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		if (mIsUnpacked)
		{
			letGoOfBitmap();
			removeFrom(gUnpacked, this);
		}
		if (mIsUpscaled)
		{
			letGoOfUpscaled();
			removeFrom(gUpscaled, this);
		}
	}
}

void PaletteSprite::letGoOfBitmap() const
{
	gUnpackedBytes -= (size_t)mBitmap.getPixelCount();
	PaletteBitmap().swap(mBitmap);
	mIsUnpacked = false;
}

void PaletteSprite::letGoOfUpscaled() const
{
	gUpscaledBytes -= (size_t)mUpscaledBitmap.getPixelCount();
	PaletteBitmap().swap(mUpscaledBitmap);
	mIsUpscaled = false;
}

void PaletteSprite::pack()
{
	if (!mPacked.empty() || mBitmap.empty())
		return;
	if (n3ds::packedpicture::packIndexed(mBitmap.getData(), (size_t)mBitmap.getWidth(), (size_t)mBitmap.getPixelCount(), mPacked))
	{
		mPackedSize = mBitmap.getSize();
		PaletteBitmap().swap(mBitmap);
	}
}

void PaletteSprite::removePacked()
{
	std::lock_guard<std::mutex> lock(gUnpackMutex);
	if (mIsUnpacked)
	{
		letGoOfBitmap();
		removeFrom(gUnpacked, this);
	}
	if (mIsUpscaled)
	{
		letGoOfUpscaled();
		removeFrom(gUpscaled, this);
	}
	std::vector<uint8>().swap(mPacked);
}

PaletteBitmap& PaletteSprite::accessBitmap()
{
	if (!mPacked.empty())
	{
		getBitmap();
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		gUnpackedBytes -= (size_t)mBitmap.getPixelCount();
		removeFrom(gUnpacked, this);
		mIsUnpacked = false;
		std::vector<uint8>().swap(mPacked);
	}
	return mBitmap;
}

const PaletteBitmap& PaletteSprite::getBitmap() const
{
	if (mPacked.empty())
		return mBitmap;

	mLastUse = gFrame.load();
	if (!mIsUnpacked)
	{
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		if (!mIsUnpacked)
		{
			mBitmap.create(mPackedSize);
			if (!n3ds::packedpicture::unpackIndexed(mPacked, mBitmap.getData(), (size_t)mPackedSize.x, (size_t)mBitmap.getPixelCount()))
				mBitmap.clear(0);
			gUnpacked.push_back(this);
			gUnpackedBytes += (size_t)mBitmap.getPixelCount();
			mIsUnpacked = true;
		}
	}
	return mBitmap;
}

const PaletteBitmap& PaletteSprite::getUpscaledBitmap() const
{
	mLastUpscaledUse = gFrame.load();
	if (!mIsUpscaled)
	{
		const PaletteBitmap& bitmap = getBitmap();
		std::lock_guard<std::mutex> lock(gUnpackMutex);
		if (!mIsUpscaled && !bitmap.empty())
		{
			applyScale3x(mUpscaledBitmap, bitmap);
			gUpscaled.push_back(this);
			gUpscaledBytes += (size_t)mUpscaledBitmap.getPixelCount();
			mIsUpscaled = true;
		}
	}
	return mUpscaledBitmap;
}

void PaletteSprite::updateUnpacked(bool memoryIsShort)
{
	const uint32 frame = ++gFrame;
	std::lock_guard<std::mutex> lock(gUnpackMutex);

	// The ones that weren't used for the longest time go first
	const size_t limitUnpacked = memoryIsShort ? 0 : MAX_UNPACKED;
	if (gUnpackedBytes > limitUnpacked)
	{
		std::sort(gUnpacked.begin(), gUnpacked.end(), [](const PaletteSprite* first, const PaletteSprite* second) { return first->mLastUse < second->mLastUse; });
		size_t count = 0;
		while (count < gUnpacked.size() && gUnpackedBytes > limitUnpacked * 3 / 4 && frame - gUnpacked[count]->mLastUse > KEPT_FRAMES)
			gUnpacked[count++]->letGoOfBitmap();
		gUnpacked.erase(gUnpacked.begin(), gUnpacked.begin() + count);
	}

	const size_t limitUpscaled = memoryIsShort ? 0 : MAX_UPSCALED;
	if (gUpscaledBytes > limitUpscaled)
	{
		std::sort(gUpscaled.begin(), gUpscaled.end(), [](const PaletteSprite* first, const PaletteSprite* second) { return first->mLastUpscaledUse < second->mLastUpscaledUse; });
		size_t count = 0;
		while (count < gUpscaled.size() && gUpscaledBytes > limitUpscaled * 3 / 4 && frame - gUpscaled[count]->mLastUpscaledUse > KEPT_FRAMES)
			gUpscaled[count++]->letGoOfUpscaled();
		gUpscaled.erase(gUpscaled.begin(), gUpscaled.begin() + count);
	}
}

size_t PaletteSprite::getUnpackedBytes()  { return gUnpackedBytes; }
size_t PaletteSprite::getUpscaledBytes()  { return gUpscaledBytes; }

#else

const PaletteBitmap& PaletteSprite::getUpscaledBitmap() const
{
	if (mUpscaledBitmap.empty())
	{
		// Apply Scale3x to get an upscaled version
		applyScale3x(mUpscaledBitmap, mBitmap);
	}
	return mUpscaledBitmap;
}

#endif
