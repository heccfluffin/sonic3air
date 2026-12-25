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

#include <atomic>
#include <cstdlib>
#include <malloc.h>
#include <new>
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
			return ((size_t)__ctru_heap_size > (size_t)info.uordblks) ? ((size_t)__ctru_heap_size - (size_t)info.uordblks) : 0;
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
				RMX_LOG_INFO("Memory: running out, " << (available / 1024) << " KB left" << (used ? " (the reserve was needed)" : ""));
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
