/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: unpacks mod archives that are on the SD card already (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/mods/N3DSArchivePicker.h"
#include "sonic3air/helper/DrawingUtils.h"
#include "sonic3air/menu/GameMenuBase.h"
#include "sonic3air/menu/SharedResources.h"

#include "oxygen/application/input/InputManager.h"
#include "oxygen/application/modding/ModManager.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSModServer.h"

#include <atomic>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>


struct ArchivePicker::Shared
{
	std::atomic<int> mFilesDone { 0 };
	std::atomic<int> mFilesTotal { 0 };
	bool mFinished = false;					// Main thread only
	n3ds::modserver::InstallResult mResult;
};

namespace
{
	const int VISIBLE_ROWS = 6;

	bool isArchive(const std::string& name)
	{
		String lower(name);
		lower.lowerCase();
		const std::string text = lower.toStdString();
		const auto endsWith = [&text](const char* suffix) { const size_t length = strlen(suffix); return text.length() > length && text.compare(text.length() - length, length, suffix) == 0; };
		return text[0] != '.' && (endsWith(".zip") || endsWith(".rar") || endsWith(".7z"));
	}

	std::string shorten(const std::string& text, size_t length)
	{
		return (text.size() <= length) ? text : (text.substr(0, length - 9) + "..." + text.substr(text.size() - 6));
	}
}


void ArchivePicker::open(const std::string& modsDirectory, const std::string& workDirectory)
{
	mIsOpen = true;
	mTime = 0.0f;
	mModsDirectory = modsDirectory;
	mWorkDirectory = workDirectory;
	mSelected = 0;
	mFirstVisible = 0;
	mAskRemove = false;
	mMessage.clear();
	mShared.reset();
	scan();
}

void ArchivePicker::scan()
{
	// Where downloads end up, or where people put them
	const std::pair<std::string, const char*> places[] =
	{
		{ mModsDirectory, "mods folder" },
		{ "sdmc:/3ds/sonic3air/", "3ds/sonic3air" },
		{ "sdmc:/3ds/", "3ds" },
		{ "sdmc:/Download/", "Download" },
		{ "sdmc:/Downloads/", "Downloads" },
		{ "sdmc:/", "SD card" }
	};
	mArchives.clear();
	for (const auto& place : places)
	{
		DIR* directory = opendir(place.first.c_str());
		if (nullptr == directory)
			continue;
		while (const dirent* entry = readdir(directory))
		{
			struct stat info;
			Archive archive;
			archive.mName = entry->d_name;
			archive.mPath = place.first + archive.mName;
			archive.mPlace = place.second;
			// The SD card doesn't care about "Download" and "download" being different
			const bool known = std::any_of(mArchives.begin(), mArchives.end(), [&archive](const Archive& other) { return other.mPath == archive.mPath; });
			if (known || !isArchive(archive.mName) || stat(archive.mPath.c_str(), &info) != 0 || !S_ISREG(info.st_mode))
				continue;
			archive.mBytes = (uint64)info.st_size;
			mArchives.push_back(archive);
		}
		closedir(directory);
	}
	std::stable_sort(mArchives.begin(), mArchives.end(), [](const Archive& a, const Archive& b) { return a.mName < b.mName; });
}

void ArchivePicker::unpack()
{
	std::shared_ptr<Shared> shared = std::make_shared<Shared>();
	mShared = shared;
	mMessage.clear();
	const std::string path = mArchives[mSelected].mPath;
	const std::string name = mArchives[mSelected].mName;
	const std::string modsDirectory = mModsDirectory;
	const std::string tempDirectory = mWorkDirectory + "archive_install/";
	n3ds::filewriter::runInBackground("unpacking a mod", [shared, path, name, modsDirectory, tempDirectory]()
	{
		shared->mResult = n3ds::modserver::installZip(path, name, modsDirectory, tempDirectory, [&shared](int done, int total)
		{
			shared->mFilesDone = done;
			shared->mFilesTotal = total;
		});
	},
	[shared]()
	{
		shared->mFinished = true;
	});
}

void ArchivePicker::remove()
{
	Archive& archive = mArchives[mSelected];
	if (archive.mPath.compare(0, mModsDirectory.size(), mModsDirectory) == 0)
		ModManager::instance().tryRemoveZipFileProvider(String(archive.mName).toStdWString());		// It may be in use as a mod by itself
	mMessageGood = (unlink(archive.mPath.c_str()) == 0);
	mMessage = mMessageGood ? ("Deleted " + shorten(archive.mName, 36) + ". The mod itself stays.") : "It couldn't be deleted.";
	if (mMessageGood)
	{
		mArchives.erase(mArchives.begin() + mSelected);
		mInstalled.push_back("");		// So the list of mods gets updated
		mSelected = clamp(mSelected, 0, std::max((int)mArchives.size() - 1, 0));
	}
}

void ArchivePicker::update(float timeElapsed)
{
	mTime += timeElapsed;
	if (nullptr != mShared)
	{
		if (!mShared->mFinished)
			return;
		const n3ds::modserver::InstallResult& result = mShared->mResult;
		mMessage = result.mMessage;
		mMessageGood = result.mSuccess;
		if (result.mSuccess)
		{
			mArchives[mSelected].mUnpacked = true;
			if (result.mTurnOnAll)
				mInstalled.insert(mInstalled.end(), result.mFolders.begin(), result.mFolders.end());
			else
				mInstalled.push_back(result.mFolder);
		}
		GameMenuBase::playMenuSound(result.mSuccess ? 0x63 : 0xb2);
		RMX_LOG_INFO("Mods from the SD card: " << mMessage);
		mShared.reset();
		return;
	}
	if (mTime < 0.2f)
		return;

	const InputManager::ControllerScheme& keys = InputManager::instance().getController(0);
	if (mAskRemove)
	{
		if (keys.A.justPressed())
		{
			mAskRemove = false;
			remove();
			GameMenuBase::playMenuSound(0x63);
		}
		else if (keys.B.justPressed() || keys.Back.justPressed() || keys.Start.justPressed())
		{
			mAskRemove = false;
			GameMenuBase::playMenuSound(0xad);
		}
		return;
	}

	const int count = (int)mArchives.size();
	const int step = (keys.Down.justPressedOrRepeat() ? 1 : 0) - (keys.Up.justPressedOrRepeat() ? 1 : 0);
	if (step != 0 && count > 1)
	{
		mSelected = (mSelected + step + count) % count;
		mMessage.clear();
		GameMenuBase::playMenuSound(0x5b);
	}
	mFirstVisible = clamp(mFirstVisible, std::max(mSelected - VISIBLE_ROWS + 1, 0), mSelected);

	if (keys.A.justPressed() && count > 0)
	{
		GameMenuBase::playMenuSound(0x63);
		unpack();
	}
	else if (keys.Y.justPressed() && count > 0 && mArchives[mSelected].mUnpacked)
	{
		GameMenuBase::playMenuSound(0x63);
		mAskRemove = true;
	}
	else if (keys.B.justPressed() || keys.Back.justPressed() || keys.Start.justPressed())
	{
		GameMenuBase::playMenuSound(0xad);
		mIsOpen = false;
	}
}

bool ArchivePicker::takeInstalledMod(std::string& outFolder)
{
	if (mInstalled.empty())
		return false;
	outFolder = mInstalled.front();
	mInstalled.erase(mInstalled.begin());
	return true;
}

void ArchivePicker::render(Drawer& drawer)
{
	if (!mIsOpen)
		return;

	const float alpha = std::min(mTime / 0.15f, 1.0f);
	const Color white(1.0f, 1.0f, 1.0f, alpha);
	const Color gray(0.7f, 0.75f, 0.85f, alpha);
	const Color yellow(1.0f, 0.85f, 0.3f, alpha);
	const Color green(0.55f, 0.9f, 0.55f, alpha);
	const Color blue(0.4f, 0.6f, 1.0f, alpha);
	drawer.drawRect(Rectf(0.0f, 0.0f, 400.0f, 240.0f), Color(0.0f, 0.0f, 0.0f, 0.6f * alpha));
	const Recti panel(12, 20, 376, 196);
	drawer.drawRect(Rectf(panel), Color(0.07f, 0.10f, 0.22f, alpha));
	drawer.drawRect(Rectf((float)panel.x, (float)panel.y, (float)panel.width, 2.0f), blue);
	drawer.drawRect(Rectf((float)panel.x, (float)(panel.y + panel.height - 2), (float)panel.width, 2.0f), blue);
	drawer.printText(global::mSonicFontB, Recti(panel.x + 12, panel.y + 9, 0, 10), "UNPACK MODS FROM THE SD CARD", 1, Color(0.6f, 0.8f, 1.0f, alpha));

	if (mArchives.empty())
	{
		drawer.printText(global::mOxyfontRegular, Recti(panel.x + 14, panel.y + 40, 0, 10), "No .zip, .rar or .7z files found.", 1, white);
		drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, panel.y + 64, 0, 10), "Put them in one of these places on the SD card:", 1, gray);
		drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, panel.y + 80, 0, 10), "its top folder, Download, 3ds, or 3ds/sonic3air.", 1, gray);
	}
	const int count = (int)mArchives.size();
	for (int row = 0; row < VISIBLE_ROWS && mFirstVisible + row < count; ++row)
	{
		const Archive& archive = mArchives[mFirstVisible + row];
		const bool selected = (mFirstVisible + row == mSelected);
		const int y = panel.y + 32 + row * 20;
		if (selected)
			drawer.drawRect(Rectf((float)panel.x + 8, (float)y - 2, (float)panel.width - 16, 19.0f), Color(0.2f, 0.32f, 0.62f, alpha));
		drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, y + 2, 0, 10), String(shorten(archive.mName, 38)), 1, selected ? yellow : white);
		const uint32 kilobytes = (uint32)(archive.mBytes / 1024);
		const String size = (kilobytes < 1024) ? String(0, "%d KB", (int)std::max<uint32>(kilobytes, 1)) : String(0, "%d.%d MB", (int)(kilobytes / 1024), (int)(kilobytes % 1024 * 10 / 1024));
		drawer.printText(global::mOxyfontTiny, Recti(panel.x + panel.width - 14, y + 3, 0, 10), archive.mUnpacked ? String("unpacked") : (size + ", " + archive.mPlace.c_str()), 3, archive.mUnpacked ? green : gray);
	}
	if (count > VISIBLE_ROWS)
	{
		const float height = 20.0f * VISIBLE_ROWS;
		drawer.drawRect(Rectf((float)(panel.x + panel.width - 5), (float)panel.y + 30.0f + height * (float)mFirstVisible / (float)count, 2.0f, height * (float)VISIBLE_ROWS / (float)count), blue);
	}

	std::string text = mMessage;
	Color color = mMessageGood ? green : Color(1.0f, 0.55f, 0.55f, alpha);
	if (nullptr != mShared)
	{
		const int total = mShared->mFilesTotal;
		const int done = mShared->mFilesDone;
		text = (total > 0) ? ("Unpacking... " + std::to_string(done) + " of " + std::to_string(total) + " files") : std::string("Having a look inside...");
		color = white;
		if (total > 0)
			drawer.drawRect(Rectf((float)panel.x + 14, (float)(panel.y + panel.height - 24), (float)(panel.width - 28) * std::min((float)done / (float)total, 1.0f), 4.0f), yellow);
	}
	else if (mAskRemove)
	{
		text = "Delete " + shorten(mArchives[mSelected].mName, 36) + " from the SD card? The unpacked mod stays.";
		color = yellow;
	}
	for (int line = 0; line < 2 && !text.empty(); ++line)
	{
		const size_t MAX_CHARS = 62;
		size_t cut = text.size();
		if (cut > MAX_CHARS)
		{
			cut = text.rfind(' ', MAX_CHARS);
			if (cut == std::string::npos || cut == 0)
				cut = MAX_CHARS;
		}
		drawer.printText(global::mOxyfontSmall, Recti(panel.x + 14, panel.y + 154 + line * 12, 0, 10), String(text.substr(0, cut)), 1, color);
		text = text.substr(std::min(cut + 1, text.size()));
	}

	if (nullptr == mShared)
	{
		std::string help = "B: done";
		if (mAskRemove)
			help = "A: delete the archive    B: keep it";
		else if (!mArchives.empty())
			help = mArchives[mSelected].mUnpacked ? "A: unpack again    Y: delete the archive    B: done" : "A: unpack    B: done";
		drawer.printText(global::mOxyfontTiny, Recti(panel.x + panel.width - 12, panel.y + panel.height - 13, 0, 10), String(help), 3, gray);
	}
	drawer.performRendering();
}

#endif
