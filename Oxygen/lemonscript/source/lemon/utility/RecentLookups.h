/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include <rmxbase.h>


namespace lemon
{

	// The latest results of lookups by a 64-bit hash, to be put in front of a larger map.
	// Finding something here takes a single memory access, while an "unordered_map" needs a division (slow on CPUs like the 3DS' one) and follows pointers.
	template<typename T, size_t SIZE>
	class RecentLookups
	{
	static_assert((SIZE & (SIZE - 1)) == 0, "Size must be a power of two");

	public:
		inline void clear()
		{
			for (Entry& entry : mEntries)
				entry.mUsed = false;
		}

		inline const T* find(uint64 hash) const
		{
			const Entry& entry = mEntries[getIndex(hash)];
			return (entry.mHash == hash && entry.mUsed) ? &entry.mValue : nullptr;
		}

		inline void add(uint64 hash, const T& value)
		{
			Entry& entry = mEntries[getIndex(hash)];
			entry.mHash = hash;
			entry.mValue = value;
			entry.mUsed = true;
		}

	private:
		struct Entry
		{
			uint64 mHash = 0;
			T mValue = T();
			bool mUsed = false;
		};

		static inline size_t getIndex(uint64 hash)
		{
			return (size_t)((uint32)hash ^ (uint32)(hash >> 32)) & (SIZE - 1);
		}

	private:
		Entry mEntries[SIZE];
	};

}
