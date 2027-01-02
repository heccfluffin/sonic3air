/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: sharing screenshots (see the header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/data/N3DSPhotoShare.h"

#include "oxygen/network/EngineServerClient.h"
#include "oxygen/platform/3ds/N3DSInternet.h"
#include "oxygen/platform/3ds/N3DSModServer.h"
#include "oxygen/platform/3ds/N3DSScreenshot.h"
#include "oxygen_netcore/network/Sockets.h"

#include <unistd.h>


namespace n3ds
{
	namespace photoshare
	{
		namespace
		{
			bool gIsOpen = false;
			State gState = State::CLOSED;
			int gFrames = 0;

			void stopServer()
			{
				if (modserver::isSharingPhotos())
					modserver::stop();
			}
		}

		void open()
		{
			gIsOpen = true;
			gState = State::CONNECTING;
			gFrames = 0;
		}

		void close()
		{
			gIsOpen = false;
			gState = State::CLOSED;
			stopServer();
		}

		bool isOpen()  { return gIsOpen; }

		void update(bool isWirelessHeld, bool isInternetBusy)
		{
			if (!gIsOpen)
				return;
			if (isWirelessHeld || isInternetBusy)
			{
				stopServer();
				gState = State::IN_USE;
				return;
			}

			// About once a second. After local wireless was used, it takes the 3DS some seconds to get back into the Wi-Fi
			if ((gFrames++ % 60) != 0)
				return;
			if (!Sockets::isInitialized())
				Sockets::startupSockets();
			if (internet::needsNewSockets())
			{
				stopServer();
				EngineServerClient::instance().renewNetwork();
			}
			if (!internet::wasConnected())
			{
				stopServer();
				internet::request();
			}
			else if (!modserver::isSharingPhotos())
			{
				const uint32 ip = (uint32)gethostid();
				modserver::startPhotos(screenshot::FOLDER, (ip == 0xffffffff) ? 0 : ip);
			}
			gState = modserver::isSharingPhotos() ? State::READY : State::CONNECTING;
		}

		State getState()  { return gState; }

		std::string getAddress()
		{
			return (gState == State::READY) ? modserver::getStatus().mAddress : std::string();
		}

		int getNumSent()
		{
			return modserver::getStatus().mPhotosSent;
		}
	}
}

#endif
