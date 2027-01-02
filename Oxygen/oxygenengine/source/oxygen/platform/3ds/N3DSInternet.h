/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: gets the console back into the Wi-Fi.
*
*	A 3DS only goes online by itself now and then, for example after coming back from the HOME Menu. After local wireless was in use,
*	it can stay offline until then. So whatever needs the Internet asks for the connection, like other games do.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

namespace n3ds
{
	namespace internet
	{
		bool isConnected();			// Asks the 3DS each time, so not in every frame. The sockets have to be open
		bool wasConnected();		// For the game itself: what another thread found out in the last seconds, or else it asks

		// While the sockets are open and there's no connection, about once a second: returns right away. The connection is kept
		// until the release
		void request();
		void release();				// Before local wireless

		// It's connected, but the sockets that were opened before that don't notice: close and open them again
		bool needsNewSockets();
		void askForNewSockets();	// Again, if it wasn't possible yet
	}
}

#endif
