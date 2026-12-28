/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "lemon/pch.h"
#include "lemon/utility/FlyweightString.h"
#include "lemon/utility/RecentLookups.h"


namespace lemon
{
	namespace detail
	{
		FlyweightStringManager::FlyweightStringManager()
		{
			mAllocPool.setPageSize(0x20000);
		}
	}


	void FlyweightString::set(uint64 hash)
	{
	#if defined(PLATFORM_3DS)
		// Every string that a script hands over to a native function comes along here
		static thread_local RecentLookups<detail::FlyweightStringManager::Entry*, 256> recentLookups;
		if (detail::FlyweightStringManager::Entry*const* recent = recentLookups.find(hash))
		{
			mEntry = *recent;
			return;
		}
	#endif
		const auto it = mManager.mEntryMap.find(hash);
		mEntry = (it == mManager.mEntryMap.end()) ? nullptr : it->second;
	#if defined(PLATFORM_3DS)
		if (nullptr != mEntry)
			recentLookups.add(hash, mEntry);		// Entries never get removed again
	#endif
	}

	void FlyweightString::set(uint64 hash, std::string_view name)
	{
		using Entry = detail::FlyweightStringManager::Entry;

		Entry*& entry = mManager.mEntryMap[hash];
		if (nullptr == entry)
		{
			// Allocate enough memory to hold both the Entry struct and the string content
			const size_t requiredSize = sizeof(Entry) + name.length();
			uint8* entryPointer = mManager.mAllocPool.allocateMemory(requiredSize);

			// Initialize the entry and data
			mEntry = new (static_cast<void*>(entryPointer)) Entry();
			uint8* contentPointer = entryPointer + sizeof(Entry);
			memcpy(contentPointer, name.data(), name.length());

			mEntry->mHash = hash;
			mEntry->mString = std::string_view((const char*)contentPointer, name.length());
			entry = mEntry;
		}
		else
		{
			mEntry = entry;
		}
	}

	void FlyweightString::set(std::string_view name)
	{
		set(name.empty() ? 0 : rmx::getMurmur2_64(name), name);
	}

	void FlyweightString::serialize(VectorBinarySerializer& serializer)
	{
		if (serializer.isReading())
		{
			const std::string_view stringView = serializer.readStringView(0xffff);
			set(rmx::getMurmur2_64(stringView), stringView);
		}
		else
		{
			serializer.write(getString(), 0xffff);
		}
	}

	void FlyweightString::write(VectorBinarySerializer& serializer) const
	{
		serializer.write(getString(), 0xffff);
	}
}
