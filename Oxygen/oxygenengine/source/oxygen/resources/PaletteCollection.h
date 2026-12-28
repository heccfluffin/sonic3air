/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/rendering/parts/palette/Palette.h"
#if defined(PLATFORM_3DS)
	#include <lemon/utility/RecentLookups.h>
#endif


class PaletteCollection : public SingleInstance<PaletteCollection>
{
public:
	void clear();
	void loadPalettes();

	const PaletteBase* getPalette(uint64 key, uint8 line) const;
	inline const std::unordered_map<uint64, PaletteBase>& getAllPalettes() const  { return mPalettes; }

	inline uint32 getGlobalChangeCounter() const  { return mGlobalChangeCounter; }

private:
	void loadPalettesInDirectory(const std::wstring& path, bool isModded);
	void addSpritePalettes();

private:
	std::unordered_map<uint64, PaletteBase> mPalettes;
	std::unordered_map<uint64, PaletteBase*> mRedirections;
#if defined(PLATFORM_3DS)
	mutable lemon::RecentLookups<const PaletteBase*, 64> mRecentLookups;	// Some mods load the same palettes many times per frame
#endif
	uint32 mGlobalChangeCounter = 0;
};
