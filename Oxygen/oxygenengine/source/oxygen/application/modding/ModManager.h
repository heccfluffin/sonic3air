/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Copyright (C) 2017-2026 by Eukaryot
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/application/modding/Mod.h"
#include <functional>

class ZipFileProvider;


class ModManager : public SingleInstance<ModManager>
{
public:
	~ModManager();

	inline const std::wstring& getModsBasePath() const  { return mBasePath; }

	inline const std::vector<Mod*>& getAllMods() const	   { return mAllMods; }
	inline const std::vector<Mod*>& getActiveMods() const  { return mActiveMods; }	// Sorted in inverse priority, i.e. highest prio mods are at the end of the list
	inline const std::unordered_map<uint64, Mod*>& getActiveModsByNameHash() const	{ return mActiveModsByNameHash; }
	inline const std::unordered_map<uint64, Mod*>& getModsByIDHash() const			{ return mModsByIDHash; }

	Mod* findModByIDHash(uint64 idHash) const  { return mapFindOrDefault(mModsByIDHash, idHash, nullptr); }
#if defined(PLATFORM_3DS)
	Mod* findModByLocalHash(uint64 localDirectoryHash) const  { return mapFindOrDefault(mModsByLocalDirectoryHash, localDirectoryHash, nullptr); }
#endif

#if defined(PLATFORM_3DS)
	inline const std::string& getTooLargeForStart() const  { return mTooLargeForStart; }		// Name of the mod that got turned off because of the last start

	// Scripts that didn't compile: some of the mods had to be loaded before all others, some don't work at all and are off now
	void onScriptsFailed(const std::vector<const Mod*>& movedMods, const std::vector<const Mod*>& brokenMods);
	inline bool takeScriptChanges()							{ const bool result = mHasScriptChanges;  mHasScriptChanges = false;  return result; }		// True if everything else needs to be loaded again
	inline const std::vector<Mod*>& getBrokenMods() const	{ return mBrokenMods; }
	inline void clearBrokenMods()							{ mBrokenMods.clear(); }
#endif

	void startup();
	void clear();
	bool rescanMods();
	void saveActiveMods();
#if defined(PLATFORM_3DS)
	void saveActiveMods(const std::vector<Mod*>& activeMods);		// Not necessarily the ones that are active now
#endif

	void setActiveMods(const std::vector<Mod*>& newActiveModsList);

	bool anyActiveModUsesFeature(uint64 featureNameHash) const;

	void copyModSettingsFromConfig();
	void copyModSettingsToConfig();

	bool addZipFileProvider(const std::wstring& zipLocalPath);
	bool tryRemoveZipFileProvider(const std::wstring& zipLocalPath);

private:
	struct FoundMod
	{
		std::wstring mLocalPath;
		std::wstring mDirectoryName;
		Json::Value mModJson;
	};

private:
	bool scanMods();
	void scanDirectoryRecursive(std::vector<FoundMod>& outFoundMods, const std::wstring& localPath);
	void findZipsRecursively(std::vector<std::wstring>& outZipPaths, const std::wstring& localPath, int maxDepth);
	void onActiveModsChanged(bool duringStartup = false);

private:
	std::wstring mBasePath;
	std::vector<Mod*> mAllMods;
	std::vector<Mod*> mActiveMods;
#if defined(PLATFORM_3DS)
	std::string mTooLargeForStart;
	std::vector<Mod*> mBrokenMods;
	bool mHasScriptChanges = false;
#endif
	std::unordered_map<uint64, Mod*> mActiveModsByNameHash;		// Each mod is registered by both its internal name and display name
	std::unordered_map<uint64, Mod*> mModsByLocalDirectoryHash;
	std::unordered_map<uint64, Mod*> mModsByIDHash;
	std::map<std::wstring, ZipFileProvider*> mZipFileProviders;
};
