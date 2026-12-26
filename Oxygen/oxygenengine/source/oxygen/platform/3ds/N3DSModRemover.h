/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: uninstalling mods from the game's Mods menu.
*
*	A mod can have many hundreds of files, and the SD card takes its time for each. So the mod is first moved away as a whole, into a
*	folder that the game doesn't look into (its name starts with '#') - from then on it's gone, whatever happens. Its files get deleted
*	a few at a time, and what's left if the console is turned off meanwhile goes the next time.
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
	class ModRemover
	{
	public:
		// The part of a mod's path (inside the mods folder) that has to go: usually all of it, but for a mod inside a .zip file it's
		// that file. Empty if there's nothing there, or if it isn't a path inside the mods folder
		static std::string getPathToRemove(const std::string& modsDirectory, const std::string& modPath);

		// "modsDirectory" ends with '/'. False if the mod can't be moved away; nothing has changed then
		bool start(const std::string& modsDirectory, const std::string& pathToRemove);

		// Whether files of an earlier time are left; starts to delete them
		bool startLeftovers(const std::string& modsDirectory);

		// Goes on for a while, returns false once everything's done
		bool update(int milliseconds);

		inline bool isRunning() const	{ return !mPaths.empty(); }
		inline int getTotal() const		{ return mTotal; }
		inline int getDone() const		{ return mTotal - (int)mPaths.size(); }

	private:
		void collect(const std::string& path);

	private:
		std::vector<std::string> mPaths;		// Each folder comes before what's in it, and they get deleted from the end
		int mTotal = 0;
	};
}

#endif
