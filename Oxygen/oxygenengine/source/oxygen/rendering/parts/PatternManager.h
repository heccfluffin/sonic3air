/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <rmxbase.h>


class PatternManager
{
public:
	struct CacheItem
	{
		struct Pattern
		{
			uint8 mPixels[64] = { 0 };
		};
		Pattern mFlipVariation[4];
		// Note: Nothing else in here, so a cache item is exactly 256 bytes, and finding a pattern's pixels is a simple shift
		//  -> The original VRAM data and the debug atex are in separate arrays below (this mattered for the 3DS' software renderer)
	};

public:
	void refresh();

	uint8 getLastUsedAtex(uint16 patternIndex) const;
	void setLastUsedAtex(uint16 patternIndex, uint8 atex);

	inline const CacheItem* getPatternCache() const  { return mPatternCache; }
	const BitArray<0x800>& getChangeBits() const  { return mChangeBits; }

	void dumpAsPaletteBitmap(PaletteBitmap& output) const;

private:
	static_assert(sizeof(CacheItem) == 256, "Pattern cache items are meant to be exactly 256 bytes");
	CacheItem mPatternCache[0x800];
	uint8 mOriginalDataBackup[0x800][32] = { { 0 } };
	uint8 mLastUsedAtex[0x800] = { 0 };		// Only for debug output
	BitArray<0x800> mChangeBits;	// One bit for each pattern, so we know which ones were changed in the last "refresh" call
};
