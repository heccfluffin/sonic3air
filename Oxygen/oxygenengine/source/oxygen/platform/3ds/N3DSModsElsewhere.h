/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a few mods that work well on this port, but that aren't on GameBanana. The mod browser shows them between the others, and they
*	get loaded straight from where their authors put them; nothing of them is part of this port. A web page can change any time, so a
*	file only gets installed if it's exactly the one that was tried out: same size, same SHA-256.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#include "oxygen/platform/3ds/N3DSGameBanana.h"


namespace n3ds
{
	namespace elsewhere
	{
		// Numbers GameBanana doesn't use
		const uint32_t FIRST_ID = 4000000001u;
		const uint32_t EXTRA_SLOTS_UNLIMITED = FIRST_ID;
		const uint32_t EXTRA_SLOT_COSMO = FIRST_ID + 1;
		const uint32_t SILVER_PICTURES = FIRST_ID + 2;
		const uint32_t SURGE_PICTURES = FIRST_ID + 3;

		struct Mod
		{
			uint32_t mId;
			const char* mName;
			const char* mAuthor;
			const char* mUniqueId;		// From its mod.json, to know it when the player installed it without the browser
			const char* mNote;
			const char* mSite;			// Where it comes from, for the player
			const char* mPageUrl;		// A page with a download button (MediaFire makes a new address for each download), or nullptr
			const char* mFileUrl;		// If there's no such page
			const char* mFileName;
			uint64_t mSize;
			const char* mHash;			// SHA-256
			const char* mOnlyFolder;	// If there's more in the archive: the one mod to install, else nullptr
			uint32_t mNeeds;			// Another one from here, or 0
			int64_t mDate;				// Unix time
			const char* mText;
			bool mOnlyPictures = false;		// Can't be installed from here, but the character can join Eggspionage
		};

		const Mod* find(uint32_t id);
		const Mod* findByUniqueId(const std::string& uniqueId);

		// For the lists of the browser. For the search, those with all of the words in their name or author
		std::vector<gamebanana::ModSummary> getList();
		std::vector<gamebanana::ModSummary> search(const std::string& words);
		gamebanana::ModDetails getDetails(const Mod& mod);

		// Something on GameBanana says that it needs a mod from here
		uint32_t findNeeded(const std::string& name, const std::string& url);
		uint32_t findNeededBy(uint32_t gameBananaId);		// If its page there forgets to tell

		// The address behind the download button on MediaFire's page, or empty if there's none
		std::string findDownloadLink(const std::string& html);

		// Is it the file that was tried out? Why not, for the player, or empty if it is
		std::string checkFile(const Mod& mod, const std::string& path);

		// "UniqueID" from the text of a mod.json
		std::string readUniqueId(const std::string& json);
	}
}
