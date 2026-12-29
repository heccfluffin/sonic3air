/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: less to compile for "Extra Slots Unlimited", see the header.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSExtraSlots.h"
#if !defined(N3DS_HOST_TEST)
	#include "oxygen/application/modding/Mod.h"
	#include "oxygen/application/modding/ModManager.h"
#endif

#include <cstdlib>
#include <cstring>
#include <string_view>


namespace n3ds
{
	namespace extraslots
	{
		const char* const FRAMEWORK_ID = "extra-character-slots-unlimited";

		void addUsed(const std::string& json, std::bitset<256>& used)
		{
			for (size_t pos = json.find("slot"); pos != std::string::npos; pos = json.find("slot", pos + 4))
			{
				const int slot = atoi(json.c_str() + pos + 4);
				if (slot > 0 && slot < 256)
					used.set((size_t)slot);
			}
		}

		int getSlot(const std::wstring& localPath)
		{
			static const std::wstring START = L"charscripts/char";
			static const std::wstring END = L".lemon";
			const size_t start = localPath.rfind(START);
			if (start == std::wstring::npos || localPath.size() < start + START.size() + 1 + END.size() || localPath.compare(localPath.size() - END.size(), END.size(), END) != 0)
				return -1;
			int slot = 0;
			for (size_t k = start + START.size(); k < localPath.size() - END.size(); ++k)
			{
				if (localPath[k] < L'0' || localPath[k] > L'9' || slot > 255)
					return -1;
				slot = slot * 10 + (int)(localPath[k] - L'0');
			}
			return (slot > 0 && slot < 256) ? slot : -1;
		}

		bool shorten(std::string& script)
		{
			std::string output;
			bool inside = false;		// Of a function
			size_t pos = 0;
			while (pos < script.size())
			{
				size_t end = script.find('\n', pos);
				end = (end == std::string::npos) ? script.size() : end;
				std::string_view line(&script[pos], end - pos);
				pos = end + 1;
				while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
					line.remove_suffix(1);

				if (inside)
				{
					inside = (line != "}");
				}
				else if (line.compare(0, 9, "function ") == 0 && line.back() == ')')
				{
					const std::string_view type = line.substr(9, line.find(' ', 9) - 9);
					const bool isVoid = (type == "void");
					if (!isVoid && type != "bool" && type != "u8" && type != "s8" && type != "u16" && type != "s16" && type != "u32" && type != "s32" && type != "u64" && type != "s64")
						return false;
					output += line;
					output += isVoid ? "\n{\n}\n" : "\n{\n\treturn 0\n}\n";
					inside = true;
				}
				else if (!line.empty() && (line.compare(0, 2, "//") != 0 || line.compare(0, 3, "//#") == 0))
				{
					return false;		// Something else, or a function that also gets called by its address
				}
			}
			if (inside || output.empty())
				return false;
			script.swap(output);
			return true;
		}

	#if !defined(N3DS_HOST_TEST)

		std::bitset<256> findUsed()
		{
			std::bitset<256> used;
			for (const Mod* mod : ModManager::instance().getActiveMods())
			{
				std::vector<rmx::FileIO::FileEntry> files;
				FTX::FileSystem->listFilesByMask(mod->mFullPath + L"sprites/*.json", true, files);
				for (const rmx::FileIO::FileEntry& file : files)
				{
					std::vector<uint8> content;
					if (FTX::FileSystem->readFile(file.mPath + file.mFilename, content))
						addUsed(std::string(content.begin(), content.end()), used);
				}
			}
			return used;
		}

	#endif
	}
}

#endif
