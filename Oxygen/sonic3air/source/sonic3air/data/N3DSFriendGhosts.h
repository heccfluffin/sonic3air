/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Time Attack ghosts of friends, received by local wireless (see N3DSGhostSwap). They're kept next to the
*	player's own recordings of the act and character, with their own list "friends.json": they never take one of the player's
*	five places in the records.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSGhostSwap.h"

#include <rmxbase.h>


namespace n3ds
{
	namespace friendghosts
	{
		static const size_t MAX_PER_TABLE = 3;		// Per act and character; the oldest one makes room

		struct Entry
		{
			uint64 mPlayerId = 0;
			std::string mName;
			std::wstring mFilename;
			uint32 mTime = 0;		// In frames
		};

		// "directory" as from "TimeAttackData::getSavePath"; the newest one first
		const std::vector<Entry>& getEntries(const std::wstring& directory);

		// The player's best run in an act as a package to send, without a recording if there's none (or it's from an older version)
		ghostswap::Ghost getOwnGhost(uint16 zoneAndAct, uint8 category, const std::string& playerName);

		enum class AddResult
		{
			ADDED,
			FASTER_ONE_KEPT,	// This friend's ghost from before was at least as fast
			FAILED
		};
		AddResult addGhost(uint64 playerId, const ghostswap::Ghost& ghost);
	}
}

#endif
