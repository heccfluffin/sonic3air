/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: waiting for the network without holding up the game
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include <3ds.h>
#include <poll.h>

#include <algorithm>


// All threads share one connection to the 3DS's sockets, and it only takes one call at a time. So while a thread waits inside of "poll",
// every other call has to wait as well, even those that would be done at once - and if that's one of the game's, it stands still for that
// long. That's why this here replaces each "poll" in the whole program (see "--wrap" in CMakeLists.txt): it only ever asks, and
// waits in between.

extern "C" int __real_poll(struct pollfd* fds, nfds_t numFds, int timeout);

extern "C" int __wrap_poll(struct pollfd* fds, nfds_t numFds, int timeout)
{
	const u64 start = osGetTime();
	int pause = 1;
	while (true)
	{
		const int result = __real_poll(fds, numFds, 0);
		if (result != 0 || timeout == 0)
			return result;
		int wait = pause;
		if (timeout > 0)
		{
			const s64 left = (s64)timeout - (s64)(osGetTime() - start);
			if (left <= 0)
				return 0;
			wait = (int)std::min<s64>(wait, left);
		}
		svcSleepThread((s64)wait * 1000 * 1000);
		pause = std::min(pause * 2, 10);
	}
}

#endif
