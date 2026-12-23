/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: Time Attack ghosts of friends (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSFriendGhosts.h"
#include "sonic3air/data/SharedDatabase.h"
#include "sonic3air/data/TimeAttackData.h"

#include "oxygen/helper/JsonHelper.h"


namespace n3ds
{
	namespace friendghosts
	{
		namespace
		{
			std::map<std::wstring, std::vector<Entry>> gTables;		// By directory

			std::vector<Entry>& loadEntries(const std::wstring& directory)
			{
				const auto it = gTables.find(directory);
				if (it != gTables.end())
					return it->second;

				std::vector<Entry>& entries = gTables[directory];
				const std::wstring filename = directory + L"/friends.json";
				if (FTX::FileSystem->exists(filename))
				{
					const Json::Value root = JsonHelper::loadFile(filename);
					for (const Json::Value& value : root["Friends"])
					{
						if (!value.isObject() || !value["ID"].isString() || !value["Name"].isString() || !value["File"].isString() || !value["Frames"].isUInt() || entries.size() >= MAX_PER_TABLE)
							continue;
						Entry& entry = vectorAdd(entries);
						entry.mPlayerId = strtoull(value["ID"].asString().c_str(), nullptr, 16);
						entry.mName = value["Name"].asString();
						entry.mFilename = *String(value["File"].asString()).toWString();
						entry.mTime = value["Frames"].asUInt();
					}
				}
				return entries;
			}

			void saveEntries(const std::wstring& directory, const std::vector<Entry>& entries)
			{
				Json::Value root;
				Json::Value& friends = root["Friends"];
				for (const Entry& entry : entries)
				{
					Json::Value& value = friends.append(Json::Value());
					value["ID"] = rmx::hexString(entry.mPlayerId, 16, "");
					value["Name"] = entry.mName;
					value["File"] = *WString(entry.mFilename).toString();
					value["Frames"] = entry.mTime;
				}
				JsonHelper::saveFile(directory + L"/friends.json", root);
			}
		}

		const std::vector<Entry>& getEntries(const std::wstring& directory)
		{
			return loadEntries(directory);
		}

		ghostswap::Ghost getOwnGhost(uint16 zoneAndAct, uint8 category, const std::string& playerName)
		{
			ghostswap::Ghost ghost;
			const std::wstring directory = TimeAttackData::getSavePath(zoneAndAct, category);
			if (!directory.empty())
			{
				for (const TimeAttackData::Entry& entry : TimeAttackData::loadTable(zoneAndAct, category, directory + L"/records.json").mEntries)
				{
					// The best one whose file is still there and all right
					std::vector<uint8> recording;
					if (FTX::FileSystem->readFile(directory + L"/" + entry.mFilename, recording) && ghostswap::readRecording(recording, ghost) &&
						ghost.mZoneAndAct == zoneAndAct && ghost.mCategory == category)
					{
						ghost.mRecording.swap(recording);
						break;
					}
				}
			}
			ghost.mPlayerName = playerName;
			return ghost;
		}

		AddResult addGhost(uint64 playerId, const ghostswap::Ghost& ghost)
		{
			// Only acts there are in Time Attack ("ghostswap::decode" checked the rest)
			const SharedDatabase::Zone* zone = SharedDatabase::getZoneByInternalIndex(ghost.mZoneAndAct >> 8);
			if (nullptr == zone || (int)(ghost.mZoneAndAct & 0xff) >= zone->mActsTimeAttack || ghost.mRecording.empty())
				return AddResult::FAILED;
			const std::wstring directory = TimeAttackData::getSavePath(ghost.mZoneAndAct, ghost.mCategory);
			if (directory.empty())
				return AddResult::FAILED;

			std::vector<Entry>& entries = loadEntries(directory);
			for (const Entry& entry : entries)
			{
				if (entry.mPlayerId == playerId && entry.mTime <= ghost.mFrames && FTX::FileSystem->exists(directory + L"/" + entry.mFilename))
					return AddResult::FASTER_ONE_KEPT;
			}

			Entry entry;
			entry.mPlayerId = playerId;
			entry.mName = ghost.mPlayerName;
			entry.mFilename = *String("friend_" + rmx::hexString(playerId, 16, "") + ".s3rec").toWString();
			entry.mTime = ghost.mFrames;
			FTX::FileSystem->createDirectory(directory);
			if (!FTX::FileSystem->saveFile(directory + L"/" + entry.mFilename, ghost.mRecording))
				return AddResult::FAILED;

			// Same file name as this friend's ghost before, if any
			entries.erase(std::remove_if(entries.begin(), entries.end(), [playerId](const Entry& other) { return other.mPlayerId == playerId; }), entries.end());
			entries.insert(entries.begin(), entry);
			while (entries.size() > MAX_PER_TABLE)
			{
				FTX::FileSystem->removeFile(directory + L"/" + entries.back().mFilename);
				entries.pop_back();
			}
			saveEntries(directory, entries);
			return AddResult::ADDED;
		}
	}
}

#endif
