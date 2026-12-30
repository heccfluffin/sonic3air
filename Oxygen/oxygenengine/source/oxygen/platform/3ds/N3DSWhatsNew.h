/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: "What's New" - what changed in each build, from build/_3ds/whatsnew.txt (built into the game), shown in
*	the 3DS menu's Journal; and whether the game was updated since the last start (for a notice in the main menu).
*	The build last started is kept in "savedata/3ds_whatsnew.txt".
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <string>
#include <vector>


namespace n3ds
{
	namespace whatsnew
	{
		struct Entry
		{
			std::string mBuild;					// Like "b112", or a range like "b95 - b97"
			std::string mDate;					// As written, like "Dec 19, 2026"
			std::vector<std::string> mPoints;
		};

		// The entries, newest first ("next" in the file is this build)
		const std::vector<Entry>& getEntries();

		// This build, short: "b113" for a numbered build, otherwise "this build"
		// A point as it's shown: "Eggspionage: LEVELS and HATS! Every round..." is about "Eggspionage", the headline is "LEVELS and HATS!", and the rest is the text.
		// Each of the first two can be empty
		struct Point
		{
			std::string mTopic;
			std::string mHeadline;
			std::string mText;
		};
		Point splitPoint(const std::string& point);

		std::string getShortBuildName();

		// Reads the file format: "## <build> | <date>" starts an entry, "- " a point, "#" a comment; "next" becomes "thisBuild"
		void parse(const char* text, size_t size, const std::string& thisBuild, std::vector<Entry>& outEntries);

		// Once at startup: was a different build started before? (Not on the very first start of the port.) Remembers this build.
		void checkForUpdate();
		bool isUpdatedThisSession();		// The notice in the main menu, until "dismissUpdateNotice"
		void dismissUpdateNotice();			// What's New was opened
	}
}

#endif
