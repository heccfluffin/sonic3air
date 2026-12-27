/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/rendering/sprite/SpriteBase.h"
#include "oxygen/rendering/utils/RenderUtils.h"

#if defined(PLATFORM_3DS)
	#include <atomic>
#endif


class PaletteSprite : public SpriteBase
{
public:
	void clear();
	void create(const Vec2i& size, const Vec2i& offset);
	void createFromBitmap(const PaletteBitmap& bitmap, const Vec2i& offset);
	void createFromBitmap(PaletteBitmap&& bitmap, const Vec2i& offset);
	void createFromBitmap(const PaletteBitmap& bitmap, const Recti& sourceRect, const Vec2i& offset);
	void createFromSpritePatterns(const std::vector<RenderUtils::SinglePattern>& patterns);

#if defined(PLATFORM_3DS)
	PaletteSprite() = default;
	PaletteSprite(const PaletteSprite&) = delete;
	~PaletteSprite();

	// There can be thousands of them, so those from files are kept packed, and only unpacked while they're in use. The same goes for the
	// upscaled ones, which are nine times as large
	void pack();
	PaletteBitmap& accessBitmap();						// To change it, so it won't be packed any more
	const PaletteBitmap& getBitmap() const;				// Can be used until the end of the frame, just like the upscaled one
	const PaletteBitmap& getUpscaledBitmap() const;

	inline Vec2i getSize() const override  { return mPacked.empty() ? mBitmap.getSize() : mPackedSize; }

	inline size_t getMemoryUsage() const  { return mPacked.size() + (size_t)mBitmap.getPixelCount(); }		// Without the upscaled one
	static void updateUnpacked(bool memoryIsShort);		// Once a frame while nothing gets drawn: lets go of what isn't in use any more
	static size_t getUnpackedBytes();
	static size_t getUpscaledBytes();

private:
	void removePacked();		// Before it gets a new content
	void letGoOfBitmap() const;
	void letGoOfUpscaled() const;

private:
	mutable PaletteBitmap mBitmap;
	mutable PaletteBitmap mUpscaledBitmap;		// Used for smoother rotation
	std::vector<uint8> mPacked;
	Vec2i mPackedSize;
	mutable std::atomic<uint32> mLastUse{0};
	mutable std::atomic<uint32> mLastUpscaledUse{0};
	mutable std::atomic<bool> mIsUnpacked{false};
	mutable std::atomic<bool> mIsUpscaled{false};
#else
	inline PaletteBitmap& accessBitmap()  { return mBitmap; }
	inline const PaletteBitmap& getBitmap() const  { return mBitmap; }
	const PaletteBitmap& getUpscaledBitmap() const;

	inline Vec2i getSize() const override  { return mBitmap.getSize(); }

private:
	PaletteBitmap mBitmap;
	mutable PaletteBitmap mUpscaledBitmap;	// Used for smoother rotation
#endif
};
