/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the screenshots for a phone or PC in the same Wi-Fi, while the Sonic Gear shows its PHOTOS page
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <string>


namespace n3ds
{
	namespace photoshare
	{
		enum class State
		{
			CLOSED,
			IN_USE,			// The wireless is needed for something else, like a round with friends nearby
			CONNECTING,
			READY
		};

		void open();
		void close();
		bool isOpen();
		void update(bool isWirelessHeld, bool isInternetBusy);		// Each frame; the second for the menus that look after the connection themselves

		State getState();
		std::string getAddress();		// Like "http://192.168.1.23/"
		int getNumSent();
	}
}

#endif
