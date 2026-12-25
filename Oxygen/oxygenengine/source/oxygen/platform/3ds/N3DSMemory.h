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


namespace n3ds
{
	namespace memory
	{
		void startup();					// Puts the reserve aside

		// Each frame, on the main thread. True if memory is short: whatever can be loaded again should go now
		bool update();

		size_t getFree();				// Roughly, in bytes: what the heap can still give
	}
}

#endif
