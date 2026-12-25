/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <rmxbase.h>
#include <optional>


class RawDataCollection : public SingleInstance<RawDataCollection>
{
public:
	struct RawData
	{
		std::vector<uint8> mContent;
		std::optional<uint32> mRomInjectAddress;
		bool mIsModded = false;
	};

public:
	const std::vector<const RawData*>& getRawData(uint64 key) const;

	void clear();
	void loadRawData();
	void applyRomInjections(uint8* rom, uint32 romSize) const;

#if defined(PLATFORM_3DS)
	// Data made by the game itself, used instead of anything loaded with that key (like a level layout from a mod)
	void setOverride(uint64 key, const std::vector<uint8>& content, void (*onUsed)() = nullptr);		// The function gets called each time right before it's used
	void clearOverrides();
#endif

private:
	void loadRawDataInDirectory(const std::wstring& path, bool isModded);

private:
	std::unordered_map<uint64, std::vector<const RawData*>> mRawDataMap;
	std::vector<const RawData*> mRomInjections;
	ObjectPool<RawData> mRawDataPool;
#if defined(PLATFORM_3DS)
	struct Override
	{
		RawData mRawData;
		std::vector<const RawData*> mList;
		void (*mOnUsed)() = nullptr;
	};
	std::unordered_map<uint64, Override> mOverrides;
#endif
};
