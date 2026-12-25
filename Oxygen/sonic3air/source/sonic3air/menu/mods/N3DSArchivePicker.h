/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: unpacks mod archives that are on the SD card already, see "N3DSModServer.h" for the unpacking itself
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <rmxmedia.h>
#include <memory>

class Drawer;


class ArchivePicker
{
public:
	void open(const std::string& modsDirectory, const std::string& workDirectory);
	inline bool isOpen() const  { return mIsOpen; }
	void update(float timeElapsed);
	void render(Drawer& drawer);

	bool takeInstalledMod(std::string& outFolder);		// As in "modserver"

private:
	struct Archive
	{
		std::string mPath;
		std::string mName;
		std::string mPlace;			// Where it is, for the player
		uint64 mBytes = 0;
		bool mUnpacked = false;		// Just now
	};
	struct Shared;					// Used by the background thread, too

	void scan();
	void unpack();
	void remove();

private:
	bool mIsOpen = false;
	float mTime = 0.0f;
	std::string mModsDirectory;
	std::string mWorkDirectory;
	std::vector<Archive> mArchives;
	int mSelected = 0;
	int mFirstVisible = 0;
	bool mAskRemove = false;
	std::string mMessage;
	bool mMessageGood = true;
	std::vector<std::string> mInstalled;
	std::shared_ptr<Shared> mShared;
};

#endif
