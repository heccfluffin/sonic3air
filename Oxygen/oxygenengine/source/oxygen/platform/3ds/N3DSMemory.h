/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a reserve for when the memory runs out, so the game can throw out what it doesn't need instead of stopping
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <cstddef>
#include "oxygen/platform/3ds/N3DSModProgress.h"

#include <cstdint>
#include <string>


namespace n3ds
{
	namespace memory
	{
		void startup();					// Puts the reserve aside

		// Each frame, on the main thread. True if memory is short: whatever can be loaded again should go now
		bool update();

		size_t getFree();				// Roughly, in bytes: what the heap and the pool (see N3DSMemoryPool) can still give
		size_t getTotal();

		// ----- Mods -----

		// What has to be left after loading all mods: levels, their graphics and sounds need some, too
		static const size_t KEPT_FOR_GAME = 18 * 1024 * 1024;

		// Put this around everything that gets loaded for one mod, it notes how much memory that takes. If it's nearly used up already, it
		// throws "std::bad_alloc" instead of trying (but only while "setCareful" is on, that's when somebody catches it)
		class ModMeter
		{
		public:
			ModMeter(modprogress::Part part, uint64_t modHash);		// The mod's "mLocalDirectoryHash"
			~ModMeter();
		private:
			const uint64_t mModHash;
			const size_t mBefore;
			const int mExceptions;
		};
		void setCareful(bool careful);
		void resetModUsage();						// Before all of them get loaded again
		size_t getModUsage(uint64_t modHash);		// The last time it was loaded, 0 if it wasn't yet
		uint64_t getFailedMod();					// Which one was being loaded when there was a "std::bad_alloc" since "resetModUsage", or 0
		size_t getFailedSize();						// How much was asked for at once then
		std::string getSummary();					// For the log

		// If the last start of the game ended while it was loading the mods, this one goes without them, so the player gets to the Mods menu.
		// "beginStart" returns false then. But if it's known that the memory got full, only the largest mod gets turned off; that's
		// "outTooLarge", or 0
		bool beginStart(const std::string& directory, bool hasMods, uint64_t& outTooLarge);
		uint64_t noteFullMemory();		// After a "std::bad_alloc": returns the mod that will be turned off, or 0 (also if this wasn't during the start)
		void endStart();
		bool wasStartWithoutMods();

		bool prepareRestart();			// The game starts again after it's closed. False if that isn't possible, that's as a .3dsx
	}
}

#endif
