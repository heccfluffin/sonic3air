/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: uninstalling mods from the game's Mods menu.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSModRemover.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>


namespace n3ds
{
	namespace
	{
		const char* const REMOVED_FOLDER = "#uninstalled";

		bool isFolder(const std::string& path)
		{
			struct stat info;
			return (stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode));
		}

		bool exists(const std::string& path)
		{
			struct stat info;
			return (stat(path.c_str(), &info) == 0);
		}
	}

	std::string ModRemover::getPathToRemove(const std::string& modsDirectory, const std::string& modPath)
	{
		std::string path;
		size_t start = 0;
		while (start < modPath.size())
		{
			const size_t end = std::min(modPath.find('/', start), modPath.size());
			const std::string name = modPath.substr(start, end - start);
			if (name.empty() || name == "." || name == ".." || name[0] == '#' || name.find('\\') != std::string::npos || name.find(':') != std::string::npos)
				return "";
			path += (path.empty() ? "" : "/") + name;
			if (!exists(modsDirectory + path))
				return "";
			if (!isFolder(modsDirectory + path))
				break;		// A .zip file, with the mod somewhere in it
			start = end + 1;
		}
		return path;
	}

	bool ModRemover::start(const std::string& modsDirectory, const std::string& pathToRemove)
	{
		if (modsDirectory.empty() || pathToRemove.empty() || getPathToRemove(modsDirectory, pathToRemove) != pathToRemove)
			return false;

		const std::string folder = modsDirectory + REMOVED_FOLDER;
		mkdir(folder.c_str(), 0777);
		int number = 1;
		while (exists(folder + "/" + std::to_string(number)))
			++number;
		if (rename((modsDirectory + pathToRemove).c_str(), (folder + "/" + std::to_string(number)).c_str()) != 0)
		{
			rmdir(folder.c_str());		// If there's nothing else in it
			return false;
		}

		// Folders around it, if there's nothing left in them
		std::string outer = pathToRemove;
		while (true)
		{
			const size_t slash = outer.rfind('/');
			if (slash == std::string::npos)
				break;
			outer.erase(slash);
			if (rmdir((modsDirectory + outer).c_str()) != 0)
				break;
		}
		startLeftovers(modsDirectory);
		return true;
	}

	bool ModRemover::startLeftovers(const std::string& modsDirectory)
	{
		mPaths.clear();
		if (!modsDirectory.empty() && isFolder(modsDirectory + REMOVED_FOLDER))
			collect(modsDirectory + REMOVED_FOLDER);
		mTotal = (int)mPaths.size();
		return isRunning();
	}

	bool ModRemover::update(int milliseconds)
	{
		const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
		while (!mPaths.empty())
		{
			const std::string& path = mPaths.back();
			if (unlink(path.c_str()) != 0)
				rmdir(path.c_str());		// If not even that works, it stays there until the next time
			mPaths.pop_back();
			if (std::chrono::steady_clock::now() >= end)
				break;
		}
		return isRunning();
	}

	void ModRemover::collect(const std::string& path)
	{
		mPaths.push_back(path);
		std::vector<std::string> folders(1, path);
		while (!folders.empty())
		{
			const std::string folder = folders.back();
			folders.pop_back();
			DIR* dir = opendir(folder.c_str());
			if (nullptr == dir)
				continue;
			while (const dirent* entry = readdir(dir))
			{
				if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
					continue;
				mPaths.push_back(folder + "/" + entry->d_name);
				if (entry->d_type == DT_DIR || (entry->d_type == DT_UNKNOWN && isFolder(mPaths.back())))
					folders.push_back(mPaths.back());
			}
			closedir(dir);
		}
	}
}

#endif
