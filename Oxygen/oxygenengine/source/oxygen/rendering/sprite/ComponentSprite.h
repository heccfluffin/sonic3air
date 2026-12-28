/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/rendering/sprite/SpriteBase.h"
#if defined(PLATFORM_3DS)
	#include <atomic>
#endif


class ComponentSprite : public SpriteBase
{
public:
	void clear();

#if defined(PLATFORM_3DS)
	~ComponentSprite();

	// Those of mods are kept packed, and only unpacked while they're in use: there can be a lot of them
	void pack();
	// Large pictures of mods, like in a gallery, stay in their PNG file until they get drawn. False if that's not possible, or not worth it
	bool loadLater(const std::wstring& filename);
	const Bitmap& getBitmap() const;		// Can be used until the end of the frame
	Bitmap& accessBitmap();					// To change it, so it won't be packed any more

	inline Vec2i getSize() const override  { return isStored() ? mPackedSize : mBitmap.getSize(); }

	// Packs on the second core of the New 3DS while the next ones get loaded
	class Packer
	{
	public:
		~Packer();
		void add(ComponentSprite& sprite);
		void wait();		// Until all are done

	private:
		struct Internal;
		Internal* mInternal = nullptr;
	};

	size_t getMemoryUsage() const;
	static void updatePacked(bool memoryIsShort);		// Once a frame while nothing gets drawn: lets go of what isn't in use any more
	static size_t getUnpackedBytes();

private:
	inline bool isStored() const  { return !mPacked.empty() || !mFilename.empty(); }
	void unpackBitmap() const;

private:
	mutable Bitmap mBitmap;
	std::vector<uint8> mPacked;
	std::string mFilename;
	Vec2i mPackedSize;
	mutable std::atomic<uint32> mLastUse{0};
	mutable std::atomic<bool> mIsUnpacked{false};
#else
	inline const Bitmap& getBitmap() const  { return mBitmap; }
	inline Bitmap& accessBitmap()  { return mBitmap; }

	inline Vec2i getSize() const override  { return mBitmap.getSize(); }

private:
	Bitmap mBitmap;
#endif
};
