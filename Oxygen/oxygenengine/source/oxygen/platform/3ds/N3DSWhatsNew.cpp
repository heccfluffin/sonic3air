/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: "What's New" (see the header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSWhatsNew.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#if !defined(N3DS_HOST_TEST)
	#include "whatsnew_txt.h"		// Embedded by the build (build/_3ds/whatsnew.txt)
#endif

#ifndef S3AIR_3DS_BUILD_ID
	#define S3AIR_3DS_BUILD_ID "local"
#endif


namespace n3ds
{
	namespace whatsnew
	{
		namespace
		{
			const char* FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_whatsnew.txt";
			const char* JOURNAL_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_journal.txt";		// Exists after any start of an earlier build

			bool gChecked = false;
			bool gUpdated = false;

			std::string trim(const std::string& text)
			{
				size_t start = 0;
				size_t end = text.length();
				while (start < end && (text[start] == ' ' || text[start] == '\t'))
					++start;
				while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r'))
					--end;
				return text.substr(start, end - start);
			}

			bool fileExists(const char* path)
			{
				struct stat info;
				return (stat(path, &info) == 0);
			}
		}

		void parse(const char* text, size_t size, const std::string& thisBuild, std::vector<Entry>& outEntries)
		{
			outEntries.clear();
			size_t position = 0;
			while (position < size)
			{
				const char* lineStart = text + position;
				const char* newline = (const char*)memchr(lineStart, '\n', size - position);
				const size_t length = (nullptr == newline) ? (size - position) : (size_t)(newline - lineStart);
				position += length + 1;
				const std::string line = trim(std::string(lineStart, length));

				if (line.compare(0, 3, "## ") == 0)
				{
					Entry& entry = outEntries.emplace_back();
					const std::string header = line.substr(3);
					const size_t separator = header.find('|');
					entry.mBuild = trim(header.substr(0, separator));
					if (separator != std::string::npos)
						entry.mDate = trim(header.substr(separator + 1));
					if (entry.mBuild == "next")
						entry.mBuild = thisBuild;
				}
				else if (line.compare(0, 2, "- ") == 0 && !outEntries.empty())
				{
					outEntries.back().mPoints.push_back(trim(line.substr(2)));
				}
				// Anything else (comments, empty lines) is ignored
			}
		}

		Point splitPoint(const std::string& point)
		{
			const size_t LONGEST_TOPIC = 30;
			const size_t LONGEST_HEADLINE = 52;
			Point result;
			result.mText = point;

			// What it's about: something short before a colon, and not a sentence of its own
			const size_t colon = point.find(": ");
			if (colon != std::string::npos && colon > 0 && colon <= LONGEST_TOPIC && point.find_first_of(".!?\"(") > colon)
			{
				result.mTopic = point.substr(0, colon);
				result.mText = point.substr(colon + 2);
			}
			if (!result.mText.empty() && result.mText[0] >= 'a' && result.mText[0] <= 'z')
				result.mText[0] = (char)(result.mText[0] - 'a' + 'A');		// It was in the middle of a sentence before

			// The first sentence, if it's a short one with something after it
			const std::string& text = result.mText;
			for (size_t k = 0; k + 2 < text.length() && k < LONGEST_HEADLINE; ++k)
			{
				if (text[k] == '"')
					break;				// Something that somebody says
				if ((text[k] != '.' && text[k] != '!' && text[k] != '?') || text[k + 1] != ' ')
					continue;
				if (text[k] == '.' && k >= 1 && (k < 3 || text[k - 1] == '.' || (text[k - 2] == '.' || text[k - 2] == ' ')))
					continue;			// "...", and "Sonic 3 A.I.R. now" isn't at its end either
				result.mHeadline = text.substr(0, (text[k] == '.') ? k : (k + 1));
				result.mText = std::string(text.substr(k + 2));
				break;
			}
			return result;
		}

		std::string getShortBuildName()
		{
			// CI builds are "b<number>-<commit>" (or "<tag>-b<number>" for releases); local builds just the commit
			const std::string id = S3AIR_3DS_BUILD_ID;
			const size_t b = (id.length() >= 2 && id[0] == 'b' && id[1] >= '0' && id[1] <= '9') ? 0 : id.find("-b");
			if (b == std::string::npos)
				return "this build";
			const size_t start = (b == 0) ? 0 : (b + 1);
			size_t end = start + 1;
			while (end < id.length() && id[end] >= '0' && id[end] <= '9')
				++end;
			return id.substr(start, end - start);
		}

		const std::vector<Entry>& getEntries()
		{
			static std::vector<Entry> entries;
			static bool parsed = false;
			if (!parsed)
			{
				parsed = true;
			#if !defined(N3DS_HOST_TEST)
				parse((const char*)whatsnew_txt, (size_t)whatsnew_txt_size, getShortBuildName(), entries);
			#endif
			}
			return entries;
		}

		void checkForUpdate()
		{
			if (gChecked)
				return;
			gChecked = true;

			const std::string thisBuild = S3AIR_3DS_BUILD_ID;
			std::string lastBuild;
			FILE* file = fopen(FILE_PATH, "r");
			if (nullptr != file)
			{
				char line[128];
				while (nullptr != fgets(line, sizeof(line), file))
				{
					if (strncmp(line, "last_build=", 11) == 0)
						lastBuild = trim(std::string(line + 11));
				}
				fclose(file);
				gUpdated = (lastBuild != thisBuild);
			}
			else
			{
				// No file yet: an update from a build before What's New if there's a journal already, otherwise the very first start
				gUpdated = fileExists(JOURNAL_PATH);
			}

			if (lastBuild != thisBuild)
			{
				const std::string content = "last_build=" + thisBuild + "\n";
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(content.begin(), content.end()));
			}
		}

		bool isUpdatedThisSession()
		{
			return gUpdated;
		}

		void dismissUpdateNotice()
		{
			gUpdated = false;
		}
	}
}

#endif
