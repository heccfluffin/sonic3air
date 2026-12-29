/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: mods that aren't on GameBanana.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSModsElsewhere.h"
#include "oxygen/platform/3ds/N3DSUpdater.h"

#include <cstdio>
#include <cstring>
#include <sstream>


namespace n3ds
{
	namespace elsewhere
	{
		namespace
		{
			const Mod MODS[] =
			{
				{
					SILVER_PICTURES, "Silver (pictures only)", "Danic305, Jesus.B", "", "Silver, for Eggspionage", "GameBanana (WIP)",
					nullptr, "https://gamebanana.com/dl/1406277",
					"silver_v2-31.zip", 1713583, "237e2c6e14445ab69f96cb2e7481c2a37386aa1851c221e9907c91d9ef6c727e",
					nullptr, 0, 1742756134,
					"Silver the Hedgehog, made by Danic305, with scripts by Jesus.B.\n\n"
					"This one is a work in progress on GameBanana, so it isn't in the normal lists. From here you only get the pictures, to have him in Eggspionage's crew. Nothing gets installed.",
					true
				},
				{
					SURGE_PICTURES, "Surge (pictures only)", "Befee, CRaZyK15, Madz, ManiaMadnez", "", "Surge, for Eggspionage", "GameBanana (WIP)",
					nullptr, "https://gamebanana.com/dl/1224219",
					"extra_slot_surge.zip", 343009, "05c0cefee6765282ca71ecb5cd49b61d93a335b2d258bc4fb0a0c6d06ee0eadd",
					nullptr, 0, 1719479432,
					"Surge the Tenrec, made by Befee, with code by CRaZyK15 and sprites by Madz and ManiaMadnez.\n\n"
					"This one is a work in progress on GameBanana, so it isn't in the normal lists. From here you only get the pictures, to have her in Eggspionage's crew. Nothing gets installed.",
					true
				},
				{
					EXTRA_SLOT_COSMO, "Extra Slot Cosmo", "ZeroGrandark", "es-cosmo", "Cosmo, gets ESU too", "mediafire.com",
					"https://www.mediafire.com/file/rpi9ewrethooyj9/Extra_Slot_Cosmo.zip/file", nullptr,
					"Extra Slot Cosmo.zip", 943751, "7a9c6777a626e9974f935594e787eb486666b55867668d70b90db4a324a1c8c8",
					nullptr, EXTRA_SLOTS_UNLIMITED, 1791148583,
					"Cosmo the Seedrian as an extra character, so nobody gets replaced.\n\n"
					"In Data Select, go past Knuckles with Up until she shows up.\n\n"
					"Made by ZeroGrandark. It isn't on GameBanana, so it comes from the author's own upload on MediaFire. The 3DS only installs it if it's exactly the file that was tried out.\n\n"
					"She needs Extra Slots Unlimited (ESU), and that gets downloaded with her if it isn't there yet. ESU doesn't go together with MISC characters and the Extra Character Framework: turn those off to play with her."
				},
				{
					EXTRA_SLOTS_UNLIMITED, "Extra Slots Unlimited (ESU)", "FadeInside, iCloudius, Lave sIime", "extra-character-slots-unlimited", "needed for Extra Slot characters", "shc.zone",
					nullptr, "https://shc-dist.lostsig.co/downloads/contest2023/%5BSHC%5D%20%5Bcontest2023%5D%20893%20-%20Mighty%20Ray%20%26%20Amy%20in%20Sonic%203%20A.I.R.%20%28By%20iCloudius%29.zip",
					"ESU (Sonic Hacking Contest 2023).zip", 16854714, "6e91defe94c926032031d241508f72f4c2d985ff9cc82312c8ecfd3e171fb93a",
					"s3air-extra-character-slots-unlimited", 0, 1697842607,
					"The framework that \"Extra Slot\" characters like Cosmo and Vector are made for. It has no character of its own.\n\n"
					"Made by FadeInside, iCloudius and Lave sIime. It comes from their page at the Sonic Hacking Contest 2023 (shc.zone). The download has Mighty, Ray and Amy in it as well, only the framework gets installed.\n\n"
					"It doesn't go together with MISC characters and the Extra Character Framework."
				}
			};

			std::string lowercase(std::string text)
			{
				for (char& c : text)
					c = (char)tolower((unsigned char)c);
				return text;
			}

			gamebanana::ModSummary getSummary(const Mod& mod)
			{
				gamebanana::ModSummary summary;
				summary.mId = mod.mId;
				summary.mName = mod.mName;
				summary.mAuthor = mod.mAuthor;
				summary.mNote = mod.mNote;
				summary.mSite = mod.mSite;
				summary.mDateAdded = summary.mDateUpdated = mod.mDate;
				return summary;
			}
		}

		const Mod* find(uint32_t id)
		{
			for (const Mod& mod : MODS)
			{
				if (mod.mId == id)
					return &mod;
			}
			return nullptr;
		}

		const Mod* findByUniqueId(const std::string& uniqueId)
		{
			for (const Mod& mod : MODS)
			{
				if (!uniqueId.empty() && uniqueId == mod.mUniqueId)
					return &mod;
			}
			return nullptr;
		}

		std::vector<gamebanana::ModSummary> getList()
		{
			std::vector<gamebanana::ModSummary> list;
			for (const Mod& mod : MODS)
				list.push_back(getSummary(mod));
			return list;
		}

		std::vector<gamebanana::ModSummary> search(const std::string& words)
		{
			std::vector<gamebanana::ModSummary> list;
			for (const Mod& mod : MODS)
			{
				const std::string text = lowercase(std::string(mod.mName) + " " + mod.mAuthor);
				std::istringstream stream(lowercase(words));
				std::string word;
				bool any = false;
				bool all = true;
				while (stream >> word)
				{
					any = true;
					all = all && text.find(word) != std::string::npos;
				}
				if (any && all)
					list.push_back(getSummary(mod));
			}
			return list;
		}

		gamebanana::ModDetails getDetails(const Mod& mod)
		{
			gamebanana::ModDetails details;
			details.mId = mod.mId;
			details.mName = mod.mName;
			details.mAuthor = mod.mAuthor;
			details.mSite = mod.mSite;
			details.mText = mod.mText;
			details.mDateAdded = details.mDateUpdated = mod.mDate;
			gamebanana::FileInfo file;
			file.mId = mod.mId;
			file.mName = mod.mFileName;
			file.mUrl = (nullptr != mod.mPageUrl) ? mod.mPageUrl : mod.mFileUrl;
			file.mSize = mod.mSize;
			file.mDateAdded = mod.mDate;
			details.mFiles.push_back(file);
			if (const Mod* needed = find(mod.mNeeds))
			{
				gamebanana::Requirement requirement;
				requirement.mName = needed->mName;
				requirement.mModId = needed->mId;
				details.mRequirements.push_back(requirement);
			}
			return details;
		}

		uint32_t findNeeded(const std::string& name, const std::string& url)
		{
			// Like "ESU Framework" or "Extra Character Slots - Unlimited", often with a link to a page that's gone by now
			const std::string text = " " + lowercase(name) + " ";
			for (size_t pos = text.find("esu"); pos != std::string::npos; pos = text.find("esu", pos + 1))
			{
				if (!isalnum((unsigned char)text[pos - 1]) && !isalnum((unsigned char)text[pos + 3]))
					return EXTRA_SLOTS_UNLIMITED;
			}
			if (text.find("slot") != std::string::npos && text.find("unlimited") != std::string::npos)
				return EXTRA_SLOTS_UNLIMITED;
			const std::string address = lowercase(url);
			if (address.find("esu-framework") != std::string::npos || address.find("character-slots-unlimited") != std::string::npos)
				return EXTRA_SLOTS_UNLIMITED;
			return 0;
		}

		uint32_t findNeededBy(uint32_t gameBananaId)
		{
			return (gameBananaId == 488584) ? EXTRA_SLOTS_UNLIMITED : 0;		// Extra Slot Vector
		}

		std::string findDownloadLink(const std::string& html)
		{
			static const char START[] = "href=\"https://download";
			static const char HOST[] = ".mediafire.com";
			for (size_t pos = html.find(START); pos != std::string::npos; pos = html.find(START, pos + 1))
			{
				const size_t start = pos + 6;
				const size_t end = html.find('"', start);
				if (end == std::string::npos || end - start > 1024)
					continue;
				std::string link = html.substr(start, end - start);
				// Really MediaFire's own server, "download" and a number? There's advertising on the page, too
				const size_t slash = link.find('/', 8);
				if (slash == std::string::npos || slash < 8 + sizeof(HOST) - 1 || link.compare(slash - (sizeof(HOST) - 1), sizeof(HOST) - 1, HOST) != 0)
					continue;
				if (link.substr(16, slash - (sizeof(HOST) - 1) - 16).find_first_not_of("0123456789") != std::string::npos)
					continue;
				for (size_t amp = link.find("&amp;"); amp != std::string::npos; amp = link.find("&amp;", amp + 1))
					link.erase(amp + 1, 4);
				if (link.find_first_of(" <>\\\r\n\t") == std::string::npos)
					return link;
			}
			return std::string();
		}

		std::string checkFile(const Mod& mod, const std::string& path)
		{
			FILE* file = fopen(path.c_str(), "rb");
			if (nullptr == file)
				return "Couldn't read the download from the SD card.";
			updater::Sha256 hash;
			std::vector<uint8_t> buffer(32 * 1024);
			uint64_t size = 0;
			size_t bytes;
			while ((bytes = fread(buffer.data(), 1, buffer.size(), file)) > 0)
			{
				hash.add(buffer.data(), bytes);
				size += bytes;
			}
			const bool failed = (ferror(file) != 0);
			fclose(file);
			if (failed)
				return "Couldn't read the download from the SD card.";
			if (size == mod.mSize && hash.finish() == mod.mHash)
				return std::string();
			return std::string("Not installed, to be on the safe side: what ") + mod.mSite + " sent isn't the file that was tried out. Maybe there's a newer version of the mod, or something went wrong on the way.";
		}

		std::string readUniqueId(const std::string& json)
		{
			static const char KEY[] = "\"UniqueID\"";
			size_t pos = json.find(KEY);
			if (pos == std::string::npos)
				return std::string();
			pos = json.find_first_not_of(" \t\r\n:", pos + sizeof(KEY) - 1);
			if (pos == std::string::npos || json[pos] != '"')
				return std::string();
			const size_t end = json.find('"', pos + 1);
			return (end == std::string::npos) ? std::string() : json.substr(pos + 1, end - pos - 1);
		}
	}
}

#endif
