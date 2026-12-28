/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "lemon/utility/FlyweightString.h"
#include "lemon/utility/RecentLookups.h"


namespace lemon
{

	class API_EXPORT StringLookup
	{
	public:
		inline size_t size() const  { return mStrings.size(); }

	#if defined(PLATFORM_3DS)
		inline void clear()  { mStrings.clear(); mRecent.clear(); }
		inline const FlyweightString* getStringByHash(uint64 hash) const
		{
			// Mods look up the same few strings again and again
			if (const FlyweightString*const* recent = mRecent.find(hash))
				return *recent;
			const FlyweightString* str = mapFind(mStrings, hash);
			if (nullptr != str)
				mRecent.add(hash, str);
			return str;
		}
	#else
		inline void clear()  { mStrings.clear(); }
		inline const FlyweightString* getStringByHash(uint64 hash) const  { return mapFind(mStrings, hash); }
	#endif
		inline void addString(FlyweightString str)				  { mStrings[str.getHash()] = str; }
		inline void addString(std::string_view str, uint64 hash)  { mStrings[hash] = str; }

		void addFromList(const std::vector<FlyweightString>& list);

	private:
		std::unordered_map<uint64, FlyweightString> mStrings;
	#if defined(PLATFORM_3DS)
		mutable RecentLookups<const FlyweightString*, 256> mRecent;		// Entries of the map stay where they are when others get added
	#endif
	};


	struct API_EXPORT StringRef : public FlyweightString
	{
		inline StringRef() : FlyweightString() {}
		inline explicit StringRef(uint64 hash) : FlyweightString(hash) {}
		inline explicit StringRef(FlyweightString str) : FlyweightString(str) {}
	};

}
