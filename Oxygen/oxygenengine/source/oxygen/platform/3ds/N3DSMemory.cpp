/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: a reserve for when the memory runs out (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSMemory.h"
#include "oxygen/platform/3ds/N3DSMemoryPool.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <malloc.h>
#include <map>
#include <new>
#include <unistd.h>
#include <3ds.h>

extern "C" u32 __ctru_heap_size;		// From libctru


namespace n3ds
{
	namespace memory
	{
		namespace
		{
			// In pieces: the first ones are for whatever comes next, before the main thread gets to clean up
			const int NUM_PIECES = 4;
			const size_t PIECE_SIZE = 1024 * 1024;
			const size_t LOW = 5 * 1024 * 1024;			// Clean up before it gets that far
			const int CHECK_FRAMES = 30;

			std::atomic<void*> gPieces[NUM_PIECES];
			std::atomic<bool> gUsed(false);
			int gFrames = 0;
			int gPause = 0;

			const size_t LEAST_FOR_MOD = 8 * 1024 * 1024;
			bool gCareful = false;
			struct ModUsage
			{
				size_t mBytes = 0;
				bool mIsOld = false;		// From the last time
			};
			std::map<uint64_t, ModUsage> gModUsage;
			uint64_t gFailedMod = 0;
			size_t gFailedSize = 0;
			std::string gStartNote;
			bool gStartedWithoutMods = false;

			// Called by "new" if there's no memory left, on any thread. It tries again afterwards
			void onOutOfMemory()
			{
				for (std::atomic<void*>& piece : gPieces)
				{
					void* memory = piece.exchange(nullptr);
					if (nullptr != memory)
					{
						gUsed = true;
						free(memory);
						return;
					}
				}
				throw std::bad_alloc();
			}

			void refill()
			{
				for (std::atomic<void*>& piece : gPieces)
				{
					if (nullptr == piece.load())
						piece = malloc(PIECE_SIZE);		// Not "new", or else it would use up the others
				}
			}
		}

		void startup()
		{
			refill();
			std::set_new_handler(onOutOfMemory);
		}

		size_t getFree()
		{
			const struct mallinfo info = mallinfo();
			const size_t heap = ((size_t)__ctru_heap_size > (size_t)info.uordblks) ? ((size_t)__ctru_heap_size - (size_t)info.uordblks) : 0;
			return heap + (memorypool::getSize() - memorypool::getUsed());
		}

		size_t getTotal()
		{
			return (size_t)__ctru_heap_size + memorypool::getSize();
		}

		ModMeter::ModMeter(modprogress::Part part, uint64_t modHash) :
			mModHash(modHash),
			mBefore(getFree()),
			mExceptions(std::uncaught_exceptions())
		{
			modprogress::onMod(part, modHash);
			if (gCareful && mBefore < LEAST_FOR_MOD)
			{
				RMX_LOG_INFO("Memory: only " << (mBefore / 1024) << " KB left, not enough for another mod");
				if (gFailedMod == 0)
				{
					gFailedMod = modHash;
					gFailedSize = 0;
				}
				throw std::bad_alloc();
			}
		}

		ModMeter::~ModMeter()
		{
			modprogress::onModDone(mModHash);
			if (std::uncaught_exceptions() > mExceptions)
			{
				// What it had so far is gone again already, so it would look like a small one
				if (gFailedMod == 0)
				{
					gFailedMod = mModHash;
					gFailedSize = memorypool::getFailedSize();
				}
				return;
			}
			const size_t after = getFree();
			ModUsage& usage = gModUsage[mModHash];
			if (usage.mIsOld)
				usage = ModUsage();
			usage.mBytes += (mBefore > after) ? (mBefore - after) : 0;
		}

		void setCareful(bool careful)
		{
			gCareful = careful;
			if (!careful)
				gUsed = false;		// Somebody dealt with it already
		}

		void resetModUsage()
		{
			for (auto& pair : gModUsage)
				pair.second.mIsOld = true;
			gFailedMod = 0;
			gFailedSize = 0;
		}

		uint64_t getFailedMod()  { return gFailedMod; }
		size_t getFailedSize()   { return gFailedSize; }

		std::string getSummary()
		{
			const struct mallinfo info = mallinfo();
			char text[160];
			snprintf(text, sizeof(text), "heap %u of %u KB used (%u KB of it in %u gaps), pool %u of %u KB used (largest gap %u KB)", (unsigned)(info.uordblks / 1024), (unsigned)(__ctru_heap_size / 1024),
					 (unsigned)(info.fordblks / 1024), (unsigned)info.ordblks, (unsigned)(memorypool::getUsed() / 1024), (unsigned)(memorypool::getSize() / 1024), (unsigned)(memorypool::getLargestFree() / 1024));
			return text;
		}

		size_t getModUsage(uint64_t modHash)
		{
			const auto it = gModUsage.find(modHash);
			return (it == gModUsage.end()) ? 0 : it->second.mBytes;
		}

		bool beginStart(const std::string& directory, bool hasMods, uint64_t& outTooLarge)
		{
			outTooLarge = 0;
			gStartNote = directory + "3ds_start.txt";
			if (access(gStartNote.c_str(), F_OK) == 0)
			{
				if (FILE* file = fopen(gStartNote.c_str(), "r"))
				{
					unsigned long long hash = 0;
					if (fscanf(file, "off %llx", &hash) == 1)
						outTooLarge = (uint64_t)hash;
					fclose(file);
				}
				unlink(gStartNote.c_str());
				if (hasMods && outTooLarge == 0)
				{
					RMX_LOG_INFO("Mods: the last start of the game didn't get through loading them, so this time it's without them");
					gStartedWithoutMods = true;
					return false;
				}
			}
			if (hasMods)
			{
				if (FILE* file = fopen(gStartNote.c_str(), "w"))
				{
					fputs("The game is loading its mods. If this file is still there at the next start, it goes without them once.\n", file);
					fclose(file);
				}
			}
			return true;
		}

		uint64_t noteFullMemory()
		{
			if (gStartNote.empty() || access(gStartNote.c_str(), F_OK) != 0)
				return 0;		// Not during the start
			uint64_t largest = 0;
			for (const auto& pair : gModUsage)
			{
				if (!pair.second.mIsOld && (largest == 0 || pair.second.mBytes > gModUsage[largest].mBytes))
					largest = pair.first;
			}
			if (largest == 0 || gModUsage[largest].mBytes < 1024 * 1024)
				return 0;
			if (FILE* file = fopen(gStartNote.c_str(), "w"))
			{
				fprintf(file, "off %016llx\n", (unsigned long long)largest);
				fclose(file);
			}
			return largest;
		}

		void endStart()
		{
			if (!gStartNote.empty() && access(gStartNote.c_str(), F_OK) == 0)
				unlink(gStartNote.c_str());
		}

		bool wasStartWithoutMods()
		{
			return gStartedWithoutMods;
		}

		bool prepareRestart()
		{
			if (envIsHomebrew())
				return false;
			aptSetChainloaderToSelf();
			return true;
		}

		bool update()
		{
			const bool used = gUsed.exchange(false);
			if (!used && ++gFrames < CHECK_FRAMES)
				return false;
			gFrames = 0;
			const size_t available = getFree();
			if (used || (available < LOW && gPause <= 0))
			{
				RMX_LOG_INFO("Memory: running out, " << (available / 1024) << " KB left, " << ((memorypool::getSize() - memorypool::getUsed()) / 1024) << " of them in the pool" << (used ? " (the reserve was needed)" : ""));
				gPause = 20;			// Checks, so about 10 seconds
				return true;
			}
			if (gPause > 0)
				--gPause;
			if (available > LOW)
				refill();
			return false;
		}
	}
}

#endif
